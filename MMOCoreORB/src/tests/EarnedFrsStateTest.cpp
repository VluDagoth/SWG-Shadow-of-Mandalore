#include "gtest/gtest.h"

#include <limits>
#include <cstdlib>
#include <chrono>
#include <iostream>
#include <fstream>
#include <cstring>
#include <thread>
#include <vector>
#include <map>
#include <set>
#include <functional>

#include "conf/ConfigManager.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/frs/EnclaveTrainerPlacement.h"
#include "server/zone/managers/frs/EarnedFrsEventRegistry.h"
#include "server/zone/managers/frs/EarnedFrsRewardPolicy.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/frs/FrsRankingData.h"
#include "server/zone/managers/frs/KnightRaidManager.h"
#include "server/zone/managers/frs/KnightRaidState.h"
#include "server/zone/managers/frs/KnightPvpPolicy.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/combat/CreatureAttackData.h"
#include "server/zone/managers/director/DirectorManager.h"
#include "server/zone/managers/jedi/JediManager.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneProcessServer.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "server/zone/objects/creature/commands/CombatQueueCommand.h"
#include "server/zone/objects/creature/commands/JediQueueCommand.h"
#include "server/zone/objects/creature/commands/ForceFeedback1Command.h"
#include "server/zone/objects/creature/commands/ForceFeedback2Command.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/tangible/threat/ThreatMap.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "server/zone/objects/player/variables/FrsData.h"
#include "templates/params/OptionBitmask.h"
#include "templates/faction/Factions.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "templates/manager/DataArchiveStore.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "engine/db/DatabaseManager.h"
#include "engine/db/ObjectDatabase.h"
#include "engine/db/ObjectDatabaseManager.h"

using namespace EarnedFrsState;

namespace {

class NamedSkill : public Skill {
public:
	explicit NamedSkill(const String& name) { skillName = name; }
};

class EarnedGhostImplementation : public PlayerObjectImplementation {
	int failSerializationCountdown = 0;
public:
	EarnedGhostImplementation() : PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void setRawTitle(const String& value) { title = value; }
	void setPurchaseTestOnline() { onlineStatus = ONLINE; }
	void failSerializationOnCall(int value) { failSerializationCountdown = value; }
	void writeObject(ObjectOutputStream* stream) override {
		if (failSerializationCountdown > 0 && --failSerializationCountdown == 0)
			throw Exception("Vlu test-only serialization failure");
		PlayerObjectImplementation::writeObject(stream);
	}
	void setExperienceCap(const String& type, int value) { xpTypeCapList.put(type, value); }
	void readIsolatedRecord(ObjectInputStream* stream) {
		const uint16 count = stream->readShort();
		unsigned decoded = 0;
		for (int i = 0; i < count; ++i) {
			const uint32 nameHashCode = stream->readInt();
			const uint32 size = stream->readInt();
			const int offset = stream->getOffset();
			if (size > uint32(stream->size() - offset))
				throw Exception("Invalid member length in isolated reset fixture");
			// Verify the persisted reset fields through their generated readers.
			// Other fields retain separate exact-byte readback coverage; resolving
			// world/ability/object references requires the full login environment.
			unsigned bit = 0;
			switch (nameHashCode) {
			case 0x3737ff5f: bit = 1; break; // PlayerObject.xpTypeCapList
			case 0x33656264: bit = 2; break; // PlayerObject.experienceList
			case 0xbcd9bd05: bit = 4; break; // PlayerObject.frsData
			case 0x70fbb795: bit = 8; break; // PlayerObject.screenPlayData
			}
			if (bit != 0) {
				if ((decoded & bit) != 0 ||
						!PlayerObjectImplementation::readObjectMember(stream, nameHashCode) ||
						stream->getOffset() != offset + int(size))
					throw Exception("Invalid persisted reset member in fixture");
				decoded |= bit;
			}
			stream->setOffset(offset + size);
		}
		if (stream->getOffset() != stream->size() || decoded != 15)
			throw Exception("Incomplete persisted reset record in fixture");
		// No world/transient-member initialization: validate persisted fields only.
	}
};

class EarnedGhost : public PlayerObject {
private:
	EarnedGhostImplementation* earnedImplementation;

public:
	EarnedGhost() : PlayerObject(DummyConstructorParameter::instance()) {
		earnedImplementation = new EarnedGhostImplementation();
		_setImplementation(earnedImplementation);
		earnedImplementation->attach(this);
	}

	void setRawTitle(const String& value) { earnedImplementation->setRawTitle(value); }
	void setPurchaseTestOnline() { earnedImplementation->setPurchaseTestOnline(); }
	void failSerializationOnCall(int value) { earnedImplementation->failSerializationOnCall(value); }
	void readIsolatedRecord(ObjectInputStream* stream) { earnedImplementation->readIsolatedRecord(stream); }
	void setExperienceCap(const String& type, int value) {
		earnedImplementation->setExperienceCap(type, value);
	}
};

class EarnedPlayerImplementation : public CreatureObjectImplementation {
private:
	Reference<Skill*> knightSkill;
	Reference<Skill*> rankFourTitle;
	Reference<Skill*> masterTitle;
	Vector<Reference<Skill*> > extraSkills;

public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost, int skillProfile) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
		if (skillProfile == 1 || skillProfile == 2) {
			knightSkill = new NamedSkill("force_title_jedi_rank_03");
			skillList.add(knightSkill, nullptr);
		}
		if (skillProfile == 1 || skillProfile == 3) {
			rankFourTitle = new NamedSkill("force_title_jedi_rank_04");
			masterTitle = new NamedSkill("force_title_jedi_master");
			skillList.add(rankFourTitle, nullptr);
			skillList.add(masterTitle, nullptr);
		}
	}

	bool isPlayerCreature() override { return true; }

	void addExactSkill(const String& name) {
		Reference<Skill*> skill = new NamedSkill(name);
		extraSkills.add(skill);
		skillList.add(skill, nullptr);
	}

	void addLoadedSkillWithoutMods(Skill* skill) {
		if (skill == nullptr)
			return;
		extraSkills.add(skill);
		skillList.add(skill, nullptr);
	}

	void setProcessServer(ZoneProcessServer* value) { server = value; }
};

class EarnedPlayer : public CreatureObject {
private:
	EarnedPlayerImplementation* earnedImplementation;

public:
	EarnedPlayer(PlayerObject* ghost, int skillProfile) : CreatureObject(DummyConstructorParameter::instance()) {
		earnedImplementation = new EarnedPlayerImplementation();
		_setImplementation(earnedImplementation);
		earnedImplementation->attach(this, ghost, skillProfile);
	}

	void addExactSkill(const String& name) { earnedImplementation->addExactSkill(name); }
	void addLoadedSkillWithoutMods(Skill* skill) {
		earnedImplementation->addLoadedSkillWithoutMods(skill);
	}
	void setProcessServer(ZoneProcessServer* value) {
		earnedImplementation->setProcessServer(value);
	}
};

class EarnedTrainerImplementation : public AiAgentImplementation {
public:
	EarnedTrainerImplementation() : AiAgentImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub, const String& templateName) {
		_setStub(stub);
		CreatureTemplate* value = new CreatureTemplate();
		value->setTemplateName(templateName);
		npcTemplate = value;
	}
};

class EarnedTrainer : public AiAgent {
public:
	explicit EarnedTrainer(const String& templateName) : AiAgent(DummyConstructorParameter::instance()) {
		auto implementation = new EarnedTrainerImplementation();
		_setImplementation(implementation);
		implementation->attach(this, templateName);
	}
};

class EarnedCombatCommand : public CombatQueueCommand {
public:
	EarnedCombatCommand(const String& name, bool isForce) : CombatQueueCommand(name, nullptr) {
		forceAttack = isForce;
	}

	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override {
		return SUCCESS;
	}
};

class EarnedCombatManager : public CombatManager {
public:
	using CombatManager::applyDamageModifiers;
};

class InspectedForceFeedback1Command : public ForceFeedback1Command {
public:
	InspectedForceFeedback1Command() : ForceFeedback1Command("forceFeedback1", nullptr) {}
	bool blocks(uint32 crc) const { return blockingCRCs.contains(crc); }
	bool observes(unsigned int eventType) const { return singleUseEventTypes.contains(eventType); }
};

class InspectedForceFeedback2Command : public ForceFeedback2Command {
public:
	InspectedForceFeedback2Command() : ForceFeedback2Command("forceFeedback2", nullptr) {}
	bool overrides(uint32 crc) const { return overrideableCRCs.contains(crc); }
	bool observes(unsigned int eventType) const { return singleUseEventTypes.contains(eventType); }
};

class EarnedWeaponImplementation : public WeaponObjectImplementation {
public:
	EarnedWeaponImplementation() : WeaponObjectImplementation() {}
	void attach(DistributedObjectStub* stub) {
		_setStub(stub);
		weaponTemplate = new SharedWeaponObjectTemplate();
		attackType = SharedWeaponObjectTemplate::MELEEATTACK;
	}
};

class EarnedWeapon : public WeaponObject {
public:
	EarnedWeapon() : WeaponObject(DummyConstructorParameter::instance()) {
		auto implementation = new EarnedWeaponImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class EarnedTestManagerImplementation : public FrsManagerImplementation {
public:
	EarnedTestManagerImplementation() :
			FrsManagerImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void setInitialTrainingCosts() {
		if (earnedTrainingCosts == nullptr)
			earnedTrainingCosts = new Vector<int>();
		earnedTrainingCosts->removeAll();
		const int values[] = {10000, 20000, 30000, 40000, 60000, 80000,
				100000, 150000, 200000, 300000, 500000};
		for (int value : values)
			earnedTrainingCosts->add(value);
		earnedTrainingQuoteDuration = 120000;
	}
	void setTrainingCost(int nextRank, int cost) {
		earnedTrainingCosts->set(nextRank - 1, cost);
	}
	void bindLightTrainerFixture(CreatureObject* trainer, SceneObject* terminal, BuildingObject* building) {
		lightEarnedTrainer = trainer;
		lightVotingTerminal = terminal;
		lightEnclave = building;
	}
	void bindDarkTrainerFixture(CreatureObject* trainer, SceneObject* terminal, BuildingObject* building) {
		darkEarnedTrainer = trainer;
		darkVotingTerminal = terminal;
		darkEnclave = building;
	}
	void setLoadedRankData() {
		lightRankingData.removeAll();
		darkRankingData.removeAll();
		for (int rank = 0; rank <= 11; ++rank) {
			String suffix;
			if (rank == 0)
				suffix = "novice";
			else if (rank == 11)
				suffix = "master";
			else
				suffix = rank < 10 ? "rank_0" + String::valueOf(rank) :
						"rank_" + String::valueOf(rank);
			lightRankingData.put(rank, new FrsRankingData(rank,
					"force_rank_light_" + suffix, 0, 0, ""));
			darkRankingData.put(rank, new FrsRankingData(rank,
					"force_rank_dark_" + suffix, 0, 0, ""));
		}
	}
};

class EarnedTestManager;
class EarnedTestManager : public FrsManager {
private:
	EarnedTestManagerImplementation* earnedImplementation;

public:
	EarnedTestManager() : FrsManager(DummyConstructorParameter::instance()) {
		earnedImplementation = new EarnedTestManagerImplementation();
		_setImplementation(earnedImplementation);
		earnedImplementation->attach(this);
	}
	void setInitialTrainingCosts() { earnedImplementation->setInitialTrainingCosts(); }
	void setTrainingCost(int nextRank, int cost) {
		earnedImplementation->setTrainingCost(nextRank, cost);
	}
	void setLoadedRankData() { earnedImplementation->setLoadedRankData(); }
	void bindLightTrainerFixture(CreatureObject* trainer, SceneObject* terminal, BuildingObject* building) {
		earnedImplementation->bindLightTrainerFixture(trainer, terminal, building);
	}
	void bindDarkTrainerFixture(CreatureObject* trainer, SceneObject* terminal, BuildingObject* building) {
		earnedImplementation->bindDarkTrainerFixture(trainer, terminal, building);
	}
};


std::vector<Reference<CreatureObject*>>& retainedPlayers() {
	static auto* values = new std::vector<Reference<CreatureObject*>>();
	return *values;
}

std::vector<Reference<PlayerObject*>>& retainedGhosts() {
	static auto* values = new std::vector<Reference<PlayerObject*>>();
	return *values;
}

std::vector<Reference<SceneObject*>>& retainedTrainerFixtureObjects() {
	static auto* values = new std::vector<Reference<SceneObject*>>();
	return *values;
}

std::vector<Reference<FrsManager*>>& retainedManagers() {
	static auto* values = new std::vector<Reference<FrsManager*>>();
	return *values;
}

std::vector<Reference<CreatureObject*>>& retainedTrainers() {
	static auto* values = new std::vector<Reference<CreatureObject*>>();
	return *values;
}

struct TrainerWorld {
	Reference<ZoneServer*> zoneServer;
	Reference<ZoneProcessServer*> processServer;
	Reference<Zone*> zone;

	TrainerWorld() {
		zoneServer = new ZoneServer(ConfigManager::instance());
		processServer = new ZoneProcessServer(zoneServer);
		zone = new Zone(processServer, "earned_frs_test_zone");
		zone->_setObjectID(0x900000);
	}
};

TrainerWorld& trainerWorld() {
	static auto* world = new TrainerWorld();
	return *world;
}

Reference<CreatureObject*> makePlayer(bool knight, uint64 id, int skillProfile = -1) {
	Reference<PlayerObject*> ghost = new EarnedGhost();
	const int selectedProfile = skillProfile >= 0 ? skillProfile : (knight ? 1 : 0);
	Reference<CreatureObject*> player = new EarnedPlayer(ghost, selectedProfile);
	player->_setObjectID(id);
	ghost->_setObjectID(id + 0x200000);
	ghost->initializeContainerObjectsMap();
	ghost->setJediState(0, false);
	player->initializeContainerObjectsMap();
	player->setCustomObjectName(UnicodeString("EarnedTest"), false);
	retainedGhosts().push_back(ghost);
	retainedPlayers().push_back(player);
	return player;
}

Reference<CreatureObject*> makeAssignedTrainer(FrsManager* manager, CreatureObject* player, uint64 id,
		const String& templateName = "universal_frs_trainer", int council = 1) {
	TrainerWorld& world = trainerWorld();
	Reference<CreatureObject*> trainer = new EarnedTrainer(templateName);
	trainer->_setObjectID(id);
	trainer->initializeContainerObjectsMap();
	player->initializeContainerObjectsMap();
	trainer->setOptionsBitmask(OptionBitmask::CONVERSE, false);
	Reference<BuildingObject*> building = new BuildingObject();
	Reference<CellObject*> cell = new CellObject();
	Reference<TangibleObject*> terminal = new TangibleObject();
	building->_setObjectID(id + 0x100000);
	cell->_setObjectID(id + 0x100001);
	terminal->_setObjectID(id + 0x100002);
	building->initializeContainerObjectsMap();
	cell->initializeContainerObjectsMap();
	terminal->initializeContainerObjectsMap();
	building->setGameObjectType(SceneObjectType::BUILDING);
	terminal->setServerObjectCRC(council == 2 ?
			STRING_HASHCODE("object/tangible/terminal/terminal_dark_enclave_voting.iff") :
			STRING_HASHCODE("object/tangible/terminal/terminal_light_enclave_voting.iff"));
	terminal->setPosition(4.f, 0.f, 7.f);
	cell->setParent(building, false);
	terminal->setParent(cell, false);
	trainer->setParent(cell, false);
	player->setParent(cell, false);
	building->setZone(world.zone);
	cell->setZone(world.zone);
	terminal->setZone(world.zone);
	trainer->setPosition(4.f, 0.f, 7.f);
	trainer->setZone(world.zone);
	player->setPosition(3.f, 0.f, 7.f);
	player->setZone(world.zone);
	static_cast<EarnedPlayer*>(player)->setProcessServer(world.processServer);
	retainedTrainerFixtureObjects().push_back(static_cast<SceneObject*>(building.get()));
	retainedTrainerFixtureObjects().push_back(static_cast<SceneObject*>(cell.get()));
	retainedTrainerFixtureObjects().push_back(static_cast<SceneObject*>(terminal.get()));
	EarnedTestManager* testManager = dynamic_cast<EarnedTestManager*>(manager);
	if (testManager != nullptr) {
		if (council == 2)
			testManager->bindDarkTrainerFixture(trainer, terminal, building);
		else
			testManager->bindLightTrainerFixture(trainer, terminal, building);
	}

	PlayerObject* ghost = player->getPlayerObject();
	const Vector3 coordinates(trainer->getWorldPositionX(), trainer->getWorldPositionY(), 0.f);
	ghost->setTrainerCoordinates(coordinates);
	String zoneName = world.zone->getZoneName();
	ghost->setTrainerZoneName(zoneName);
	retainedTrainers().push_back(trainer);
	return trainer;
}

class ScopedEarnedMode {
private:
	String previous;

public:
	explicit ScopedEarnedMode(const String& mode) {
		previous = ConfigManager::instance()->getString(configKey(), "LEGACY_COMPETITIVE");
		ConfigManager::instance()->setString(configKey(), mode);
	}

	~ScopedEarnedMode() { ConfigManager::instance()->setString(configKey(), previous); }
};

class ScopedKnightPolicyMode {
private:
	String previous;

public:
	explicit ScopedKnightPolicyMode(const String& mode) {
		previous = ConfigManager::instance()->getString(
				KnightPvpPolicy::configKey(), "FORCED_OVERT_PVP");
		ConfigManager::instance()->setString(KnightPvpPolicy::configKey(), mode);
	}

	~ScopedKnightPolicyMode() {
		ConfigManager::instance()->setString(KnightPvpPolicy::configKey(), previous);
	}
};

void loadCandidateSkillDataOnce() {
	static bool loaded = false;
	if (loaded)
		return;

	ConfigManager::instance()->loadConfigData();
	DataArchiveStore::instance()->loadTres(ConfigManager::instance()->getTrePath(),
			ConfigManager::instance()->getTreFiles());
	SkillManager::instance()->loadLuaConfig();
	SkillManager::instance()->loadClientData();

	// Force the fixture thread's screenplay/Jedi manager setup to complete before
	// the first real force_* award. Production starts these managers before
	// player skill processing; the stripped runner otherwise races their lazy
	// initialization from inside SkillManager::awardSkill.
	if (DirectorManager::instance()->getLuaInstance() == nullptr)
		throw Exception("Unable to initialize the isolated Jedi manager fixture");

	loaded = true;
}

bool diagnoseLoadedForceSkill(CreatureObject* player, const String& skillName) {
	Skill* skill = SkillManager::instance()->getSkill(skillName);
	if (player == nullptr || skill == nullptr)
		return false;

	StringBuffer required;
	const Vector<String>* requiredSkills = skill->getSkillsRequired();
	for (int i = 0; i < requiredSkills->size(); ++i) {
		if (i > 0)
			required << ",";
		required << requiredSkills->get(i) << "="
				<< (player->hasSkill(requiredSkills->get(i)) ? "owned" : "missing");
	}

	StringBuffer precluded;
	const Vector<String>* precludedSkills = skill->getSkillsPrecluded();
	for (int i = 0; i < precludedSkills->size(); ++i) {
		if (i > 0)
			precluded << ",";
		precluded << precludedSkills->get(i) << "="
				<< (player->hasSkill(precludedSkills->get(i)) ? "owned" : "absent");
	}

	PlayerObject* ghost = player->getPlayerObject();
	int effectiveJediState = ghost == nullptr ? -1 : ghost->getJediState();
	if (player->hasSkill("force_title_jedi_rank_03"))
		effectiveJediState = Math::max(effectiveJediState, 4);
	else if (player->hasSkill("force_title_jedi_rank_02"))
		effectiveJediState = Math::max(effectiveJediState, 2);
	else if (player->hasSkill("force_title_jedi_novice"))
		effectiveJediState = Math::max(effectiveJediState, 1);

	const String managerName = JediManager::instance()->getJediManagerName();
	const bool luaAllowed = JediManager::instance()->canLearnSkill(player, skillName);
	std::cout << "Loaded force skill diagnostic: skill=" << skillName.toCharArray()
			<< " required=[" << required.toString().toCharArray() << "]"
			<< " precluded=[" << precluded.toString().toCharArray() << "]"
			<< " effectiveJediState=" << effectiveJediState
			<< " requiredJediState=" << skill->getJediStateRequired()
			<< " manager=" << managerName.toCharArray()
			<< " luaAllowed=" << (luaAllowed ? "true" : "false") << std::endl;

	return luaAllowed;
}

Reference<FrsManager*> makeLoadedFrsManager() {
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setLoadedRankData();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	return static_cast<FrsManager*>(manager.get());
}

String snapshot(PlayerObject* ghost) {
	return ghost->getScreenPlayData(dataNamespace(), "snapshot");
}

bool hasExactSkill(CreatureObject* player, const String& name) {
	Vector<String> names;
	player->getSkillList()->getStringList(names);
	return names.contains(name);
}

bool seedRaidIntent(CreatureObject* player, uint64_t generation,
		KnightRaids::Kind rewardKind) {
	if (player == nullptr || player->getPlayerObject() == nullptr || generation == 0)
		return false;

	KnightRaids::Snapshot snapshot;
	snapshot.ownerID = player->getObjectID();
	snapshot.phase = KnightRaids::Phase::BETWEEN;
	snapshot.kind = KnightRaids::Kind::NORMAL;
	snapshot.normalWins = 0;
	snapshot.nextAppointment = 100000 + generation;
	snapshot.lastResolvedGeneration = generation;
	snapshot.pendingRewardGeneration = generation;
	snapshot.pendingRewardKind = rewardKind;
	snapshot.pendingRewardBudget = rewardKind == KnightRaids::Kind::NORMAL ? 3000 : 12000;
	snapshot.pendingRewardKey = KnightRaids::rewardKey(
			snapshot.ownerID, generation, rewardKind);
	const std::string encoded = KnightRaids::encode(snapshot);
	if (encoded.empty())
		return false;

	PlayerObject* ghost = player->getPlayerObject();
	Locker playerLocker(player);
	Locker ghostLocker(ghost, player);
	ghost->setScreenPlayData(KnightRaids::Manager::dataNamespace(), "snapshot",
			encoded.c_str());
	return ghost->getScreenPlayData(KnightRaids::Manager::dataNamespace(),
			"snapshot") == encoded.c_str();
}

Reference<CreatureObject*> makeRaidRewardPlayer(uint64_t id) {
	Reference<CreatureObject*> player = makePlayer(true, id);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	return player;
}

} // namespace

TEST(EnclaveTrainerPlacementTest, BothAuthoredIdentityQuaternionsPassYawGate) {
	Quaternion light;
	light.set(-1.f, 0.f, 0.f, 0.f);
	Quaternion dark;
	dark.set(1.f, 0.f, 0.f, 0.f);
	EXPECT_NEAR(6.283185307179586f, light.getRadians(), 0.0001f);
	EXPECT_NEAR(0.f, dark.getRadians(), 0.0001f);
	EXPECT_TRUE(EnclaveTrainerPlacement::isAuditedIdentityHeading(light.getRadians()));
	EXPECT_TRUE(EnclaveTrainerPlacement::isAuditedIdentityHeading(dark.getRadians()));
	EXPECT_FALSE(EnclaveTrainerPlacement::isAuditedIdentityHeading(
			std::numeric_limits<float>::quiet_NaN()));
	EXPECT_FALSE(EnclaveTrainerPlacement::isAuditedIdentityHeading(0.25f));
}

TEST(EnclaveTrainerPlacementTest, ManagedTrainerRequiresExactIdentityCouncilRangeAndCell) {
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	auto player = makePlayer(true, 0x920000);
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x920001);
	ASSERT_TRUE(manager->isEarnedTrainer(player, trainer, 1));
	EXPECT_FALSE(manager->isEarnedTrainer(player, trainer, 2));
	player->setPosition(20.f, 0.f, 7.f);
	EXPECT_FALSE(manager->isEarnedTrainer(player, trainer, 1));
	player->setPosition(3.f, 0.f, 7.f);
	player->setParent(nullptr, false);
	EXPECT_FALSE(manager->isEarnedTrainer(player, trainer, 1));
	player->setParent(trainer->getParent().get(), false);
	EXPECT_TRUE(manager->isEarnedTrainer(player, trainer, 1));
	auto replacement = makeAssignedTrainer(manager.get(), player, 0x920002);
	EXPECT_FALSE(manager->isEarnedTrainer(player, trainer, 1));
	EXPECT_TRUE(manager->isEarnedTrainer(player, replacement, 1));
	auto darkTrainer = makeAssignedTrainer(manager.get(), player, 0x920003,
			"universal_frs_trainer", 2);
	EXPECT_TRUE(manager->isEarnedTrainer(player, darkTrainer, 2));
	EXPECT_FALSE(manager->isEarnedTrainer(player, darkTrainer, 1));
}

TEST(EarnedFrsStateTest, ConfigurationDefaultsRemainDisabled) {
	EXPECT_EQ(Mode::LEGACY_COMPETITIVE, parseMode(""));
	EXPECT_EQ(Mode::LEGACY_COMPETITIVE, parseMode("unexpected"));
	EXPECT_EQ(Mode::EARNED_RANKS, parseMode("EARNED_RANKS"));
}

TEST(VluKnightResetTest, ForeignCommittedMigrationCannotPreserveLegacyMembership) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 0x790001);
	auto ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(8);
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;C;1;8;120000;L;1;0;0;E;0;0");
	EXPECT_FALSE(ensureMigrated(player, false));
	EXPECT_EQ(8, ghost->getFrsData()->getRank());
	EXPECT_TRUE(player->hasSkill("force_title_jedi_rank_03"));
}

TEST(VluKnightResetTest, PendingResetRequiresThisReviewedVersion) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 0x790002);
	auto ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(2);
	ghost->getFrsData()->setRank(9);
	const String pending = "2;P;2;9;120000;N;0;-1;0;E;0;0";
	ghost->setScreenPlayData(dataNamespace(), "snapshot", pending);
	for (const char* version : {"", "2", "corrupt"}) {
		ghost->setScreenPlayData(dataNamespace(), "vluKnightResetVersion", version);
		EXPECT_FALSE(ensureMigrated(player, false));
		EXPECT_EQ(pending, ghost->getScreenPlayData(dataNamespace(), "snapshot"));
		EXPECT_EQ(9, ghost->getFrsData()->getRank());
		EXPECT_TRUE(player->hasSkill("force_title_jedi_rank_03"));
	}
}

TEST(VluKnightResetTest, NonpersistentKnightCannotBeResetBeforeDurableCheckpoint) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 0x790003);
	auto ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(8);
	ghost->setScreenPlayData("KnightTrials", "completed", "1");
	ASSERT_FALSE(player->isPersistent());
	EXPECT_FALSE(ensureMigrated(player, false));
	EXPECT_EQ(8, ghost->getFrsData()->getRank());
	EXPECT_TRUE(player->hasSkill("force_title_jedi_rank_03"));
	EXPECT_EQ(String("1"), ghost->getScreenPlayData("KnightTrials", "completed"));
	EXPECT_EQ(String("P"), ghost->getScreenPlayData(dataNamespace(), "vluKnightResetNotice"));
	EXPECT_EQ(String("2;P;1;8;0;N;0;-1;0;E;0;0"),
			ghost->getScreenPlayData(dataNamespace(), "snapshot"));
}

TEST(VluKnightResetTest, XpLossKeepsEarnedRankAtZeroAndDuringProjectionReplay) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 0x790004, 2);
	auto ghost = player->getPlayerObject();
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_rank_01");
	static_cast<EarnedGhost*>(ghost.get())->setExperienceCap("force_rank_xp", 1000000);
	ghost->addExperience("force_rank_xp", 100, false);
	ghost->setScreenPlayData(dataNamespace(), "vluKnightResetVersion", "1");
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;C;1;8;50000;T;1;1;100;E;0;0");
	StringBuffer transition;
	transition << "1;" << player->getObjectID() << ";121;1";
	ghost->setScreenPlayData(dataNamespace(), customTransitionKey(), transition.toString());
	ghost->setScreenPlayData(dataNamespace(), customTransitionDoneKey(), transition.toString());
	StringBuffer robes;
	robes << "1;1;0,E," << player->getObjectID() << ",122,1,"
			<< canonicalRobeTemplate(1, 0) << ",0,0";
	ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(), robes.toString());
	ASSERT_TRUE(ensureMigrated(player, false));
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setLoadedRankData();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	manager->adjustFrsExperience(player, -25, false);
	EXPECT_EQ(75, authoritativeExperience(player));
	EXPECT_EQ(1, authoritativeRank(player));
	manager->adjustFrsExperience(player, -100, false);
	EXPECT_EQ(0, authoritativeExperience(player));
	EXPECT_EQ(1, authoritativeRank(player));
	manager->demotePlayer(player);
	EXPECT_EQ(1, ghost->getFrsData()->getRank());
	// Replay the production login projection from the committed journal. This
	// is a memory-level recovery check, not a database restart test.
	ghost->getFrsData()->setCouncilType(0);
	ghost->getFrsData()->setRank(-1);
	ASSERT_TRUE(ensureMigrated(player, false));
	EXPECT_EQ(1, ghost->getFrsData()->getRank());
	EXPECT_EQ(1, ghost->getFrsData()->getCouncilType());
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
	EXPECT_TRUE(player->hasSkill("force_title_jedi_rank_03"));
}

TEST(VluKnightResetLoadedTest, BothCouncilsPreserveLoadedMasterSkillsCommandsModsAndQuestXp) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires exact isolated Vlu skill archive and Lua fixture";
	loadCandidateSkillDataOnce();
	Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
	engine::db::DatabaseManager::CONVERT_DATABASES = false;
	auto objectManager = new ObjectManager(false);
	ObjectManager::setSingletonInstance(objectManager);
	const uint16 tableID = engine::db::ObjectDatabaseManager::instance()->getDatabaseID("sceneobjects");
	ScopedEarnedMode mode("EARNED_RANKS");
	for (int council : {1, 2}) {
		const String side = council == 1 ? "light" : "dark";
		auto player = makePlayer(false, (uint64(tableID) << 48) | (0x7A0010 + council));
		auto ghost = player->getPlayerObject();
		player->setGameObjectType(SceneObjectType::PLAYERCREATURE);
		ghost->setGameObjectType(SceneObjectType::PLAYEROBJECT);
		ghost->setParent(player, false);
		static_cast<EarnedPlayer*>(player.get())->setProcessServer(trainerWorld().processServer);
		std::set<std::string> visited;
		std::function<void(const String&)> loadSkill = [&](const String& name) {
			if (!visited.insert(name.toCharArray()).second)
				return;
			Skill* skill = SkillManager::instance()->getSkill(name);
			ASSERT_NE(nullptr, skill) << name.toCharArray();
			const auto required = skill->getSkillsRequired();
			for (int i = 0; i < required->size(); ++i)
				loadSkill(required->get(i));
			static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(skill);
			const auto modifiers = skill->getSkillModifiers();
			for (int i = 0; i < modifiers->size(); ++i) {
				const auto entry = modifiers->elementAt(i);
				player->addSkillMod(SkillModManager::SKILLBOX, entry.getKey(), entry.getValue(), false);
			}
			SkillManager::instance()->addAbilities(ghost, *skill->getAbilities(), false);
		};
		loadSkill("jedi_" + side + "_side_master_master");
		loadSkill("crafting_artisan_master");
		loadSkill("force_rank_" + side + "_master");
		loadSkill("force_title_jedi_master");
		const String post9 = "frs_post9_" + side + "_master";
		if (SkillManager::instance()->getSkill(post9) != nullptr)
			loadSkill(post9);
		ASSERT_FALSE(HasFatalFailure());
		auto removed = [](const String& name) {
			return name == "force_rank_light" || name == "force_rank_dark" ||
				name.beginsWith("force_rank_light_") || name.beginsWith("force_rank_dark_") ||
				name == "frs_post9_light" || name == "frs_post9_dark" || name.beginsWith("frs_post9_") ||
				name == "force_title_jedi_rank_03" || name == "force_title_jedi_rank_04" || name == "force_title_jedi_master";
		};
		std::set<std::string> preservedSkills, preservedAbilities;
		std::map<std::string, int> expectedMods;
		const auto list = player->getSkillList();
		for (int i = 0; i < list->size(); ++i) {
			Skill* skill = list->get(i);
			if (removed(skill->getSkillName())) continue;
			preservedSkills.insert(skill->getSkillName().toCharArray());
			const auto abilities = skill->getAbilities();
			for (int j = 0; j < abilities->size(); ++j)
				preservedAbilities.insert(abilities->get(j).toCharArray());
			const auto modifiers = skill->getSkillModifiers();
			for (int j = 0; j < modifiers->size(); ++j) {
				const auto entry = modifiers->elementAt(j);
				expectedMods[entry.getKey().toCharArray()] += entry.getValue();
			}
		}
		ASSERT_GT(preservedSkills.size(), 20u);
		ASSERT_GT(preservedAbilities.size(), 10u);
		SkillManager::instance()->updateXpLimits(ghost);
		ASSERT_GT(ghost->getXpTypeCapList()->size(), 0);
		ghost->addExperience("crafting_general", 321, false);
		ghost->addExperience("force_rank_xp", 123456, false);
		ghost->getFrsData()->setCouncilType(council);
		ghost->getFrsData()->setRank(11);
		ghost->setScreenPlayData("UnrelatedQuest", "checkpoint", "keep-loaded-quest");
		ghost->setScreenPlayData("KnightTrials", "completed", "1");
		player->setPersistent(1);
		ghost->setPersistent(1);
		ASSERT_TRUE(objectManager->checkpointVluKnightReset(player, true));
		ASSERT_TRUE(ensureMigrated(player, false)) << side.toCharArray();
		EXPECT_EQ(-1, ghost->getFrsData()->getRank());
		EXPECT_EQ(0, ghost->getFrsData()->getCouncilType());
		EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
		EXPECT_EQ(321, ghost->getExperience("crafting_general"));
		EXPECT_EQ(String("keep-loaded-quest"), ghost->getScreenPlayData("UnrelatedQuest", "checkpoint"));
		EXPECT_TRUE(ghost->getScreenPlayData("KnightTrials", "completed").isEmpty());
		EXPECT_EQ(preservedSkills.size(), size_t(player->getSkillList()->size()));
		for (const auto& name : preservedSkills)
			EXPECT_TRUE(player->hasSkill(name.c_str())) << name;
		for (const auto& name : preservedAbilities)
			EXPECT_TRUE(ghost->hasAbility(name.c_str())) << name;
		for (const auto& entry : expectedMods)
			EXPECT_EQ(entry.second, player->getSkillModOfType(entry.first.c_str(), SkillModManager::SKILLBOX)) << entry.first;
		ASSERT_TRUE(ensureMigrated(player, false));
		EXPECT_EQ(321, ghost->getExperience("crafting_general"));
	}
}

TEST(VluKnightResetLoadedTest, FailedIntentAndFinalSerializationRecoverWithoutClearingLaterProgress) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "isolated loaded skill and synthetic database fixture required";
	loadCandidateSkillDataOnce();
	Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
	engine::db::DatabaseManager::CONVERT_DATABASES = false;
	auto objectManager = new ObjectManager(false);
	ObjectManager::setSingletonInstance(objectManager);
	auto databases = engine::db::ObjectDatabaseManager::instance();
	const uint16 tableID = databases->getDatabaseID("sceneobjects");
	auto table = dynamic_cast<engine::db::ObjectDatabase*>(databases->getDatabase(tableID));
	ASSERT_NE(nullptr, table);
	ScopedEarnedMode mode("EARNED_RANKS");
	for (int failureCall : {1, 2}) {
		auto player = makePlayer(true, (uint64(tableID) << 48) | (0x7B0010 + failureCall));
		auto ghost = player->getPlayerObject();
		player->setPersistent(1);
		ghost->setPersistent(1);
		static_cast<EarnedGhost*>(ghost.get())->setExperienceCap("force_rank_xp", 1000000);
		ghost->addExperience("force_rank_xp", 4321, false);
		ghost->getFrsData()->setCouncilType(2);
		ghost->getFrsData()->setRank(9);
		ghost->setScreenPlayData("KnightTrials", "completed", "1");
		ASSERT_TRUE(objectManager->checkpointVluKnightReset(player, true));
		ObjectInputStream originalPlayer;
		ASSERT_EQ(0, table->getData(player->getObjectID(), &originalPlayer));
		static_cast<EarnedGhost*>(ghost.get())->failSerializationOnCall(failureCall);
		ASSERT_FALSE(ensureMigrated(player, false));
		EXPECT_EQ(String("2;P;2;9;4321;N;0;-1;0;E;0;0"),
				ghost->getScreenPlayData(dataNamespace(), "snapshot"));
		ObjectInputStream storedPlayer;
		ASSERT_EQ(0, table->getData(player->getObjectID(), &storedPlayer));
		ASSERT_EQ(originalPlayer.size(), storedPlayer.size());
		EXPECT_EQ(0, std::memcmp(originalPlayer.getBuffer(), storedPlayer.getBuffer(), storedPlayer.size()));
		if (failureCall == 1) {
			EXPECT_TRUE(player->hasSkill("force_title_jedi_rank_03"));
			EXPECT_EQ(4321, ghost->getExperience("force_rank_xp"));
			EXPECT_EQ(String("1"), ghost->getScreenPlayData("KnightTrials", "completed"));
		}
		ASSERT_TRUE(ensureMigrated(player, false));
		EXPECT_FALSE(player->hasSkill("force_title_jedi_rank_03"));
		EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
		ghost->setScreenPlayData("KnightTrials", "newAttempt", "keep-after-reset");
		ghost->setScreenPlayData("UnrelatedQuest", "newProgress", "keep-new-progress");
		ASSERT_TRUE(objectManager->checkpointVluKnightReset(player, true));
		ASSERT_TRUE(ensureMigrated(player, false));
		EXPECT_EQ(String("keep-after-reset"), ghost->getScreenPlayData("KnightTrials", "newAttempt"));
		EXPECT_EQ(String("keep-new-progress"), ghost->getScreenPlayData("UnrelatedQuest", "newProgress"));
	}
}

TEST(VluKnightResetPersistenceTest, ProductionCheckpointAndFreshProcessReadback) {
	const char* phase = std::getenv("VLU_RESET_PERSISTENCE_PHASE");
	if (phase == nullptr)
		GTEST_SKIP() << "dedicated disposable database runner required";
	const String selected(phase);
	ASSERT_TRUE(selected == "write" || selected == "read" || selected == "intent_write" ||
			selected == "intent_read" || selected == "intent_recover" || selected == "intent_final_read");
	Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
	engine::db::DatabaseManager::CONVERT_DATABASES = false;
	auto objectManager = new ObjectManager(false); // no templates, config or SQL
	ObjectManager::setSingletonInstance(objectManager);
	auto databases = engine::db::ObjectDatabaseManager::instance();
	const uint16 tableID = databases->getDatabaseID("sceneobjects");
	auto table = dynamic_cast<engine::db::ObjectDatabase*>(databases->getDatabase(tableID));
	ASSERT_NE(nullptr, table);
	const uint64 playerID = (uint64(tableID) << 48) | 0x790005;
	const uint64 ghostID = playerID + 0x200000;
	if (selected == "write" || selected == "intent_write" || selected == "intent_recover") {
		ScopedEarnedMode mode("EARNED_RANKS");
		auto player = makePlayer(true, playerID);
		auto ghost = player->getPlayerObject();
		player->setPersistent(1);
		ghost->setPersistent(1);
		static_cast<EarnedPlayer*>(player.get())->addExactSkill("crafting_artisan_master");
		static_cast<EarnedGhost*>(ghost.get())->setExperienceCap("force_rank_xp", 1000000);
		ghost->addExperience("force_rank_xp", 1234, false);
		ghost->getFrsData()->setCouncilType(1);
		ghost->getFrsData()->setRank(8);
		ghost->setScreenPlayData("UnrelatedQuest", "checkpoint", "preserve-me");
		ghost->setScreenPlayData("KnightTrials", "completed", "1");
		if (selected == "intent_recover") {
			ObjectInputStream savedIntent;
			ASSERT_EQ(0, table->getData(ghostID, &savedIntent));
			static_cast<EarnedGhost*>(ghost.get())->readIsolatedRecord(&savedIntent);
			ASSERT_EQ(String("2;P;1;8;1234;N;0;-1;0;E;0;0"),
					ghost->getScreenPlayData(dataNamespace(), "snapshot"));
			ASSERT_EQ(1234, ghost->getExperience("force_rank_xp"));
		} else {
			ASSERT_TRUE(objectManager->checkpointVluKnightReset(player, true));
		}
		if (selected == "intent_write") {
			// Simulate loss of the process immediately after the production intent
			// checkpoint. The old creature/XP remain; only the ghost intent is saved.
			ghost->setScreenPlayData(dataNamespace(), "vluKnightResetVersion", "1");
			ghost->setScreenPlayData(dataNamespace(), "vluKnightResetNotice", "P");
			ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;P;1;8;1234;N;0;-1;0;E;0;0");
			ASSERT_TRUE(objectManager->checkpointVluKnightReset(player, false));
			for (ManagedObject* object : {static_cast<ManagedObject*>(player.get()), static_cast<ManagedObject*>(ghost.get())}) {
				ObjectOutputStream expected(4096, 4096);
				object->writeObject(&expected);
				std::ofstream output(object->_getObjectID() == playerID ? "expected-player.bin" : "expected-ghost.bin", std::ios::binary);
				output.write(expected.getBuffer(), expected.size());
				ASSERT_TRUE(output.good());
			}
			return;
		}
		ASSERT_TRUE(ensureMigrated(player, false));
		EXPECT_FALSE(player->hasSkill("force_title_jedi_rank_03"));
		EXPECT_FALSE(player->hasSkill("force_title_jedi_rank_04"));
		EXPECT_FALSE(player->hasSkill("force_title_jedi_master"));
		EXPECT_TRUE(player->hasSkill("crafting_artisan_master"));
		EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
		EXPECT_EQ(-1, ghost->getFrsData()->getRank());
		EXPECT_EQ(0, ghost->getFrsData()->getCouncilType());
		EXPECT_EQ(String("preserve-me"), ghost->getScreenPlayData("UnrelatedQuest", "checkpoint"));
		EXPECT_TRUE(ghost->getScreenPlayData("KnightTrials", "completed").isEmpty());
		EXPECT_EQ(String("P"), ghost->getScreenPlayData(dataNamespace(), "vluKnightResetNotice"));
		const String committed = ghost->getScreenPlayData(dataNamespace(), "snapshot");
		EXPECT_EQ(String("2;C;1;8;1234;N;0;-1;0;E;0;0"), committed);
		ASSERT_TRUE(ensureMigrated(player, false));
		EXPECT_EQ(committed, ghost->getScreenPlayData(dataNamespace(), "snapshot"));
		ASSERT_TRUE(objectManager->checkpointVluKnightReset(player, true));
		for (ManagedObject* object : {static_cast<ManagedObject*>(player.get()), static_cast<ManagedObject*>(ghost.get())}) {
			ObjectOutputStream expected(4096, 4096);
			object->writeObject(&expected);
			const char* path = object->_getObjectID() == playerID ? "expected-player.bin" : "expected-ghost.bin";
			std::ofstream output(path, std::ios::binary);
			output.write(expected.getBuffer(), expected.size());
			ASSERT_TRUE(output.good());
		}
	} else {
		// Previous scratch process exited without normal server/database teardown.
		// Reopen/recovery must return the exact production-committed object bytes.
		for (uint64 id : {playerID, ghostID}) {
			ObjectInputStream actual;
			ASSERT_EQ(0, table->getData(id, &actual));
			std::ifstream input(id == playerID ? "expected-player.bin" : "expected-ghost.bin", std::ios::binary);
			ASSERT_TRUE(input.good());
			std::string expected((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
			ASSERT_EQ(expected.size(), size_t(actual.size()));
			EXPECT_EQ(0, std::memcmp(expected.data(), actual.getBuffer(), expected.size()));
		}
		// Decode reset-relevant PlayerObject fields, not just opaque bytes.
		// This is not full object/world/ability resolution or a player login.
		auto player = makePlayer(false, playerID);
		auto ghost = player->getPlayerObject();
		ObjectInputStream savedGhost;
		ASSERT_EQ(0, table->getData(ghostID, &savedGhost));
		static_cast<EarnedGhost*>(ghost.get())->readIsolatedRecord(&savedGhost);
		const bool pending = selected == "intent_read";
		EXPECT_EQ(String(pending ? "2;P;1;8;1234;N;0;-1;0;E;0;0" : "2;C;1;8;1234;N;0;-1;0;E;0;0"),
				ghost->getScreenPlayData(dataNamespace(), "snapshot"));
		EXPECT_EQ(String("P"), ghost->getScreenPlayData(dataNamespace(), "vluKnightResetNotice"));
		EXPECT_EQ(pending ? 1234 : 0, ghost->getExperience("force_rank_xp"));
		EXPECT_EQ(pending ? 8 : -1, ghost->getFrsData()->getRank());
		EXPECT_EQ(pending ? 1 : 0, ghost->getFrsData()->getCouncilType());
		EXPECT_EQ(String("preserve-me"), ghost->getScreenPlayData("UnrelatedQuest", "checkpoint"));
	}
}

TEST(EarnedFrsStateTest, RobeEntitlementCodecIsCanonicalBoundedAndMilestoneScoped) {
	EXPECT_STREQ("object/tangible/wearables/robe/robe_jedi_light_s01.iff",
			canonicalRobeTemplate(1, 0));
	EXPECT_STREQ("object/tangible/wearables/robe/robe_jedi_dark_s05.iff",
			canonicalRobeTemplate(2, 10));
	EXPECT_EQ(nullptr, canonicalRobeTemplate(1, 2));
	EXPECT_EQ(nullptr, canonicalRobeTemplate(0, 0));

	RobeEntitlement rankZero;
	rankZero.rewardRank = 0;
	rankZero.playerID = 7001;
	rankZero.rewardNonce = 901;
	rankZero.council = 1;
	rankZero.objectTemplate = canonicalRobeTemplate(1, 0);
	RobeEntitlement rankOne;
	rankOne.rewardRank = 1;
	rankOne.state = RobeEntitlementState::DELIVERED;
	rankOne.playerID = 7001;
	rankOne.rewardNonce = 902;
	rankOne.council = 1;
	rankOne.objectTemplate = canonicalRobeTemplate(1, 1);
	rankOne.itemID = 8001;
	rankOne.parentID = 8101;
	std::vector<RobeEntitlement> source{rankZero, rankOne};
	std::string encoded;
	ASSERT_TRUE(encodeRobeEntitlements(source, encoded));
	EXPECT_EQ("1;2;0,E,7001,901,1,object/tangible/wearables/robe/robe_jedi_light_s01.iff,0,0;"
			"1,D,7001,902,1,object/tangible/wearables/robe/robe_jedi_light_s02.iff,8001,8101",
			encoded);
	std::vector<RobeEntitlement> decoded;
	ASSERT_TRUE(decodeRobeEntitlements(encoded, decoded));
	ASSERT_EQ(2u, decoded.size());
	EXPECT_EQ(901u, decoded[0].rewardNonce);
	EXPECT_EQ(RobeEntitlementState::DELIVERED, decoded[1].state);
	EXPECT_EQ(8001u, decoded[1].itemID);

	std::swap(source[0], source[1]);
	EXPECT_FALSE(encodeRobeEntitlements(source, encoded));
	std::swap(source[0], source[1]);
	source[1].rewardNonce = source[0].rewardNonce;
	EXPECT_FALSE(encodeRobeEntitlements(source, encoded));
	source[1].rewardNonce = 902;
	source[0].objectTemplate = canonicalRobeTemplate(2, 0);
	EXPECT_FALSE(encodeRobeEntitlements(source, encoded));
	source[0].objectTemplate = canonicalRobeTemplate(1, 0);
	source[1].playerID = 7002;
	EXPECT_FALSE(encodeRobeEntitlements(source, encoded));
	source[1].playerID = 7001;
	source[1].council = 2;
	source[1].objectTemplate = canonicalRobeTemplate(2, 1);
	EXPECT_FALSE(encodeRobeEntitlements(source, encoded));
	EXPECT_FALSE(decodeRobeEntitlements("1;1;0,E,7001,901,1,"
			"object/tangible/wearables/robe/robe_jedi_light_s01.iff,9,0", decoded));
	EXPECT_FALSE(decodeRobeEntitlements("1;01", decoded));
}

TEST(EarnedFrsStateTest, CustomAdmissionIsIdempotentAndIssuesDistinctRecoverableRobeReward) {
	ScopedEarnedMode mode("EARNED_RANKS");
	ScopedKnightPolicyMode pvpMode("FORCED_OVERT_PVP");
	auto player = makePlayer(false, 7010);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(0);
	ghost->getFrsData()->setRank(-1);
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_title_jedi_rank_03");
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_rank_light_novice");
	ASSERT_TRUE(ensureMigrated(player));
	ASSERT_EQ(String("2;C;0;-1;0;N;0;-1;0;E;0;0"), snapshot(ghost));

	const uint64_t transitionNonce = 0x710000000001ULL;
	CustomAdmissionResult admitted = admitCustomKnight(
			player, transitionNonce, 1, false);
	ASSERT_EQ(CustomAdmissionCode::COMPLETE, admitted.code);
	EXPECT_NE(0u, admitted.rankZeroRewardNonce);
	EXPECT_NE(transitionNonce, admitted.rankZeroRewardNonce);
	EXPECT_TRUE(verifyCustomKnightAdmission(player, transitionNonce, 1));
	EXPECT_EQ(1, ghost->getFrsData()->getCouncilType());
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_EQ(4, ghost->getJediState());
	EXPECT_TRUE(ghost->hasPermissionGroup("LightEnclaveRank0"));
	EXPECT_EQ(static_cast<unsigned int>(Factions::FACTIONREBEL), player->getFaction());
	EXPECT_EQ(static_cast<int>(FactionStatus::OVERT), player->getFactionStatus());
	EXPECT_EQ(-1, authoritativeRank(player));
	EXPECT_TRUE(markCustomKnightTransitionDone(player, transitionNonce, 1));
	EXPECT_EQ(0, authoritativeRank(player));
	EXPECT_TRUE(markCustomKnightTransitionDone(player, transitionNonce, 1));

	CustomAdmissionResult replay = admitCustomKnight(
			player, transitionNonce, 1, false);
	EXPECT_EQ(CustomAdmissionCode::COMPLETE, replay.code);
	EXPECT_EQ(admitted.rankZeroRewardNonce, replay.rankZeroRewardNonce);
	EXPECT_EQ(CustomAdmissionCode::CONFLICT,
			admitCustomKnight(player, transitionNonce + 1, 1, false).code);

	{
		Locker playerLocker(player);
		Locker ghostLocker(ghost, player);
		RobeEntitlement pending;
		ASSERT_TRUE(nextPendingRobeEntitlementLocked(
				ghost, player->getObjectID(), pending));
		EXPECT_EQ(0, pending.rewardRank);
		RobeEntitlement delivered;
		ASSERT_TRUE(markRobeEntitlementDeliveredLocked(
				ghost, pending, 0x7201, 0x7301, delivered));
		RobeEntitlement rankOne;
		ASSERT_TRUE(ensureRobeEntitlementLocked(ghost, player->getObjectID(), 1, 1,
				0, rankOne));
		EXPECT_NE(delivered.rewardNonce, rankOne.rewardNonce);
		ASSERT_TRUE(nextPendingRobeEntitlementLocked(
				ghost, player->getObjectID(), pending));
		EXPECT_EQ(1, pending.rewardRank);
		ASSERT_TRUE(rollbackRobeEntitlementLocked(ghost, delivered));
		ASSERT_TRUE(nextPendingRobeEntitlementLocked(
				ghost, player->getObjectID(), pending));
		EXPECT_EQ(0, pending.rewardRank);
		EXPECT_FALSE(rollbackRobeEntitlementLocked(ghost, delivered));
	}
	EXPECT_TRUE(verifyCustomKnightAdmission(player, transitionNonce, 1));
}

TEST(EarnedFrsStateTest, InterruptedCustomAdmissionCannotEarnOrTrainUntilDone) {
	ScopedEarnedMode mode("EARNED_RANKS");
	ScopedKnightPolicyMode pvpMode("FORCED_OVERT_PVP");
	auto player = makePlayer(false, 7011);
	PlayerObject* ghost = player->getPlayerObject();
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_rank_light_novice");
	ASSERT_TRUE(ensureMigrated(player));
	const uint64_t transitionNonce = 0x710000000011ULL;
	EXPECT_EQ(CustomAdmissionCode::PROJECTION_PENDING,
			admitCustomKnight(player, transitionNonce, 1, false).code);
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_rank_03"));
	EXPECT_EQ(-1, authoritativeRank(player));
	EXPECT_EQ(-1, authoritativeExperience(player));
	EXPECT_FALSE(markCustomKnightTransitionDone(player, transitionNonce, 1));
	const NpcDeathRewardSource death = {0x701100, 1, 0x701101};
	EXPECT_EQ(RewardDeliveryCode::NOT_MEMBER,
			awardNpcDeathReward(player, death, 250, false).code);
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x917011);
	EXPECT_EQ(TrainingCode::NOT_MEMBER,
			prepareTraining(manager, player, trainer).code);
	EXPECT_TRUE(ensureMigrated(player, false));
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_rank_03"));
	EXPECT_EQ(-1, authoritativeRank(player));
	// The trainer helper uses a deliberately minimal Zone with no PlanetManager.
	// Admission itself is service-free here, so detach before forced-overt
	// projection rather than exercising that unrelated partial-world seam.
	player->setZone(nullptr);
	static_cast<EarnedPlayer*>(player.get())->setProcessServer(nullptr);

	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_title_jedi_rank_03");
	EXPECT_EQ(CustomAdmissionCode::COMPLETE,
			admitCustomKnight(player, transitionNonce, 1, false).code);
	EXPECT_EQ(-1, authoritativeRank(player));
	EXPECT_TRUE(markCustomKnightTransitionDone(player, transitionNonce, 1));
	EXPECT_EQ(0, authoritativeRank(player));
	player->setZone(trainerWorld().zone);
	static_cast<EarnedPlayer*>(player.get())->setProcessServer(
			trainerWorld().processServer);
	EXPECT_EQ(TrainingCode::INSUFFICIENT_XP,
			prepareTraining(manager, player, trainer).code);
}

TEST(EarnedFrsStateTest, VoluntaryCustomAdmissionReplayPreservesPlayerOvertChoice) {
	ScopedEarnedMode mode("EARNED_RANKS");
	ScopedKnightPolicyMode pvpMode("VOLUNTARY_OVERT_PVE");
	auto player = makePlayer(false, 7012);
	PlayerObject* ghost = player->getPlayerObject();
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_title_jedi_rank_03");
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_rank_light_novice");
	player->setFactionStatus(FactionStatus::OVERT);
	ASSERT_TRUE(ensureMigrated(player));
	const uint64_t transitionNonce = 0x710000000012ULL;
	EXPECT_EQ(CustomAdmissionCode::COMPLETE,
			admitCustomKnight(player, transitionNonce, 1, false).code);
	EXPECT_EQ(static_cast<int>(FactionStatus::COVERT), player->getFactionStatus());
	player->setFactionStatus(FactionStatus::OVERT);
	EXPECT_EQ(CustomAdmissionCode::COMPLETE,
			admitCustomKnight(player, transitionNonce, 1, false).code);
	EXPECT_EQ(static_cast<int>(FactionStatus::OVERT), player->getFactionStatus());
	EXPECT_TRUE(verifyCustomKnightAdmission(player, transitionNonce, 1));
}

TEST(EarnedFrsStateTest, CompletedCustomAdmissionReplayPreservesLaterRankAndPendingRobe) {
	ScopedEarnedMode mode("EARNED_RANKS");
	ScopedKnightPolicyMode pvpMode("FORCED_OVERT_PVP");
	auto player = makePlayer(false, 7013);
	PlayerObject* ghost = player->getPlayerObject();
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_title_jedi_rank_03");
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_rank_light_novice");
	ASSERT_TRUE(ensureMigrated(player));
	const uint64_t transitionNonce = 0x710000000013ULL;
	ASSERT_EQ(CustomAdmissionCode::COMPLETE,
			admitCustomKnight(player, transitionNonce, 1, false).code);
	ASSERT_TRUE(markCustomKnightTransitionDone(player, transitionNonce, 1));
	const NpcDeathRewardSource death = {0x701300, 1, 0x701301};
	ASSERT_EQ(RewardDeliveryCode::AWARDED,
			awardNpcDeathReward(player, death, 10000, false).code);
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x917013);
	TrainingQuote quote = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, quote.code);
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"force_rank_light_rank_01");
	ASSERT_EQ(TrainingCode::COMPLETE,
			commitTraining(manager, player, trainer, quote.nonce).code);
	ASSERT_EQ(1, authoritativeRank(player));
	ASSERT_EQ(0, authoritativeExperience(player));
	EXPECT_TRUE(markCustomKnightTransitionDone(player, transitionNonce, 1));
	EXPECT_EQ(1, authoritativeRank(player));
	EXPECT_EQ(0, authoritativeExperience(player));
	Locker playerLocker(player);
	Locker ghostLocker(ghost, player);
	RobeEntitlement pending;
	ASSERT_TRUE(nextPendingRobeEntitlementLocked(
			ghost, player->getObjectID(), pending));
	EXPECT_EQ(0, pending.rewardRank);
	ghost->setScreenPlayData(dataNamespace(), customTransitionKey(),
			"1;999999;1241;1");
	ghost->setScreenPlayData(dataNamespace(), customTransitionDoneKey(),
			"1;999999;1241;1");
	ghostLocker.release();
	playerLocker.release();
	EXPECT_EQ(-1, authoritativeRank(player));
}

TEST(EarnedFrsStateTest, CompletedCustomKnightRepairsMissingTitleWithoutResettingEarnedRankOrRobe) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 7014);
	PlayerObject* ghost = player->getPlayerObject();
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_rank_01");
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(1);
	ghost->addExperience("force_rank_xp", 4321, false);
	const uint64_t transitionNonce = 0x710000000014ULL;
	const uint64_t robeNonce = 0x710000000114ULL;
	ghost->setScreenPlayData(dataNamespace(), "snapshot",
			"2;C;0;-1;0;T;1;1;4321;E;0;0");
	ghost->setScreenPlayData(dataNamespace(), customTransitionKey(),
			"1;7014;124244813938708;1");
	ghost->setScreenPlayData(dataNamespace(), customTransitionDoneKey(),
			"1;7014;124244813938708;1");
	StringBuffer robes;
	robes << "1;1;0,E,7014," << robeNonce << ",1,"
			<< canonicalRobeTemplate(1, 0) << ",0,0";
	const String originalRobes = robes.toString();
	ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(), originalRobes);

	// The minimal fixture has no loaded skill grant service. A failed repair is
	// retryable and must not re-enter the original Rank-0/XP-0 admission path.
	EXPECT_FALSE(ensureMigrated(player, false));
	EXPECT_EQ(1, ghost->getFrsData()->getRank());
	EXPECT_EQ(4321, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(originalRobes, ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()));
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_rank_03"));

	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_title_jedi_rank_03");
	EXPECT_TRUE(ensureMigrated(player, false));
	EXPECT_EQ(1, authoritativeRank(player));
	EXPECT_EQ(4321, authoritativeExperience(player));
	EXPECT_EQ(originalRobes, ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()));
	EXPECT_TRUE(markCustomKnightTransitionDone(player, transitionNonce, 1));
}

TEST(EarnedFrsStateTest, CompletedCustomKnightIdentityMismatchNeverRepairsTitle) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 7015);
	PlayerObject* ghost = player->getPlayerObject();
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;C;0;-1;0;T;1;0;0;E;0;0");
	ghost->setScreenPlayData(dataNamespace(), customTransitionKey(), "1;9999;7015;1");
	ghost->setScreenPlayData(dataNamespace(), customTransitionDoneKey(), "1;9999;7015;1");
	ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(),
			"1;1;0,E,9999,7016,1,object/tangible/wearables/robe/robe_jedi_light_s01.iff,0,0");

	EXPECT_FALSE(ensureMigrated(player, false));
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_rank_03"));
	EXPECT_FALSE(markCustomKnightTransitionDone(player, 7015, 1));
}

TEST(EarnedFrsStateTest, ProductionMigrationArchivesAndResetsOnceWhileKeepingLegacyKnight) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 100);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(8);
	ghost->addExperience("force_rank_xp", 12345, false);
	ghost->addPermissionGroup("LightEnclaveRank11", false);
	ghost->addPermissionGroup("DarkEnclaveRank9", false);

	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_EQ(String("2;C;1;8;12345;L;1;0;0;E;0;0"), snapshot(ghost));
	EXPECT_EQ(4, ghost->getJediState());
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
	EXPECT_TRUE(hasExactSkill(player, "force_title_jedi_rank_03"));
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_rank_04"));
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_master"));
	EXPECT_TRUE(ghost->hasPermissionGroup("LightEnclaveRank0"));
	EXPECT_FALSE(ghost->hasPermissionGroup("LightEnclaveRank11"));
	EXPECT_FALSE(ghost->hasPermissionGroup("DarkEnclaveRank9"));

	ghost->addExperience("force_rank_xp", 77, false);
	syncExperience(player);
	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_EQ(77, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("2;C;1;8;12345;L;1;0;77;E;0;0"), snapshot(ghost));
}

TEST(EarnedFrsStateTest, ProductionMigrationResumesPendingRecordWithoutRearchivingPartialWrites) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 200);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(2);
	ghost->getFrsData()->setRank(4);
	ghost->addExperience("force_rank_xp", 900, false);
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;P;2;9;5000;L;2;0;0;E;0;0");

	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_EQ(8, ghost->getJediState());
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("2;C;2;9;5000;L;2;0;0;E;0;0"), snapshot(ghost));
}

TEST(EarnedFrsStateTest, ProductionProjectsCouncilJediStateOnlyForValidatedMembers) {
	ScopedEarnedMode mode("EARNED_RANKS");

	auto light = makePlayer(true, 225);
	PlayerObject* lightGhost = light->getPlayerObject();
	lightGhost->getFrsData()->setCouncilType(1);
	lightGhost->getFrsData()->setRank(5);
	ASSERT_EQ(0, lightGhost->getJediState());
	ASSERT_TRUE(ensureMigrated(light));
	EXPECT_EQ(4, lightGhost->getJediState());
	lightGhost->setJediState(0, false);
	ASSERT_TRUE(ensureMigrated(light));
	EXPECT_EQ(4, lightGhost->getJediState());

	auto dark = makePlayer(true, 226);
	PlayerObject* darkGhost = dark->getPlayerObject();
	darkGhost->getFrsData()->setCouncilType(2);
	darkGhost->getFrsData()->setRank(5);
	ASSERT_EQ(0, darkGhost->getJediState());
	ASSERT_TRUE(ensureMigrated(dark));
	EXPECT_EQ(8, darkGhost->getJediState());
	darkGhost->setJediState(4, false);
	ASSERT_TRUE(ensureMigrated(dark));
	EXPECT_EQ(8, darkGhost->getJediState());

	auto nonmember = makePlayer(false, 227);
	PlayerObject* nonmemberGhost = nonmember->getPlayerObject();
	nonmemberGhost->getFrsData()->setCouncilType(0);
	nonmemberGhost->getFrsData()->setRank(-1);
	nonmemberGhost->setJediState(2, false);
	ASSERT_TRUE(ensureMigrated(nonmember));
	EXPECT_EQ(2, nonmemberGhost->getJediState());

	auto corrupt = makePlayer(true, 228);
	PlayerObject* corruptGhost = corrupt->getPlayerObject();
	corruptGhost->getFrsData()->setCouncilType(2);
	corruptGhost->getFrsData()->setRank(5);
	corruptGhost->setJediState(4, false);
	corruptGhost->setScreenPlayData(dataNamespace(), "snapshot", "future;record");
	EXPECT_FALSE(ensureMigrated(corrupt));
	EXPECT_EQ(4, corruptGhost->getJediState());
}

TEST(EarnedFrsStateTest, ProductionMigrationClearsStaleXpForRankMinusOneWithoutGrantingCouncil) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 300);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(-1);
	ghost->addExperience("force_rank_xp", 321, false);

	ghost->addPermissionGroup("LightEnclaveRank11", false);
	Reference<FrsManager*> manager = new EarnedTestManager();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	manager->validatePlayerData(player, false);
	EXPECT_EQ(-1, ghost->getFrsData()->getRank());
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(0, ghost->getFrsData()->getCouncilType());
	EXPECT_EQ(String("2;C;1;-1;321;N;0;-1;0;E;0;0"), snapshot(ghost));
	EXPECT_FALSE(ghost->hasPermissionGroup("LightEnclaveRank11"));
}

TEST(EarnedFrsStateTest, ProductionMigrationDoesNotGrantRankForAdminTitleAlone) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 350, 2);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(0);
	ghost->getFrsData()->setRank(-1);
	ghost->addExperience("force_rank_xp", 654, false);

	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_EQ(-1, ghost->getFrsData()->getRank());
	EXPECT_EQ(0, ghost->getFrsData()->getCouncilType());
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("2;C;0;-1;654;N;0;-1;0;E;0;0"), snapshot(ghost));
	EXPECT_TRUE(KnightPvpPolicy::isProtectedKnight(player));
	Reference<FrsManager*> manager = new EarnedTestManager();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	manager->adjustFrsExperience(player, 50, false);
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, ProductionMigrationPersistsConsistentHigherLegacyIdentity) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 375, 3);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(8);

	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_rank_04"));
	EXPECT_FALSE(hasExactSkill(player, "force_title_jedi_master"));
	EXPECT_TRUE(hasLegacyRecognizedIdentity(player));
	EXPECT_TRUE(KnightPvpPolicy::isProtectedKnight(player));
}

TEST(EarnedFrsStateTest, LegacyRecognizedRankZeroRobeDecisionIsIdempotentAndFailsClosed) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 377, 3);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(8);
	ASSERT_TRUE(ensureMigrated(player));
	ASSERT_TRUE(ensureLegacyRankZeroRobeEntitlement(player));
	const String first = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	std::vector<RobeEntitlement> entries;
	ASSERT_TRUE(decodeRobeEntitlements(first.toCharArray(), entries));
	ASSERT_EQ(1u, entries.size());
	EXPECT_EQ(0, entries[0].rewardRank);
	EXPECT_EQ(player->getObjectID(), entries[0].playerID);
	EXPECT_EQ(1, entries[0].council);
	EXPECT_NE(0u, entries[0].rewardNonce);
	ASSERT_TRUE(ensureLegacyRankZeroRobeEntitlement(player));
	EXPECT_EQ(first, ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()));
	ghost->getFrsData()->setRank(3);
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;C;1;8;0;L;1;3;0;E;0;0");
	ASSERT_TRUE(ensureLegacyRankZeroRobeEntitlement(player));
	EXPECT_EQ(3, ghost->getFrsData()->getRank());
	EXPECT_EQ(first, ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()));
	ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(), "not-a-journal");
	EXPECT_FALSE(ensureLegacyRankZeroRobeEntitlement(player));
}

TEST(EarnedFrsStateTest, RobeRecoveryRoutePreservesOnlyCanonicalPreKnightFallback) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto preKnight = makePlayer(false, 378);
	EXPECT_TRUE(ensureMigrated(preKnight));
	EXPECT_EQ(RobeRecoveryRoute::LEGACY_FALLBACK, robeRecoveryRoute(preKnight));

	auto member = makePlayer(true, 379, 3);
	PlayerObject* memberGhost = member->getPlayerObject();
	memberGhost->getFrsData()->setCouncilType(1);
	memberGhost->getFrsData()->setRank(8);
	ASSERT_TRUE(ensureMigrated(member));
	EXPECT_EQ(RobeRecoveryRoute::EARNED_JOURNAL, robeRecoveryRoute(member));

	memberGhost->setScreenPlayData(dataNamespace(), "snapshot", "future;record");
	EXPECT_EQ(RobeRecoveryRoute::FAIL_CLOSED, robeRecoveryRoute(member));

	auto incomplete = makePlayer(false, 380);
	PlayerObject* incompleteGhost = incomplete->getPlayerObject();
	incompleteGhost->getFrsData()->setCouncilType(1);
	incompleteGhost->getFrsData()->setRank(0);
	incompleteGhost->setScreenPlayData(dataNamespace(), "snapshot",
			"2;C;0;-1;0;T;1;0;0;E;0;0");
	EXPECT_EQ(RobeRecoveryRoute::FAIL_CLOSED, robeRecoveryRoute(incomplete));
}

TEST(EarnedFrsStateTest, ProductionProjectionClearsOnlyObsoleteSelectedFrsRankTitle) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 390);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(8);
	static_cast<EarnedGhost*>(ghost)->setRawTitle("force_rank_light_rank_08");

	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_TRUE(ghost->getTitle().isEmpty());

	static_cast<EarnedGhost*>(ghost)->setRawTitle("force_title_jedi_rank_04");
	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_TRUE(ghost->getTitle().isEmpty());

	static_cast<EarnedGhost*>(ghost)->setRawTitle("force_title_jedi_master");
	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_TRUE(ghost->getTitle().isEmpty());

	static_cast<EarnedGhost*>(ghost)->setRawTitle("jedi_light_side_master_master");
	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_EQ(String("jedi_light_side_master_master"), ghost->getTitle());
}

TEST(EarnedFrsStateTest, MigratedPlayerLatchSurvivesMissingOrInvalidModeConfiguration) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 395);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(5);
	ghost->addExperience("force_rank_xp", 100, false);
	ASSERT_TRUE(ensureMigrated(player));

	ConfigManager::instance()->setString(configKey(), "misspelled_mode");
	EXPECT_TRUE(isEnabledFor(player));
	ghost->getFrsData()->setRank(9);
	ghost->addExperience("force_rank_xp", 25, false);
	ASSERT_TRUE(ensureMigrated(player));
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));

	Reference<FrsManager*> manager = new EarnedTestManager();
	retainedManagers().push_back(manager);
	manager->setPlayerRank(player, 7);
	manager->adjustFrsExperience(player, 50, false);
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_EQ(50, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(50, authoritativeExperience(player));
}

TEST(EarnedFrsStateTest, ProductionAwardMigratesBeforeFirstXpAndOldRankMutationIsBlocked) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 400);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(7);
	ghost->addExperience("force_rank_xp", 444, false);
	Reference<FrsManager*> manager = new EarnedTestManager();
	retainedManagers().push_back(manager);

	manager->adjustFrsExperience(player, 50, false);
	EXPECT_EQ(String("2;C;1;7;444;L;1;0;50;E;0;0"), snapshot(ghost));
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_EQ(50, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(50, authoritativeExperience(player));

	manager->setPlayerRank(player, 6);
	manager->promotePlayer(player);
	manager->demotePlayer(player);
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	EXPECT_EQ(50, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, NpcDeathRewardMigratesThenUsesFullSourceTupleOnce) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 450);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(6);
	ghost->addExperience("force_rank_xp", 900, false);

	const NpcDeathRewardSource first = {0x1001, 7, 90001};
	RewardDeliveryResult awarded = awardNpcDeathReward(player, first, 125, false);
	ASSERT_EQ(RewardDeliveryCode::AWARDED, awarded.code);
	EXPECT_EQ(125, awarded.awarded);
	EXPECT_EQ(125, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(125, authoritativeExperience(player));
	EXPECT_TRUE(ghost->getScreenPlayData(dataNamespace(), "rewardPending").isEmpty());

	EXPECT_EQ(RewardDeliveryCode::DUPLICATE,
			awardNpcDeathReward(player, first, 125, false).code);
	EXPECT_EQ(125, ghost->getExperience("force_rank_xp"));
	const NpcDeathRewardSource distinctDeath = {0x1001, 7, 90002};
	EXPECT_EQ(RewardDeliveryCode::AWARDED,
			awardNpcDeathReward(player, distinctDeath, 25, false).code);
	EXPECT_EQ(150, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, RaidReceiptsPayCanonicalNormalSignatureAndLaterGenerationsOnce) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makeRaidRewardPlayer(460);
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_TRUE(ensureMigrated(player));

	ASSERT_TRUE(seedRaidIntent(player, 1, KnightRaids::Kind::NORMAL));
	const std::string first = KnightRaids::rewardKey(
			player->getObjectID(), 1, KnightRaids::Kind::NORMAL);
	EXPECT_EQ("raid:460:1:1", first);
	ASSERT_TRUE(EarnedFrsEvents::deliverRaidReward(player, first, 1, 3000));
	EXPECT_EQ(3000, ghost->getExperience("force_rank_xp"));
	EXPECT_FALSE(EarnedFrsEvents::hasPendingRaidReceipt(player));
	EXPECT_TRUE(EarnedFrsEvents::releaseRaidReceipt(player, first, 1));
	EXPECT_EQ(String("1;460;1;1;3000;P"),
			ghost->getScreenPlayData(dataNamespace(), "raidReceipt"));
	EXPECT_TRUE(EarnedFrsEvents::deliverRaidReward(player, first, 1, 3000));
	EXPECT_EQ(3000, ghost->getExperience("force_rank_xp"));

	ASSERT_TRUE(seedRaidIntent(player, 2, KnightRaids::Kind::SIGNATURE));
	const std::string second = KnightRaids::rewardKey(
			player->getObjectID(), 2, KnightRaids::Kind::SIGNATURE);
	EXPECT_EQ("raid:460:2:2", second);
	ASSERT_TRUE(EarnedFrsEvents::deliverRaidReward(player, second, 2, 12000));
	EXPECT_EQ(15000, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("1;460;2;2;12000;P"),
			ghost->getScreenPlayData(dataNamespace(), "raidReceipt"));

	ASSERT_TRUE(seedRaidIntent(player, 3, KnightRaids::Kind::NORMAL));
	const std::string third = KnightRaids::rewardKey(
			player->getObjectID(), 3, KnightRaids::Kind::NORMAL);
	ASSERT_TRUE(EarnedFrsEvents::deliverRaidReward(player, third, 3, 3000));
	EXPECT_EQ(18000, ghost->getExperience("force_rank_xp"));
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(player, second, 2, 12000));
	EXPECT_EQ(18000, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, NpcDeathRewardNotifyTrueCommitsActualAmountOnlyOnce) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 451);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	const NpcDeathRewardSource source = {0x1002, 1, 90003};
	const RewardDeliveryResult awarded = awardNpcDeathReward(player, source, 125, true);
	EXPECT_EQ(RewardDeliveryCode::AWARDED, awarded.code);
	EXPECT_EQ(125, awarded.awarded);
	EXPECT_EQ(125, authoritativeExperience(player));
	const RewardDeliveryResult duplicate = awardNpcDeathReward(player, source, 125, true);
	EXPECT_EQ(RewardDeliveryCode::DUPLICATE, duplicate.code);
	EXPECT_EQ(0, duplicate.awarded);
	EXPECT_EQ(125, authoritativeExperience(player));
}

TEST(EarnedFrsStateTest, NpcDeathRewardNotifyTrueReportsPartialButNotFullCap) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 452);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	ghost->addExperience("force_rank_xp", 1999999950, false);
	syncExperience(player);
	const RewardDeliveryResult partial = awardNpcDeathReward(player, {0x1003, 1, 90004}, 125, true);
	EXPECT_EQ(RewardDeliveryCode::AWARDED, partial.code);
	EXPECT_EQ(50, partial.awarded);
	EXPECT_EQ(2000000000, authoritativeExperience(player));
	const RewardDeliveryResult capped = awardNpcDeathReward(player, {0x1003, 2, 90005}, 125, true);
	EXPECT_EQ(RewardDeliveryCode::CAPPED, capped.code);
	EXPECT_EQ(0, capped.awarded);
	EXPECT_EQ(2000000000, authoritativeExperience(player));
}

TEST(EarnedFrsStateTest, RaidReceiptRejectsForeignAlteredStaleMissingAndCorruptAuthority) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makeRaidRewardPlayer(461);
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_TRUE(ensureMigrated(player));
	ASSERT_TRUE(seedRaidIntent(player, 4, KnightRaids::Kind::NORMAL));
	const std::string valid = KnightRaids::rewardKey(
			player->getObjectID(), 4, KnightRaids::Kind::NORMAL);

	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(
			player, "raid:999:4:1", 4, 3000));
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(player, valid, 4, 2999));
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(
			player, "raid:461:3:1", 3, 3000));
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));

	ghost->setScreenPlayData(dataNamespace(), "raidReceipt", "1;999;3;1;3000;P");
	EXPECT_TRUE(EarnedFrsEvents::hasPendingRaidReceipt(player));
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(player, valid, 4, 3000));
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));

	ghost->setScreenPlayData(dataNamespace(), "raidReceipt", "1;461;3;1;3000;R");
	EXPECT_TRUE(EarnedFrsEvents::hasPendingRaidReceipt(player));
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(player, valid, 4, 3000));

	ghost->setScreenPlayData(dataNamespace(), "raidReceipt", "1;461;5;1;3000;P");
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(player, valid, 4, 3000));

	ghost->setScreenPlayData(dataNamespace(), "raidReceipt",
			"1;461;18446744073709551616;1;3000;P");
	EXPECT_TRUE(EarnedFrsEvents::hasPendingRaidReceipt(player));
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(player, valid, 4, 3000));
	EXPECT_FALSE(EarnedFrsEvents::releaseRaidReceipt(player, valid, 4));

	auto noIntent = makeRaidRewardPlayer(462);
	PlayerObject* noIntentGhost = noIntent->getPlayerObject();
	ASSERT_TRUE(ensureMigrated(noIntent));
	KnightRaids::Snapshot schedule;
	schedule.ownerID = noIntent->getObjectID();
	schedule.nextAppointment = 100500;
	const std::string scheduleEncoded = KnightRaids::encode(schedule);
	ASSERT_FALSE(scheduleEncoded.empty());
	noIntentGhost->setScreenPlayData(KnightRaids::Manager::dataNamespace(),
			"snapshot", scheduleEncoded.c_str());
	const std::string unauthorized = KnightRaids::rewardKey(
			noIntent->getObjectID(), 1, KnightRaids::Kind::NORMAL);
	EXPECT_FALSE(EarnedFrsEvents::deliverRaidReward(
			noIntent, unauthorized, 1, 3000));
	EXPECT_EQ(0, noIntentGhost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, PaidRaidReceiptSurvivesIntentAckAndHistoryEviction) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makeRaidRewardPlayer(463);
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_TRUE(ensureMigrated(player));
	ASSERT_TRUE(seedRaidIntent(player, 10, KnightRaids::Kind::NORMAL));
	const std::string raid = KnightRaids::rewardKey(
			player->getObjectID(), 10, KnightRaids::Kind::NORMAL);
	ASSERT_TRUE(EarnedFrsEvents::deliverRaidReward(player, raid, 10, 3000));
	ASSERT_EQ(KnightRaids::ManagerCode::UPDATED,
			KnightRaids::Manager::instance().acknowledgeReward(player, 10, raid));
	EXPECT_FALSE(EarnedFrsEvents::hasPendingRaidReceipt(player));
	EXPECT_EQ(String("1;463;10;1;3000;P"),
			ghost->getScreenPlayData(dataNamespace(), "raidReceipt"));

	for (uint64_t index = 0; index < 65; ++index) {
		const NpcDeathRewardSource ordinary = {
				0x7000 + index, 1, 97000 + index};
		ASSERT_EQ(RewardDeliveryCode::AWARDED,
				awardNpcDeathReward(player, ordinary, 1, false).code);
	}
	EXPECT_EQ(3065, ghost->getExperience("force_rank_xp"));

	ASSERT_TRUE(seedRaidIntent(player, 10, KnightRaids::Kind::NORMAL));
	EXPECT_TRUE(EarnedFrsEvents::deliverRaidReward(player, raid, 10, 3000));
	EXPECT_EQ(3065, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, PreparedRaidReceiptResumesJournalWithoutDoublePayment) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makeRaidRewardPlayer(464);
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_TRUE(ensureMigrated(player));
	ASSERT_TRUE(seedRaidIntent(player, 20, KnightRaids::Kind::SIGNATURE));
	const std::string raid = KnightRaids::rewardKey(
			player->getObjectID(), 20, KnightRaids::Kind::SIGNATURE);
	ghost->setScreenPlayData(dataNamespace(), "raidReceipt", "1;464;20;2;12000;R");
	EXPECT_TRUE(EarnedFrsEvents::hasPendingRaidReceipt(player));

	const NpcDeathRewardSource source = {
			player->getObjectID(), 20,
			static_cast<uint64_t>(KnightRaids::Kind::SIGNATURE)};
	ASSERT_EQ(RewardDeliveryCode::AWARDED,
			awardNpcDeathReward(player, source, 12000, false, true).code);
	ASSERT_EQ(12000, ghost->getExperience("force_rank_xp"));

	ASSERT_TRUE(EarnedFrsEvents::deliverRaidReward(player, raid, 20, 12000));
	EXPECT_EQ(12000, ghost->getExperience("force_rank_xp"));
	EXPECT_FALSE(EarnedFrsEvents::hasPendingRaidReceipt(player));
	EXPECT_EQ(String("1;464;20;2;12000;P"),
			ghost->getScreenPlayData(dataNamespace(), "raidReceipt"));
}

TEST(EarnedFrsStateTest, InterruptedRewardRecoversBeforeLoginProjectionAndTraining) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 451);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");

	// Crash point: intent is durable and XP landed, but the authoritative snapshot
	// and replay history did not. Login recovery must commit it before projection.
	ghost->setScreenPlayData(dataNamespace(), "rewardPending",
			"1;4097;3;91001;15000;0;15000");
	ghost->addExperience("force_rank_xp", 15000, false);
	ASSERT_TRUE(ensureMigrated(player, false));
	EXPECT_EQ(15000, authoritativeExperience(player));
	EXPECT_EQ(15000, ghost->getExperience("force_rank_xp"));
	EXPECT_TRUE(ghost->getScreenPlayData(dataNamespace(), "rewardPending").isEmpty());

	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x910451);
	TrainingQuote quote = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, quote.code);
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_rank_01");
	ASSERT_EQ(TrainingCode::COMPLETE,
			commitTraining(manager, player, trainer, quote.nonce).code);
	EXPECT_EQ(5000, authoritativeExperience(player));

	const NpcDeathRewardSource next = {0x1002, 1, 91002};
	EXPECT_EQ(RewardDeliveryCode::AWARDED,
			awardNpcDeathReward(player, next, 200, false).code);
	EXPECT_EQ(5200, ghost->getExperience("force_rank_xp"));
	const NpcDeathRewardSource interrupted = {4097, 3, 91001};
	EXPECT_EQ(RewardDeliveryCode::DUPLICATE,
			awardNpcDeathReward(player, interrupted, 15000, false).code);
	EXPECT_EQ(5200, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, NpcDeathRewardRejectsTitleOnlyNonmember) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 452);
	PlayerObject* ghost = player->getPlayerObject();
	static_cast<EarnedGhost*>(ghost)->setRawTitle("force_rank_light_master");
	const NpcDeathRewardSource source = {0x2001, 1, 92001};
	EXPECT_EQ(RewardDeliveryCode::NOT_MEMBER,
			awardNpcDeathReward(player, source, 500, false).code);
	EXPECT_EQ(0, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, PreparedEventReceiptBlocksUnrelatedXpAndTraining) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 4521);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	ghost->addExperience("force_rank_xp", 10000, false);
	syncExperience(player);
	ghost->setScreenPlayData(dataNamespace(), "gcwReceipt",
			"1;talus_rebel;7;5000;R");
	const NpcDeathRewardSource unrelated = {0x2201, 1, 92011};
	EXPECT_EQ(RewardDeliveryCode::CORRUPT_STATE,
			awardNpcDeathReward(player, unrelated, 500, false).code);
	EXPECT_EQ(10000, ghost->getExperience("force_rank_xp"));
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x917521);
	EXPECT_EQ(TrainingCode::CORRUPT_STATE,
			prepareTraining(manager, player, trainer).code);
	EXPECT_TRUE(ghost->getScreenPlayData(dataNamespace(), "training").isEmpty());
	EXPECT_EQ(RewardDeliveryCode::AWARDED,
			awardNpcDeathReward(player, unrelated, 500, false, true).code);
	EXPECT_EQ(10500, ghost->getExperience("force_rank_xp"));
	ghost->setScreenPlayData(dataNamespace(), "gcwReceipt",
			"1;talus_rebel;7;5000;P");
	EXPECT_FALSE(hasPreparedExternalReward(player));
	ghost->setScreenPlayData(dataNamespace(), "gcwReceipt", "garbage;P");
	EXPECT_TRUE(hasPreparedExternalReward(player));
	EXPECT_EQ(RewardDeliveryCode::CORRUPT_STATE,
			awardNpcDeathReward(player, {0x2202, 1, 92012}, 500, false).code);
	ghost->deleteScreenPlayData(dataNamespace(), "gcwReceipt");
	ghost->setScreenPlayData(dataNamespace(), "raidReceipt",
			"1;999;1;1;3000;P");
	EXPECT_TRUE(hasPreparedExternalReward(player));
	ghost->setScreenPlayData(dataNamespace(), "raidReceipt",
			"1;4521;1;1;3000;P");
	EXPECT_FALSE(hasPreparedExternalReward(player));
}

TEST(EarnedFrsStateTest, DeferredAdjustmentsPreserveOrderAtFloor) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 4522);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	manager->setLoadedRankData();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));

	ghost->setScreenPlayData(dataNamespace(), "gcwReceipt", "garbage;P");
	manager->adjustFrsExperience(player, -100, false);
	manager->adjustFrsExperience(player, 100, false);
	EXPECT_EQ(0, authoritativeExperience(player));
	ghost->setScreenPlayData(dataNamespace(), "gcwReceipt",
			"1;talus_rebel;8;5000;P");
	std::this_thread::sleep_for(std::chrono::milliseconds(1300));
	EXPECT_EQ(100, authoritativeExperience(player));

}

TEST(EarnedFrsStateTest, DeferredAdjustmentsPreserveOrderAtConfiguredCap) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto capPlayer = makePlayer(true, 4523);
	PlayerObject* capGhost = capPlayer->getPlayerObject();
	capGhost->getFrsData()->setCouncilType(1);
	capGhost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(capPlayer));
	static_cast<EarnedPlayer*>(capPlayer.get())->addExactSkill("force_rank_light_novice");
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	manager->setLoadedRankData();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	const int cap = 2000000000;
	static_cast<EarnedGhost*>(capGhost)->setExperienceCap("force_rank_xp", cap);
	capGhost->addExperience("force_rank_xp", cap - 50, false);
	syncExperience(capPlayer);
	ASSERT_EQ(cap - 50, authoritativeExperience(capPlayer));
	capGhost->setScreenPlayData(dataNamespace(), "gcwReceipt", "garbage;P");
	manager->adjustFrsExperience(capPlayer, 100, false);
	manager->adjustFrsExperience(capPlayer, -100, false);
	EXPECT_EQ(cap - 50, authoritativeExperience(capPlayer));
	capGhost->setScreenPlayData(dataNamespace(), "gcwReceipt",
			"1;talus_rebel;9;5000;P");
	std::this_thread::sleep_for(std::chrono::milliseconds(1300));
	EXPECT_EQ(cap - 100, authoritativeExperience(capPlayer));
}

TEST(EarnedFrsStateTest, NativeEvidenceIsDisabledBoundedAndRejectsStaleSupport) {
	auto actor = makePlayer(true, 453);
	{
		ScopedEarnedMode legacy("LEGACY_COMPETITIVE");
		ThreatMap map(nullptr);
		map.addEarnedEffectiveDamage(actor, 50);
		std::vector<EarnedFrsParticipationEvidence> evidence;
		map.copyEarnedParticipation(evidence);
		EXPECT_TRUE(evidence.empty());
		EXPECT_EQ(0u, map.captureEarnedEvidenceGeneration());
	}
	{
		ScopedEarnedMode earned("EARNED_RANKS");
		auto godPlayer = makePlayer(true, 0x5FFF);
		PlayerObject* godGhost = godPlayer->getPlayerObject();
		Reference<Ability*> adminAbility = new Ability("admin");
		godGhost->addAbility(adminAbility, false);
		godGhost->setAdminLevel(1);
		ASSERT_TRUE(godGhost->hasGodMode());
		godGhost->getFrsData()->setCouncilType(1);
		godGhost->getFrsData()->setRank(0);
		ASSERT_TRUE(ensureMigrated(godPlayer));
		static_cast<EarnedPlayer*>(godPlayer.get())->addExactSkill(
				"force_rank_light_novice");
		EXPECT_TRUE(EarnedFrsEvents::gcwEligibleEarnedMember(godPlayer));
		ThreatMap godMap(nullptr);
		const uint64 godGeneration = godMap.captureEarnedEvidenceGeneration();
		godMap.addEarnedEffectiveDamage(godPlayer, 50);
		godMap.taintEarnedEventIfAdministrative(godPlayer);
		godMap.addEarnedEffectiveSupport(godPlayer, 25, godGeneration);
		std::vector<EarnedFrsParticipationEvidence> godEvidence;
		godMap.copyEarnedParticipation(godEvidence);
		ASSERT_EQ(1u, godEvidence.size());
		EXPECT_EQ(50u, godEvidence[0].effectiveDamage);
		EXPECT_EQ(25u, godEvidence[0].effectiveSupport);
		EXPECT_FALSE(godMap.isEarnedEventTainted());
		godMap.taintEarnedEvent();
		EXPECT_TRUE(godMap.isEarnedEventTainted());

		ThreatMap bounded(nullptr);
		for (uint64 index = 0; index < 257; ++index) {
			actor->_setObjectID(0x6000 + index);
			bounded.addEarnedEffectiveDamage(actor, 1);
		}
		std::vector<EarnedFrsParticipationEvidence> boundedEvidence;
		bounded.copyEarnedParticipation(boundedEvidence);
		EXPECT_EQ(256u, boundedEvidence.size());
		EXPECT_TRUE(bounded.isEarnedParticipationOverflowed());

		ThreatMap disengaged(nullptr);
		const uint64 staleGeneration = disengaged.captureEarnedEvidenceGeneration();
		disengaged.addEarnedEffectiveDamage(actor, 10);
		disengaged.removeAll();
		disengaged.addEarnedEffectiveSupport(actor, 99, staleGeneration);
		std::vector<EarnedFrsParticipationEvidence> disengagedEvidence;
		disengaged.copyEarnedParticipation(disengagedEvidence);
		EXPECT_TRUE(disengagedEvidence.empty());

		ThreatMap map(nullptr);
		const uint64 generation = map.captureEarnedEvidenceGeneration();
		ASSERT_NE(0u, generation);
		map.addEarnedEffectiveDamage(actor, 50);
		map.addEarnedEffectiveSupport(actor, 25, generation);
		ASSERT_TRUE(map.claimEarnedDeath(0x3001, 93001));
		EXPECT_FALSE(map.claimEarnedDeath(0x3001, 93001));
		std::vector<EarnedFrsParticipationEvidence> evidence;
		map.copyEarnedParticipation(evidence);
		ASSERT_EQ(1u, evidence.size());
		EXPECT_EQ(50u, evidence[0].effectiveDamage);
		EXPECT_EQ(25u, evidence[0].effectiveSupport);

		ThreatMap duplicateCopy(map);
		duplicateCopy.discardEarnedRewardEvidence();
		EXPECT_FALSE(duplicateCopy.getEarnedDeathIdentity().isValid());
		map.resetEarnedLife();
		map.addEarnedEffectiveSupport(actor, 99, generation);
		evidence.clear();
		map.copyEarnedParticipation(evidence);
		EXPECT_TRUE(evidence.empty());
	}
}

TEST(EarnedFrsStateTest, NativeSourceClaimBlocksDuplicateAfterBoundedHistoryTurnsOver) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 454);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));

	ThreatMap victimLife(nullptr);
	ASSERT_TRUE(victimLife.claimEarnedDeath(0x4001, 94001));
	const EarnedFrsLifeIdentity identity = victimLife.getEarnedDeathIdentity();
	const NpcDeathRewardSource source = {
			identity.victimID, identity.lifeSequence, identity.deathTime};
	ASSERT_EQ(RewardDeliveryCode::AWARDED,
			awardNpcDeathReward(player, source, 10, false).code);
	for (uint64 index = 0; index < 70; ++index) {
		const NpcDeathRewardSource later = {0x5000 + index, 1, 95000 + index};
		ASSERT_EQ(RewardDeliveryCode::AWARDED,
				awardNpcDeathReward(player, later, 1, false).code);
	}
	EXPECT_FALSE(victimLife.claimEarnedDeath(0x4001, 94001));
	ThreatMap duplicateCopy(victimLife);
	duplicateCopy.discardEarnedRewardEvidence();
	EXPECT_FALSE(duplicateCopy.getEarnedDeathIdentity().isValid());
	EXPECT_EQ(80, ghost->getExperience("force_rank_xp"));

	const String history = ghost->getScreenPlayData(dataNamespace(), "rewardHistory");
	int separators = 0;
	for (int index = 0; index < history.length(); ++index) {
		if (history.charAt(index) == ';')
			++separators;
	}
	EXPECT_EQ(64, separators);
}

TEST(EarnedFrsStateTest, DroppedMajorContributorRemainsInPolicyDenominator) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto departed = makePlayer(true, 455);
	auto remaining = makePlayer(true, 456);
	ThreatMap map(nullptr);
	const uint64 departedGeneration = map.captureEarnedEvidenceGeneration();
	map.addEarnedEffectiveDamage(departed, 98);
	map.addEarnedEffectiveDamage(remaining, 2);
	map.addEarnedEffectiveSupport(departed, 20, departedGeneration);
	map.dropDamage(departed);
	map.addEarnedEffectiveSupport(departed, 50, departedGeneration);

	std::vector<EarnedFrsParticipationEvidence> evidence;
	map.copyEarnedParticipation(evidence);
	ASSERT_EQ(2u, evidence.size());
	bool foundInactiveDeparted = false;
	std::vector<EarnedFrsRewardPolicy::Participation> participation;
	for (const EarnedFrsParticipationEvidence& native : evidence) {
		EarnedFrsRewardPolicy::Participation row;
		row.actorID = native.actorID;
		row.currentFightDamage = native.effectiveDamage;
		if (native.actorID == departed->getObjectID()) {
			foundInactiveDeparted = !native.creditActive &&
					native.effectiveDamage == 98 && native.effectiveSupport == 0;
		}
		if (native.creditActive && native.actorID == remaining->getObjectID()) {
			row.ownerHasCurrentAction = true;
			row.sameZoneAndCell = true;
			row.nearbyAliveOnline = true;
			row.eligibleEarnedMember = true;
			row.opposingCouncil = true;
		}
		participation.push_back(row);
	}
	EXPECT_TRUE(foundInactiveDeparted);
	EarnedFrsRewardPolicy::Config config;
	const EarnedFrsRewardPolicy::EventIdentity event = {
			EarnedFrsRewardPolicy::EventKind::NPC_DEATH, 1};
	const auto awards = EarnedFrsRewardPolicy::apportion(config, event, 100,
			participation);
	ASSERT_EQ(1u, awards.size());
	EXPECT_EQ(remaining->getObjectID(), awards[0].recipientID);
	EXPECT_EQ(2u, awards[0].xp);

	map.addEarnedEffectiveDamage(departed, 1);
	evidence.clear();
	map.copyEarnedParticipation(evidence);
	bool reactivatedByFreshDamage = false;
	for (const EarnedFrsParticipationEvidence& native : evidence) {
		if (native.actorID == departed->getObjectID())
			reactivatedByFreshDamage = native.creditActive &&
					native.effectiveDamage == 99 && native.effectiveSupport == 0;
	}
	EXPECT_TRUE(reactivatedByFreshDamage);
}

TEST(EarnedFrsStateTest, ProductionMigrationFailsClosedForUnknownOrCorruptSnapshot) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 500);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(5);
	ghost->addExperience("force_rank_xp", 888, false);
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "3;C;1;5;888;L;1;0;0;E;0");

	EXPECT_FALSE(ensureMigrated(player));
	EXPECT_EQ(5, ghost->getFrsData()->getRank());
	EXPECT_EQ(888, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("3;C;1;5;888;L;1;0;0;E;0"), snapshot(ghost));

	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;P;1;-1;0;L;1;0;0;E;0;0");
	EXPECT_FALSE(ensureMigrated(player));
	EXPECT_EQ(5, ghost->getFrsData()->getRank());
	EXPECT_EQ(888, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("2;P;1;-1;0;L;1;0;0;E;0;0"), snapshot(ghost));

	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;P;0;-1;0;N;0;-1;999;E;0;0");
	EXPECT_FALSE(ensureMigrated(player));
	EXPECT_EQ(5, ghost->getFrsData()->getRank());
	EXPECT_EQ(888, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("2;P;0;-1;0;N;0;-1;999;E;0;0"), snapshot(ghost));

	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;P;1;5;0;L;1;-1;0;E;0;0");
	EXPECT_FALSE(ensureMigrated(player));
	EXPECT_EQ(5, ghost->getFrsData()->getRank());
	EXPECT_EQ(888, ghost->getExperience("force_rank_xp"));
	EXPECT_EQ(String("2;P;1;5;0;L;1;-1;0;E;0;0"), snapshot(ghost));

	const char* nonCanonical[] = {
		"2;C;1;5;888;L;1;0;0;E;0;0;",
		"2;C;+1;5;888;L;1;0;0;E;0;0",
		"2;C;1;05;888;L;1;0;0;E;0;0",
		"2;C;1;5;888;L;1;0;0;E; 0;0",
		"2;C;1;5;888;L;1;0;0;E;18446744073709551615;0"
	};
	for (const char* record : nonCanonical) {
		SCOPED_TRACE(record);
		ghost->setScreenPlayData(dataNamespace(), "snapshot", record);
		EXPECT_FALSE(ensureMigrated(player));
		EXPECT_EQ(String(record), snapshot(ghost));
	}
}

TEST(EarnedFrsStateTest, PendingSnapshotAcceptsOnlyDeterministicMigrationResults) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 550);
	PlayerObject* ghost = player->getPlayerObject();
	const int councils[] = {0, 1, 2};
	const int archiveRanks[] = {-1, 0, 11};
	const int pendingRanks[] = {-1, 0, 1};
	const int pendingExperiences[] = {0, 1};

	for (int legacy = 0; legacy <= 1; ++legacy) {
		for (int council : councils) {
			for (int archiveRank : archiveRanks) {
				const bool validLegacyMember = legacy == 1 && archiveRank >= 0 &&
						(council == 1 || council == 2);
				const int expectedRank = validLegacyMember ? 0 : -1;
				for (int pendingRank : pendingRanks) {
					for (int pendingExperience : pendingExperiences) {
						StringBuffer encoded;
						encoded << "2;P;" << council << ";" << archiveRank
								<< ";100;" << (legacy ? "L" : "N") << ";"
								<< (legacy ? council : 0) << ";" << pendingRank << ";"
				<< pendingExperience << ";E;0;0";
						const String record = encoded.toString();
						SCOPED_TRACE(record.toCharArray());
						ghost->getFrsData()->setCouncilType(1);
						ghost->getFrsData()->setRank(5);
						ghost->removeExperience("force_rank_xp", false);
						ghost->addExperience("force_rank_xp", 888, false);
						ghost->setScreenPlayData(dataNamespace(), "snapshot", record);

						const bool constructible = (!legacy || validLegacyMember) &&
								pendingRank == expectedRank && pendingExperience == 0;
						EXPECT_EQ(constructible, ensureMigrated(player));
						if (!constructible) {
							EXPECT_EQ(5, ghost->getFrsData()->getRank());
							EXPECT_EQ(888, ghost->getExperience("force_rank_xp"));
							EXPECT_EQ(record, snapshot(ghost));
						}
					}
				}
			}
		}
	}
}

TEST(EarnedFrsStateTest, CommittedSnapshotRejectsMembershipAndXpContradictions) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 575);
	PlayerObject* ghost = player->getPlayerObject();
	const int councils[] = {0, 1, 2};
	const int archiveRanks[] = {-1, 0, 11};
	const int earnedRanks[] = {-1, 0, 1};
	const int earnedExperiences[] = {0, 1};

	for (int legacy = 0; legacy <= 1; ++legacy) {
		for (int council : councils) {
			for (int archiveRank : archiveRanks) {
				const bool validLegacyMember = legacy == 1 && archiveRank >= 0 &&
						(council == 1 || council == 2);
				for (int earnedRank : earnedRanks) {
					for (int earnedExperience : earnedExperiences) {
						StringBuffer encoded;
						encoded << "2;C;" << council << ";" << archiveRank
								<< ";100;" << (legacy ? "L" : "N") << ";"
								<< (legacy ? council : 0) << ";" << earnedRank << ";"
				<< earnedExperience << ";E;0;0";
						const String record = encoded.toString();
						SCOPED_TRACE(record.toCharArray());
						ghost->getFrsData()->setCouncilType(1);
						ghost->getFrsData()->setRank(5);
						ghost->removeExperience("force_rank_xp", false);
						ghost->addExperience("force_rank_xp", 888, false);
						ghost->setScreenPlayData(dataNamespace(), "snapshot", record);

						const bool constructible = validLegacyMember ? earnedRank >= 0 :
								(!legacy && earnedRank == -1 && earnedExperience == 0);
						EXPECT_EQ(constructible, ensureMigrated(player));
						if (!constructible) {
							EXPECT_EQ(5, ghost->getFrsData()->getRank());
							EXPECT_EQ(888, ghost->getExperience("force_rank_xp"));
							EXPECT_EQ(record, snapshot(ghost));
						}
					}
				}
			}
		}
	}
}

TEST(EarnedFrsStateTest, ProductionTrainerQuoteCommitReplayAndPendingProjectionPreserveXp) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 590);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));

	manager->adjustFrsExperience(player, 15000, false);
	ASSERT_EQ(15000, authoritativeExperience(player));

	auto wrongTrainer = makeAssignedTrainer(manager.get(), player, 0x910001, "trainer_light_sentinel");
	EXPECT_EQ(TrainingCode::INVALID_TRAINER,
			prepareTraining(manager, player, wrongTrainer).code);
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x910002);

	TrainingQuote first = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, first.code);
	EXPECT_EQ(1, first.nextRank);
	EXPECT_EQ(10000, first.cost);
	EXPECT_NE(0u, first.nonce);
	EXPECT_EQ(first.nonce, prepareTraining(manager, player, trainer).nonce);

	// A normal award after quoting updates the authoritative snapshot. The old
	// quote becomes stale; its pre-XP value is never written back.
	manager->adjustFrsExperience(player, 5000, false);
	EXPECT_EQ(20000, authoritativeExperience(player));
	EXPECT_EQ(TrainingCode::STALE_QUOTE,
			commitTraining(manager, player, trainer, first.nonce).code);
	EXPECT_EQ(20000, authoritativeExperience(player));

	TrainingQuote second = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, second.code);
	EXPECT_NE(first.nonce, second.nonce);
	manager->setTrainingCost(1, 12000);
	EXPECT_EQ(TrainingCode::STALE_QUOTE,
			commitTraining(manager, player, trainer, second.nonce).code);
	EXPECT_EQ(20000, authoritativeExperience(player));
	manager->setTrainingCost(1, 10000);
	TrainingQuote third = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, third.code);
	EXPECT_NE(second.nonce, third.nonce);
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_rank_01");
	TrainingResult paid = commitTraining(manager, player, trainer, third.nonce);
	ASSERT_EQ(TrainingCode::COMPLETE, paid.code);
	EXPECT_EQ(1, paid.currentRank);
	EXPECT_EQ(10000, paid.experience);
	EXPECT_TRUE(ghost->hasPermissionGroup("LightEnclaveRank1"));
	EXPECT_EQ(TrainingCode::COMPLETE,
			commitTraining(manager, player, nullptr, third.nonce).code);

	// Simulate a crash after the paid rank/nonce snapshot committed but before
	// projection delivery completed. Later XP is part of the current snapshot,
	// not recomputed from the journal's pre-payment amount.
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_rank_02");
	ghost->setScreenPlayData(dataNamespace(), "snapshot",
			"2;C;1;0;0;L;1;2;4000;E;42;42");
	StringBuffer pending;
	pending << "1;A;" << player->getObjectID() << ";" << trainer->getObjectID()
			<< ";42;1;1;2;20000;24000;1;2";
	ghost->setScreenPlayData(dataNamespace(), "training", pending.toString());
	ghost->removeExperience("force_rank_xp", false);
	ghost->addExperience("force_rank_xp", 4777, false);
	syncExperience(player);
	TrainingResult recovered = commitTraining(manager, player, nullptr, 42);
	ASSERT_EQ(TrainingCode::COMPLETE, recovered.code);
	EXPECT_EQ(2, recovered.currentRank);
	EXPECT_EQ(4777, recovered.experience);
	EXPECT_EQ(4777, ghost->getExperience("force_rank_xp"));
	EXPECT_TRUE(ghost->getScreenPlayData(dataNamespace(), "training").isEmpty());
}

TEST(EarnedFrsStateTest, TrainerDiscussionProbeIsReadOnlyForLegacyPlayers) {
	auto player = makePlayer(true, 593);
	auto manager = makeLoadedFrsManager();
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x910101);

	{
		ScopedEarnedMode mode("LEGACY_COMPETITIVE");
		EXPECT_FALSE(canDiscussTraining(player, trainer));
		EXPECT_TRUE(snapshot(ghost).isEmpty());
		EXPECT_TRUE(ghost->getScreenPlayData(dataNamespace(), "training").isEmpty());
	}

	// The positive canDiscussTraining path obtains FrsManager from ZoneServer.
	// It remains a runtime/player acceptance check; this native fixture
	// deliberately does not add a production ZoneServer test setter.
}

TEST(EarnedFrsStateTest, ExpiredAndNonCanonicalTrainerQuotesFailClosed) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 595);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	manager->adjustFrsExperience(player, 10000, false);
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x920001);

	TrainingQuote quote = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, quote.code);
	StringBuffer expired;
	expired << "1;Q;" << player->getObjectID() << ";" << trainer->getObjectID()
			<< ";" << quote.nonce << ";1;0;1;10000;10000;1;2";
	ghost->setScreenPlayData(dataNamespace(), "training", expired.toString());
	EXPECT_EQ(TrainingCode::STALE_QUOTE,
			commitTraining(manager, player, trainer, quote.nonce).code);
	EXPECT_TRUE(ghost->getScreenPlayData(dataNamespace(), "training").isEmpty());

	ghost->setScreenPlayData(dataNamespace(), "training",
			"1;Q;595;9568257;18446744073709551615;1;0;1;10000;10000;1;2;");
	EXPECT_EQ(TrainingCode::CORRUPT_STATE,
			prepareTraining(manager, player, trainer).code);
}

TEST(EarnedFrsStateTest, ConfirmedApplyingRecoveryIgnoresLaterPriceAndTrainerState) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 598);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ASSERT_TRUE(ensureMigrated(player));
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	manager->adjustFrsExperience(player, 15000, false);
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x920101);

	TrainingQuote quote = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, quote.code);
	static_cast<EarnedPlayer*>(player.get())->addExactSkill("force_rank_light_rank_01");
	StringBuffer applying;
	applying << "1;A;" << player->getObjectID() << ";" << trainer->getObjectID()
			<< ";" << quote.nonce << ";1;0;1;10000;15000;1;2";
	ghost->setScreenPlayData(dataNamespace(), "training", applying.toString());

	// Q -> A is the confirmation boundary. A later config reload or trainer
	// despawn cannot invalidate or reprice the accepted transaction.
	manager->setTrainingCost(1, 12000);
	TrainingResult result = commitTraining(manager, player, nullptr, quote.nonce);
	ASSERT_EQ(TrainingCode::COMPLETE, result.code);
	EXPECT_EQ(1, result.currentRank);
	EXPECT_EQ(5000, result.experience);
	EXPECT_EQ(5000, authoritativeExperience(player));
	EXPECT_TRUE(ghost->getScreenPlayData(dataNamespace(), "training").isEmpty());
}

TEST(EarnedFrsStateTest, ProductionLegacyCompetitiveEntryPointsAreHardDisabled) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 600);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(6);
	ghost->addExperience("force_rank_xp", 777, false);
	Reference<FrsManager*> manager = new EarnedTestManager();
	retainedManagers().push_back(manager);

	manager->forcePhaseChange(player, 1, 6);
	manager->handleVotePetitionSui(player, nullptr, 1, 6);
	manager->handleAcceptPromotionSui(player, nullptr, 1, 6);
	manager->handleChallengeVoteIssueSui(player, nullptr, 1234);
	manager->handleVoteDemoteSui(player, nullptr, 1, 6, player->getObjectID());
	manager->issueArenaChallenge(player, 6);
	manager->acceptArenaChallenge(player, 1234);
	EXPECT_FALSE(manager->handleDarkCouncilDeath(player, player, false));
	manager->handleSuddenDeathLoss(player, nullptr);

	EXPECT_EQ(6, ghost->getFrsData()->getRank());
	EXPECT_EQ(777, ghost->getExperience("force_rank_xp"));
}

TEST(EarnedFrsStateTest, LoadedSkillManagerAwardsRealRankWithoutSecondXpDebit) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ASSERT_NE(nullptr, SkillManager::instance()->getSkill("force_rank_light_rank_01"));

	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 610);
	Reference<EarnedTestManager*> manager = new EarnedTestManager();
	manager->setInitialTrainingCosts();
	retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	auto trainer = makeAssignedTrainer(manager.get(), player, 0x930001);
	ASSERT_TRUE(ensureMigrated(player));
	ASSERT_EQ(4, ghost->getJediState());
	ASSERT_EQ(String("VillageJediManager"),
			JediManager::instance()->getJediManagerName());
	ASSERT_TRUE(diagnoseLoadedForceSkill(player, "force_rank_light_novice"));
	ASSERT_TRUE(SkillManager::instance()->awardSkill(
			"force_rank_light_novice", player, false, true, true));
	ASSERT_TRUE(player->hasSkill("force_rank_light_novice"));
	ASSERT_FALSE(ghost->hasAbility("force_warrior_light"));
	manager->adjustFrsExperience(player, 15000, false);

	TrainingQuote quote = prepareTraining(manager, player, trainer);
	ASSERT_EQ(TrainingCode::READY, quote.code);
	TrainingResult result = commitTraining(manager, player, trainer, quote.nonce);
	ASSERT_EQ(TrainingCode::COMPLETE, result.code);
	EXPECT_EQ(5000, result.experience);
	EXPECT_EQ(5000, authoritativeExperience(player));
	EXPECT_TRUE(player->hasSkill("force_rank_light_rank_01"));
	EXPECT_EQ(8, player->getSkillMod("force_power_light"));
	EXPECT_EQ(8, player->getSkillMod("force_manipulation_light"));
	EXPECT_EQ(12, player->getSkillMod("force_control_light"));
	EXPECT_EQ(50, player->getSkillMod("jedi_force_power_max"));
	EXPECT_EQ(1, player->getSkillMod("jedi_force_power_regen"));
	EXPECT_EQ(4, player->getSkillMod("force_healing_light"));
	EXPECT_EQ(4, player->getSkillMod("force_enhancement_light"));
	EXPECT_EQ(TrainingCode::COMPLETE,
			commitTraining(manager, player, nullptr, quote.nonce).code);
	EXPECT_EQ(5000, authoritativeExperience(player));

	// Legacy post-9 and discipline trees remain present in the baseline client
	// data for compatibility, but neither ordinary nor forced awards may restore
	// them once this player is latched to earned progression.
	EXPECT_FALSE(SkillManager::instance()->awardSkill(
			"frs_post9_light_powers_01", player, false, true, true, true));
	EXPECT_FALSE(SkillManager::instance()->awardSkill(
			"force_discipline_powers_novice", player, false, true, true, true));
	EXPECT_FALSE(player->hasSkill("frs_post9_light_powers_01"));
	EXPECT_FALSE(player->hasSkill("force_discipline_powers_novice"));
}

TEST(EarnedFrsStateTest, LoadedCompletedKnightTitleRepairUsesCurrentRankWithoutFreshRobe) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(false, 611);
	auto manager = makeLoadedFrsManager();
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	makeAssignedTrainer(manager.get(), player, 0x930011);
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;C;0;-1;0;T;1;0;0;E;0;0");
	ghost->setScreenPlayData(dataNamespace(), customTransitionKey(), "1;611;612;1");
	ghost->setScreenPlayData(dataNamespace(), customTransitionDoneKey(), "1;611;612;1");
	ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(),
			"1;1;0,E,611,613,1,object/tangible/wearables/robe/robe_jedi_light_s01.iff,0,0");
	const String originalRobes = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	ghost->setJediState(4, false);
	ASSERT_TRUE(diagnoseLoadedForceSkill(player, "force_rank_light_novice"));
	ASSERT_TRUE(SkillManager::instance()->awardSkill(
			"force_rank_light_novice", player, false, true, true));
	static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(
			SkillManager::instance()->getSkill("force_title_jedi_rank_02"));
	EXPECT_FALSE(diagnoseLoadedForceSkill(player, "force_title_jedi_rank_03"));

	ASSERT_TRUE(ensureMigrated(player, false));
	ASSERT_TRUE(hasExactSkill(player, "force_title_jedi_rank_03"));
	player->removeSkill(SkillManager::instance()->getSkill(
				"force_title_jedi_rank_03"), false);
	ASSERT_FALSE(hasExactSkill(player, "force_title_jedi_rank_03"));
	ASSERT_TRUE(SkillManager::instance()->awardSkill(
			"force_rank_light_rank_01", player, false, true, true));
	ghost->getFrsData()->setRank(1);
	ghost->addExperience("force_rank_xp", 4321, false);
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "2;C;0;-1;0;T;1;1;4321;E;0;0");

	ASSERT_TRUE(ensureMigrated(player, false));
	EXPECT_TRUE(hasExactSkill(player, "force_title_jedi_rank_03"));
	EXPECT_EQ(1, authoritativeRank(player));
	EXPECT_EQ(4321, authoritativeExperience(player));
	EXPECT_EQ(originalRobes, ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()));
}

TEST(EarnedFrsStateTest, LoadedSkillManagerProjectsBothCouncilsThroughRankEleven) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	const int costs[] = {0, 10000, 20000, 30000, 40000, 60000,
			80000, 100000, 150000, 200000, 300000, 500000};
	const int directForce[] = {0, 50, 100, 150, 225, 300,
			375, 450, 550, 650, 750, 950};
	const int directRegen[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12};
	const int support[] = {0, 4, 8, 12, 16, 20, 24, 28, 32, 36, 40, 40};
	const int lightPower[] = {4, 8, 12, 16, 22, 28, 34, 42, 50, 60, 70, 80};
	const int lightManipulation[] = {4, 8, 12, 16, 22, 28, 35, 43, 53, 63, 75, 90};
	const int lightControl[] = {6, 12, 18, 24, 31, 38, 46, 56, 66, 78, 90, 100};
	const int darkPower[] = {6, 12, 18, 24, 31, 38, 46, 56, 66, 78, 90, 100};
	const int darkManipulation[] = {4, 8, 12, 16, 22, 28, 35, 43, 53, 63, 75, 90};
	const int darkControl[] = {4, 8, 12, 16, 22, 28, 34, 42, 50, 60, 70, 80};

	for (int council = 1; council <= 2; ++council) {
		const String side = council == 1 ? "light" : "dark";
		auto player = makePlayer(true, 640 + council);
		PlayerObject* ghost = player->getPlayerObject();
		ghost->getFrsData()->setCouncilType(council);
		ghost->getFrsData()->setRank(0);
		Reference<EarnedTestManager*> manager = new EarnedTestManager();
		manager->setInitialTrainingCosts();
		retainedManagers().push_back(static_cast<FrsManager*>(manager.get()));
		auto trainer = makeAssignedTrainer(manager.get(), player, 0x940000 + council,
				"universal_frs_trainer", council);
		ASSERT_EQ(0, ghost->getJediState());
		ASSERT_TRUE(ensureMigrated(player));
		ASSERT_EQ(council == 1 ? 4 : 8, ghost->getJediState());
		ASSERT_TRUE(diagnoseLoadedForceSkill(player,
				"force_rank_" + side + "_novice"));
		ASSERT_TRUE(SkillManager::instance()->awardSkill(
				"force_rank_" + side + "_novice", player, false, true, true));
		ASSERT_TRUE(ghost->hasAbility("force_warrior_" + side));

		manager->adjustFrsExperience(player, 2000000, false);

		for (int rank = 0; rank <= 11; ++rank) {
			if (rank > 0) {
				const int before = authoritativeExperience(player);
				TrainingQuote quote = prepareTraining(manager, player, trainer);
				ASSERT_EQ(TrainingCode::READY, quote.code);
				ASSERT_EQ(rank, quote.nextRank);
				ASSERT_EQ(costs[rank], quote.cost);
				TrainingResult result = commitTraining(manager, player, trainer, quote.nonce);
				ASSERT_EQ(TrainingCode::COMPLETE, result.code);
				EXPECT_EQ(before - costs[rank], authoritativeExperience(player));
				EXPECT_EQ(TrainingCode::COMPLETE,
						commitTraining(manager, player, nullptr, quote.nonce).code);
				EXPECT_EQ(before - costs[rank], authoritativeExperience(player));
			}

			String suffix;
			if (rank == 0)
				suffix = "novice";
			else if (rank == 11)
				suffix = "master";
			else
				suffix = rank < 10 ? "rank_0" + String::valueOf(rank) :
						"rank_" + String::valueOf(rank);
			const String rankSkillName = "force_rank_" + side + "_" + suffix;
			Skill* rankSkill = SkillManager::instance()->getSkill(rankSkillName);
			ASSERT_NE(nullptr, rankSkill);
			EXPECT_TRUE(player->hasSkill(rankSkillName));
			EXPECT_EQ(directForce[rank], player->getSkillMod("jedi_force_power_max"));
			EXPECT_EQ(directRegen[rank], player->getSkillMod("jedi_force_power_regen"));
			EXPECT_EQ(support[rank], player->getSkillMod("force_healing_" + side));
			EXPECT_EQ(support[rank], player->getSkillMod("force_enhancement_" + side));
			EXPECT_EQ(council == 1 ? lightPower[rank] : darkPower[rank],
					player->getSkillMod("force_power_" + side));
			EXPECT_EQ(council == 1 ? lightManipulation[rank] : darkManipulation[rank],
					player->getSkillMod("force_manipulation_" + side));
			EXPECT_EQ(council == 1 ? lightControl[rank] : darkControl[rank],
					player->getSkillMod("force_control_" + side));

			if (rank >= 4) {
				EXPECT_TRUE(ghost->hasAbility("forceFeedback1"));
			}
			if (rank >= 8) {
				EXPECT_TRUE(ghost->hasAbility("forceFeedback2"));
			}
			if (rank >= 10) {
				EXPECT_TRUE(ghost->hasAbility("inherent_focus"));
			}
			if (rank == 11) {
				EXPECT_TRUE(ghost->hasAbility("cert_onehandlightsaber_gen5"));
				EXPECT_TRUE(ghost->hasAbility("cert_twohandlightsaber_gen5"));
				EXPECT_TRUE(ghost->hasAbility("cert_polearmlightsaber_gen5"));
				const Vector<String>* groups = rankSkill->getSchematicsGranted();
				ASSERT_NE(nullptr, groups);
				EXPECT_TRUE(groups->contains("craftSaberOneHand5"));
				EXPECT_TRUE(groups->contains("craftSaberTwoHand5"));
				EXPECT_TRUE(groups->contains("craftSaberPoleArm5"));
			}
		}
		EXPECT_EQ(510000, authoritativeExperience(player));
	}
}

TEST(EarnedFrsStateTest, ProductionInherentFocusUsesEarnedRankAndPreservesPhysicalPenalty) {
	ScopedEarnedMode mode("EARNED_RANKS");
	EarnedCombatCommand forceCommand("earned_force_test", true);
	EarnedCombatCommand physicalCommand("earned_saber_test", false);
	CreatureAttackData forceData("", &forceCommand, 0);
	CreatureAttackData physicalData("", &physicalCommand, 0);
	EarnedCombatManager combatManager;
	Reference<WeaponObject*> weapon = new EarnedWeapon();
	weapon->initializeContainerObjectsMap();

	for (int council = 1; council <= 2; ++council) {
		auto player = makePlayer(true, 620 + council);
		PlayerObject* ghost = player->getPlayerObject();
		player->addSkillMod(SkillModManager::SKILLBOX,
				"private_damage_divisor", 2, false);

		StringBuffer rankNine;
		rankNine << "2;C;" << council << ";0;0;L;" << council
				<< ";9;0;E;0;0";
		ghost->setScreenPlayData(dataNamespace(), "snapshot", rankNine.toString());
		EXPECT_FLOAT_EQ(50.f, combatManager.applyDamageModifiers(
				player, nullptr, 100.f, forceData));
		EXPECT_FLOAT_EQ(50.f, combatManager.applyDamageModifiers(
				player, weapon, 100.f, physicalData));

		StringBuffer rankTen;
		rankTen << "2;C;" << council << ";0;0;L;" << council
				<< ";10;0;E;0;0";
		ghost->setScreenPlayData(dataNamespace(), "snapshot", rankTen.toString());
		EXPECT_FLOAT_EQ(100.f, combatManager.applyDamageModifiers(
				player, nullptr, 100.f, forceData));
		EXPECT_FLOAT_EQ(50.f, combatManager.applyDamageModifiers(
				player, weapon, 100.f, physicalData));
	}
}

TEST(EarnedFrsStateTest, ValidateRepairsMissingRankZeroSkillBoxModsOnly) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 680);
	Reference<FrsManager*> manager = makeLoadedFrsManager();
	makeAssignedTrainer(manager.get(), player, 0x950001);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(
			SkillManager::instance()->getSkill("force_rank_light_novice"));
	player->addSkillMod(SkillModManager::BUFF, "earned_preserve_buff", 17, false);
	player->addSkillMod(SkillModManager::TEMPLATE, "earned_preserve_template", 19, false);
	player->addSkillMod(SkillModManager::WEARABLE, "earned_preserve_wearable", 23, false);

	ASSERT_EQ(0, player->getSkillMod("force_power_light"));
	SkillModManager::instance()->verifySkillBoxSkillMods(player);
	ASSERT_EQ(0, player->getSkillMod("force_power_light"));
	ASSERT_TRUE(ensureMigrated(player));
	manager->updatePlayerSkills(player);

	EXPECT_EQ(4, player->getSkillMod("force_power_light"));
	EXPECT_EQ(4, player->getSkillMod("force_manipulation_light"));
	EXPECT_EQ(6, player->getSkillMod("force_control_light"));
	EXPECT_EQ(17, player->getSkillMod("earned_preserve_buff"));
	EXPECT_EQ(19, player->getSkillMod("earned_preserve_template"));
	EXPECT_EQ(23, player->getSkillMod("earned_preserve_wearable"));
}

TEST(EarnedFrsStateTest, LegacyRankProjectionDoesNotRestoreMissingSkillBoxMods) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("LEGACY_COMPETITIVE");
	auto player = makePlayer(true, 682);
	Reference<FrsManager*> manager = makeLoadedFrsManager();
	makeAssignedTrainer(manager.get(), player, 0x950003);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(
			SkillManager::instance()->getSkill("force_rank_light_novice"));

	manager->updatePlayerSkills(player);

	EXPECT_EQ(0, player->getSkillMod("force_power_light"));
	EXPECT_EQ(0, player->getSkillMod("force_manipulation_light"));
	EXPECT_EQ(0, player->getSkillMod("force_control_light"));
}

TEST(EarnedFrsStateTest, ValidateRepairsStaleCommittedRankModsWithoutOtherProviders) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 681);
	Reference<FrsManager*> manager = makeLoadedFrsManager();
	makeAssignedTrainer(manager.get(), player, 0x950002);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(5);
	ghost->setScreenPlayData(dataNamespace(), "snapshot",
			"2;C;1;5;0;L;1;5;0;E;0;0");

	const char* skills[] = {"force_rank_light_novice", "force_rank_light_rank_01",
			"force_rank_light_rank_02", "force_rank_light_rank_03",
			"force_rank_light_rank_04", "force_rank_light_rank_05"};
	for (const char* name : skills)
		static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(
				SkillManager::instance()->getSkill(name));
	player->addSkillMod(SkillModManager::SKILLBOX, "force_power_light", 999, false);
	player->addSkillMod(SkillModManager::BUFF, "earned_preserve_buff", 29, false);
	player->addSkillMod(SkillModManager::TEMPLATE, "earned_preserve_template", 31, false);
	player->addSkillMod(SkillModManager::WEARABLE, "earned_preserve_wearable", 37, false);

	ASSERT_TRUE(ensureMigrated(player));
	manager->updatePlayerSkills(player);

	EXPECT_EQ(28, player->getSkillMod("force_power_light"));
	EXPECT_EQ(28, player->getSkillMod("force_manipulation_light"));
	EXPECT_EQ(38, player->getSkillMod("force_control_light"));
	EXPECT_EQ(300, player->getSkillMod("jedi_force_power_max"));
	EXPECT_EQ(5, player->getSkillMod("jedi_force_power_regen"));
	EXPECT_EQ(20, player->getSkillMod("force_healing_light"));
	EXPECT_EQ(20, player->getSkillMod("force_enhancement_light"));
	EXPECT_EQ(29, player->getSkillMod("earned_preserve_buff"));
	EXPECT_EQ(31, player->getSkillMod("earned_preserve_template"));
	EXPECT_EQ(37, player->getSkillMod("earned_preserve_wearable"));
}

TEST(EarnedFrsStateTest, ProductionFeedbackCommandsReplaceOneWithTwoAndUseFeedbackEvent) {
	InspectedForceFeedback1Command feedbackOne;
	InspectedForceFeedback2Command feedbackTwo;

	EXPECT_TRUE(feedbackOne.blocks(BuffCRC::JEDI_FORCE_FEEDBACK_2));
	EXPECT_TRUE(feedbackTwo.overrides(BuffCRC::JEDI_FORCE_FEEDBACK_1));
	EXPECT_TRUE(feedbackOne.observes(ObserverEventType::FORCEFEEDBACK));
	EXPECT_TRUE(feedbackTwo.observes(ObserverEventType::FORCEFEEDBACK));
}

TEST(EarnedFrsStateTest, EarnedPost9LightRetirementIsInactiveModeNoOp) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("LEGACY_COMPETITIVE");
	auto player = makePlayer(true, 669);
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"frs_post9_light_lightsaber_04");

	EXPECT_TRUE(SkillManager::instance()->reconcileEarnedPost9LightAndGen5(
			player, false));
	EXPECT_TRUE(player->hasSkill("frs_post9_light_lightsaber_04"));
	EXPECT_TRUE(player->getPlayerObject()->getScreenPlayData(
			"ForceAscendantSkillRetirement", "post9LightVersion").isEmpty());
}

TEST(EarnedFrsStateTest, RetiredTeachingMarkersPreserveRankXpAndRealPowers) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	SkillManager* skills = SkillManager::instance();
	ASSERT_NE(nullptr, skills->getAbility("force_warrior_light"));
	ASSERT_NE(nullptr, skills->getAbility("force_warrior_dark"));
	for (int council = 1; council <= 2; ++council) {
		auto player = makePlayer(true, 680 + council);
		PlayerObject* ghost = player->getPlayerObject();
		ghost->getFrsData()->setCouncilType(council);
		ghost->getFrsData()->setRank(6);
		ghost->addExperience("force_rank_xp", 12345, false);
		ghost->addExperience("gcw_currency_rebel", 567, false);
		ghost->setScreenPlayData(dataNamespace(), "legacyGen5Entitlement", "future");
		ghost->setScreenPlayData(dataNamespace(), "snapshot", "preserve;opaque;evidence");
		const String rank = council == 1 ? "force_rank_light_rank_06" : "force_rank_dark_rank_06";
		static_cast<EarnedPlayer*>(player.get())->addExactSkill(rank);
		static_cast<EarnedGhost*>(ghost)->setRawTitle(rank);
		for (const char* name : {"force_warrior_light", "force_warrior_dark",
				"forceRun3", "totalHealSelf", "cert_onehandlightsaber_gen5"}) {
			skills->addAbility(ghost, name, false);
			ASSERT_TRUE(ghost->hasAbility(name)) << name;
		}
		const int skillCount = player->getSkillList()->size();
		for (int attempt = 0; attempt < 2; ++attempt) {
			EXPECT_FALSE(skills->reconcileEarnedPost9LightAndGen5(player, false));
			EXPECT_FALSE(ghost->hasAbility("force_warrior_light"));
			EXPECT_FALSE(ghost->hasAbility("force_warrior_dark"));
			EXPECT_TRUE(ghost->hasAbility("forceRun3"));
			EXPECT_TRUE(ghost->hasAbility("totalHealSelf"));
			EXPECT_TRUE(ghost->hasAbility("cert_onehandlightsaber_gen5"));
			EXPECT_EQ(6, ghost->getFrsData()->getRank());
			EXPECT_EQ(council, ghost->getFrsData()->getCouncilType());
			EXPECT_EQ(12345, ghost->getExperience("force_rank_xp"));
			EXPECT_EQ(567, ghost->getExperience("gcw_currency_rebel"));
			EXPECT_EQ(rank, ghost->getTitle());
			EXPECT_EQ(skillCount, player->getSkillList()->size());
			EXPECT_TRUE(player->hasSkill(rank));
			EXPECT_EQ("future", ghost->getScreenPlayData(dataNamespace(), "legacyGen5Entitlement"));
			EXPECT_EQ("preserve;opaque;evidence", ghost->getScreenPlayData(dataNamespace(), "snapshot"));
		}
	}
}

TEST(EarnedFrsStateTest, EarnedPost9LightRetirementRemovesTreeButPreservesMasterCommands) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 675);
	auto manager = makeLoadedFrsManager();
	makeAssignedTrainer(manager.get(), player, 0x950010);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(0);
	ghost->setScreenPlayData(dataNamespace(), "legacyGen5Entitlement", "0");
	const char* legitimateMasterProviders[] = {"jedi_light_side_master_novice",
			"jedi_light_side_master_force_power_02"};
	for (const char* name : legitimateMasterProviders) {
		Skill* skill = SkillManager::instance()->getSkill(name);
		ASSERT_NE(nullptr, skill) << name;
		static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(skill);
	}
	ASSERT_TRUE(SkillManager::instance()->getSkill(
			"jedi_light_side_master_novice")->getAbilities()->contains("forceRun2"));
	ASSERT_TRUE(SkillManager::instance()->getSkill(
			"jedi_light_side_master_novice")->getAbilities()->contains("forceResistStates"));
	ASSERT_TRUE(SkillManager::instance()->getSkill(
			"jedi_light_side_master_force_power_02")->getAbilities()->contains("forceIntimidate2"));

	const char* branches[] = {"lightsaber", "healing", "enhancer", "powers"};
	const char* edgeSkills[] = {"frs_post9_light", "frs_post9_light_novice",
			"frs_post9_light_master"};
	for (const char* name : edgeSkills) {
		Skill* skill = SkillManager::instance()->getSkill(name);
		ASSERT_NE(nullptr, skill) << name;
		static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(skill);
	}
	for (const char* branch : branches) {
		for (int rank = 1; rank <= 4; ++rank) {
			String name = "frs_post9_light_";
			name += branch;
			name += rank < 10 ? "_0" : "_";
			name += String::valueOf(rank);
			Skill* skill = SkillManager::instance()->getSkill(name);
			ASSERT_NE(nullptr, skill) << name.toCharArray();
			static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(skill);
		}
	}

	const char* preserved[] = {"forceRun2", "forceResistStates", "forceIntimidate2"};
	for (const char* ability : preserved)
		SkillManager::instance()->addAbility(ghost, ability, false);
	const char* gen5[] = {"cert_onehandlightsaber_gen5",
			"cert_twohandlightsaber_gen5", "cert_polearmlightsaber_gen5"};
	for (const char* ability : gen5)
		SkillManager::instance()->addAbility(ghost, ability, false);
	for (const char* ability : preserved)
		ASSERT_TRUE(ghost->hasAbility(ability)) << ability;
	for (const char* ability : gen5)
		ASSERT_TRUE(ghost->hasAbility(ability)) << ability;

	ASSERT_TRUE(SkillManager::instance()->reconcileEarnedPost9LightAndGen5(
			player, false));
	EXPECT_EQ(0, ghost->getFrsData()->getRank());
	for (const char* name : edgeSkills)
		EXPECT_FALSE(player->hasSkill(name));
	for (const char* branch : branches) {
		for (int rank = 1; rank <= 4; ++rank) {
			String name = "frs_post9_light_";
			name += branch;
			name += rank < 10 ? "_0" : "_";
			name += String::valueOf(rank);
			EXPECT_FALSE(player->hasSkill(name));
		}
	}
	for (const char* ability : preserved)
		EXPECT_TRUE(ghost->hasAbility(ability));
	for (const char* ability : gen5)
		EXPECT_FALSE(ghost->hasAbility(ability));
	EXPECT_EQ("1", ghost->getScreenPlayData(
			"ForceAscendantSkillRetirement", "post9LightVersion"));
}

TEST(EarnedFrsStateTest, ProvenLegacyGenFiveSurvivesLightTreeRetirement) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 676);
	auto manager = makeLoadedFrsManager();
	makeAssignedTrainer(manager.get(), player, 0x950011);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(11);
	Skill* legacyEvidence = SkillManager::instance()->getSkill(
			"frs_post9_light_lightsaber_04");
	ASSERT_NE(nullptr, legacyEvidence);
	static_cast<EarnedPlayer*>(player.get())->addLoadedSkillWithoutMods(
			legacyEvidence);
	ASSERT_TRUE(captureLegacyGen5Entitlement(player));

	ASSERT_TRUE(SkillManager::instance()->reconcileEarnedPost9LightAndGen5(
			player, false));
	EXPECT_FALSE(player->hasSkill("frs_post9_light_lightsaber_04"));
	EXPECT_TRUE(hasLegacyGen5Entitlement(player));
	EXPECT_TRUE(ghost->hasAbility("cert_onehandlightsaber_gen5"));
	EXPECT_TRUE(ghost->hasAbility("cert_twohandlightsaber_gen5"));
	EXPECT_TRUE(ghost->hasAbility("cert_polearmlightsaber_gen5"));
}

TEST(EarnedFrsStateTest, LegacyGenFiveEvidenceIsCapturedBeforeRankRewardProjection) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto plainRankEleven = makePlayer(true, 670);
	plainRankEleven->getPlayerObject()->getFrsData()->setCouncilType(1);
	plainRankEleven->getPlayerObject()->getFrsData()->setRank(11);
	static_cast<EarnedPlayer*>(plainRankEleven.get())->addExactSkill(
			"force_rank_light_master");
	EXPECT_FALSE(captureLegacyGen5Entitlement(plainRankEleven));
	EXPECT_FALSE(hasLegacyGen5Entitlement(plainRankEleven));

	auto actualLegacyOwner = makePlayer(true, 671);
	actualLegacyOwner->getPlayerObject()->getFrsData()->setCouncilType(1);
	actualLegacyOwner->getPlayerObject()->getFrsData()->setRank(11);
	static_cast<EarnedPlayer*>(actualLegacyOwner.get())->addExactSkill(
			"force_rank_light_master");
	static_cast<EarnedPlayer*>(actualLegacyOwner.get())->addExactSkill(
			"frs_post9_light_lightsaber_04");
	EXPECT_TRUE(captureLegacyGen5Entitlement(actualLegacyOwner));
	EXPECT_TRUE(captureLegacyGen5Entitlement(actualLegacyOwner));
	EXPECT_TRUE(hasLegacyGen5Entitlement(actualLegacyOwner));
}

TEST(EarnedFrsStateTest, LegacyGenFiveCaptureRejectsAdminAndLateInjectedSkills) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto adminShaped = makePlayer(true, 672);
	static_cast<EarnedPlayer*>(adminShaped.get())->addExactSkill(
			"frs_post9_light_lightsaber_04");
	EXPECT_FALSE(captureLegacyGen5Entitlement(adminShaped));
	EXPECT_EQ("0", adminShaped->getPlayerObject()->getScreenPlayData(
			dataNamespace(), "legacyGen5Entitlement"));

	auto lateInjection = makePlayer(true, 673);
	lateInjection->getPlayerObject()->getFrsData()->setCouncilType(1);
	lateInjection->getPlayerObject()->getFrsData()->setRank(11);
	EXPECT_FALSE(captureLegacyGen5Entitlement(lateInjection));
	static_cast<EarnedPlayer*>(lateInjection.get())->addExactSkill(
			"frs_post9_light_lightsaber_04");
	EXPECT_FALSE(captureLegacyGen5Entitlement(lateInjection));
	EXPECT_EQ("0", lateInjection->getPlayerObject()->getScreenPlayData(
			dataNamespace(), "legacyGen5Entitlement"));
}

TEST(EarnedFrsStateTest, LegacyGenFiveCaptureFailsClosedWithoutOverwritingCorruptEvidence) {
	ScopedEarnedMode mode("EARNED_RANKS");
	auto player = makePlayer(true, 674);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(1);
	ghost->getFrsData()->setRank(11);
	static_cast<EarnedPlayer*>(player.get())->addExactSkill(
			"frs_post9_light_lightsaber_04");
	ghost->setScreenPlayData(dataNamespace(), "snapshot", "future;opaque;evidence");
	EXPECT_FALSE(captureLegacyGen5Entitlement(player));
	EXPECT_TRUE(ghost->getScreenPlayData(
			dataNamespace(), "legacyGen5Entitlement").isEmpty());

	ghost->setScreenPlayData(dataNamespace(), "legacyGen5Entitlement", "future");
	EXPECT_FALSE(captureLegacyGen5Entitlement(player));
	EXPECT_EQ("future", ghost->getScreenPlayData(
			dataNamespace(), "legacyGen5Entitlement"));
}

TEST(EarnedFrsStateTest, UncertainLegacyGenFiveEvidenceDefersBothPost9Retirements) {
	if (std::getenv("BOSSMAN_EARNED_FRS_LOADED_SKILL_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated candidate TRE/content fixture";

	loadCandidateSkillDataOnce();
	ScopedEarnedMode mode("EARNED_RANKS");
	auto unresolved = makePlayer(true, 677);
	PlayerObject* unresolvedGhost = unresolved->getPlayerObject();
	Skill* legacyLight = SkillManager::instance()->getSkill(
			"frs_post9_light_lightsaber_04");
	Skill* legacyDark = SkillManager::instance()->getSkill(
			"frs_post9_dark_lightsaber_04");
	ASSERT_NE(nullptr, legacyLight);
	ASSERT_NE(nullptr, legacyDark);
	static_cast<EarnedPlayer*>(unresolved.get())->addLoadedSkillWithoutMods(legacyLight);
	static_cast<EarnedPlayer*>(unresolved.get())->addLoadedSkillWithoutMods(legacyDark);
	SkillManager::instance()->addAbility(
			unresolvedGhost, "cert_onehandlightsaber_gen5", false);
	unresolvedGhost->setScreenPlayData(dataNamespace(), "snapshot", "future;opaque;evidence");
	EXPECT_FALSE(captureLegacyGen5Entitlement(unresolved));
	EXPECT_FALSE(SkillManager::instance()->reconcileEarnedPost9LightAndGen5(
			unresolved, false));
	EXPECT_TRUE(unresolved->hasSkill("frs_post9_light_lightsaber_04"));
	EXPECT_TRUE(unresolved->hasSkill("frs_post9_dark_lightsaber_04"));
	EXPECT_TRUE(unresolvedGhost->hasAbility("cert_onehandlightsaber_gen5"));
	EXPECT_TRUE(unresolvedGhost->getScreenPlayData(
			dataNamespace(), "legacyGen5Entitlement").isEmpty());

	auto contradicted = makePlayer(true, 678);
	PlayerObject* contradictedGhost = contradicted->getPlayerObject();
	contradictedGhost->getFrsData()->setCouncilType(1);
	contradictedGhost->getFrsData()->setRank(11);
	static_cast<EarnedPlayer*>(contradicted.get())->addLoadedSkillWithoutMods(legacyLight);
	ASSERT_TRUE(captureLegacyGen5Entitlement(contradicted));
	SkillManager::instance()->addAbility(
			contradictedGhost, "cert_onehandlightsaber_gen5", false);
	contradictedGhost->setScreenPlayData(dataNamespace(), "snapshot", "future;opaque;evidence");
	EXPECT_FALSE(SkillManager::instance()->reconcileEarnedPost9LightAndGen5(
			contradicted, false));
	EXPECT_TRUE(contradicted->hasSkill("frs_post9_light_lightsaber_04"));
	EXPECT_TRUE(contradictedGhost->hasAbility("cert_onehandlightsaber_gen5"));
	EXPECT_EQ("1", contradictedGhost->getScreenPlayData(
			dataNamespace(), "legacyGen5Entitlement"));
}

TEST(VluGcwPurchasePersistence, AtomicBalanceLedgerRollbackAndReadback) {
	if (std::getenv("VLU_GCW_PURCHASE_SCRATCH") == nullptr)
		GTEST_SKIP() << "requires disposable isolated database runner";
	Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
	engine::db::DatabaseManager::CONVERT_DATABASES = false;
	auto manager = new ObjectManager(false);
	ObjectManager::setSingletonInstance(manager);
	auto databases = engine::db::ObjectDatabaseManager::instance();
	const uint16 tableID = databases->getDatabaseID("sceneobjects");
	auto table = dynamic_cast<engine::db::ObjectDatabase*>(databases->getDatabase(tableID));
	ASSERT_NE(nullptr, table);
	const char* phase = std::getenv("VLU_GCW_PURCHASE_PHASE");
	if (phase != nullptr && std::string(phase) == "read") {
		ObjectInputStream persisted;
		ASSERT_EQ(0, table->getData((uint64(tableID) << 48) | 0x9C0010, &persisted));
		Reference<EarnedGhost*> decoded = new EarnedGhost();
		retainedGhosts().push_back(Reference<PlayerObject*>(decoded.get()));
		decoded->readIsolatedRecord(&persisted);
		EXPECT_EQ(0, decoded->getExperience("gcw_currency_imperial"));
		EXPECT_EQ(String("zero-balance"), decoded->getScreenPlayData("VluGcwPurchase", "ledger"));
		EXPECT_EQ(String("adventure-complete"), decoded->getScreenPlayData("VluAdventure", "ledger"));
		EXPECT_EQ(String("preserved"), decoded->getScreenPlayData("UnrelatedQuest", "progress"));
		return;
	}
	auto player = makePlayer(false, (uint64(tableID) << 48) | 0x7C0010);
	auto ghost = player->getPlayerObject();
	player->setPersistent(1); ghost->setPersistent(1);
	ghost->setParent(player, false);
	static_cast<EarnedGhost*>(ghost.get())->setPurchaseTestOnline();
	player->setFaction(String("imperial").hashCode());
	ASSERT_TRUE(ghost->setVluGcwPurchaseBalance("gcw_currency_imperial", 100000));
	ASSERT_FALSE(ghost->setVluGcwPurchaseBalance("combat_general", 100000));
	ghost->setScreenPlayData("UnrelatedQuest", "progress", "preserved");
	ASSERT_TRUE(manager->commitVluGcwPurchaseState(player, "gcw_currency_imperial",
			100000, 100000, "", "quote:1"));
	EXPECT_FALSE(manager->commitVluGcwPurchaseState(player, "gcw_currency_rebel",
			100000, 84000, "quote:1", "wrong-side"));
	EXPECT_FALSE(manager->commitVluGcwPurchaseState(player, "gcw_currency_imperial",
			99999, 84000, "quote:1", "stale-balance"));
	EXPECT_FALSE(manager->commitVluGcwPurchaseState(player, "gcw_currency_imperial",
			100000, 100001, "quote:1", "currency-mint"));
	ObjectInputStream before;
	ASSERT_EQ(0, table->getData(ghost->getObjectID(), &before));
	static_cast<EarnedGhost*>(ghost.get())->failSerializationOnCall(1);
	EXPECT_FALSE(manager->commitVluGcwPurchaseState(player, "gcw_currency_imperial",
			100000, 84000, "quote:1", "pending:1"));
	EXPECT_EQ(100000, ghost->getExperience("gcw_currency_imperial"));
	EXPECT_EQ(String("quote:1"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
	ObjectInputStream afterFailure;
	ASSERT_EQ(0, table->getData(ghost->getObjectID(), &afterFailure));
	ASSERT_EQ(before.size(), afterFailure.size());
	EXPECT_EQ(0, std::memcmp(before.getBuffer(), afterFailure.getBuffer(), before.size()));
	ASSERT_TRUE(manager->commitVluGcwPurchaseState(player, "gcw_currency_imperial",
			100000, 84000, "quote:1", "pending:1"));
	EXPECT_FALSE(manager->commitVluGcwPurchaseState(player, "gcw_currency_imperial",
			100000, 84000, "quote:1", "pending:1"));
	ObjectInputStream persisted;
	ASSERT_EQ(0, table->getData(ghost->getObjectID(), &persisted));
	Reference<EarnedGhost*> decoded = new EarnedGhost();
	retainedGhosts().push_back(Reference<PlayerObject*>(decoded.get()));
	decoded->readIsolatedRecord(&persisted);
	EXPECT_EQ(84000, decoded->getExperience("gcw_currency_imperial"));
	EXPECT_EQ(String("pending:1"), decoded->getScreenPlayData("VluGcwPurchase", "ledger"));
	EXPECT_EQ(String("preserved"), decoded->getScreenPlayData("UnrelatedQuest", "progress"));
	ASSERT_TRUE(manager->commitVluGcwPurchaseState(player, "gcw_currency_imperial",
			84000, 0, "pending:1", "zero-balance"));
	EXPECT_EQ(0, ghost->getExperience("gcw_currency_imperial"));
	ASSERT_TRUE(manager->commitVluAdventureState(player, "", "adventure-start"));
	EXPECT_FALSE(manager->commitVluAdventureState(player, "", "replay"));
	ObjectInputStream adventureBefore;
	ASSERT_EQ(0, table->getData(ghost->getObjectID(), &adventureBefore));
	static_cast<EarnedGhost*>(ghost.get())->failSerializationOnCall(1);
	EXPECT_FALSE(manager->commitVluAdventureState(player, "adventure-start", "failed"));
	EXPECT_EQ(String("adventure-start"), ghost->getScreenPlayData("VluAdventure", "ledger"));
	ObjectInputStream adventureAfter;
	ASSERT_EQ(0, table->getData(ghost->getObjectID(), &adventureAfter));
	ASSERT_EQ(adventureBefore.size(), adventureAfter.size());
	EXPECT_EQ(0, std::memcmp(adventureBefore.getBuffer(), adventureAfter.getBuffer(), adventureBefore.size()));
	ASSERT_TRUE(manager->commitVluAdventureState(player, "adventure-start", "adventure-complete"));
	EXPECT_FALSE(manager->commitVluAdventureState(player, "adventure-complete", "adventure-complete"));
	EXPECT_FALSE(manager->commitVluAdventureState(player, "adventure-complete", ""));
	EXPECT_EQ(String("zero-balance"), ghost->getScreenPlayData("VluGcwPurchase", "ledger"));
	EXPECT_EQ(String("preserved"), ghost->getScreenPlayData("UnrelatedQuest", "progress"));
	EXPECT_EQ(0, ghost->getExperience("gcw_currency_imperial"));
}
