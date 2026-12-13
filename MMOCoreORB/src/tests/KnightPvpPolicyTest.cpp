#include "gtest/gtest.h"
#include <atomic>
#include <cstdlib>
#include <vector>
#include "conf/ConfigManager.h"
#include "engine/core/Core.h"
#include "engine/orb/DistributedObjectBroker.h"
#include "engine/orb/db/DOBObjectManager.h"
#include "engine/orb/db/CommitMasterTransactionThread.h"
#include "server/zone/managers/frs/KnightPvpPolicy.h"
#include "server/zone/managers/faction/VluStronghold.h"
#include "server/zone/managers/faction/ClassicFactionPvp.h"
#include "engine/lua/Lua.h"
#include "server/zone/objects/creature/credits/CreditObject.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/managers/player/BadgeList.h"
#include "server/zone/managers/skill/Performance.h"
#include "server/zone/objects/player/sessions/EntertainingSession.h"
#include "server/zone/objects/creature/commands/JediQueueCommand.h"
#include "server/zone/objects/creature/commands/ForcePowersQueueCommand.h"
#include "server/zone/objects/creature/commands/VluWalkerCannonCommand.h"
#include "server/zone/managers/combat/PvpDamagePolicy.h"
#include "server/zone/managers/combat/PetDamagePolicy.h"
#include "server/zone/managers/combat/PvpShotEffectPolicy.h"
#include "server/zone/managers/combat/MastersFocusPolicy.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneProcessServer.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/intangible/PetControlDevice.h"
#include "server/zone/managers/creature/PetManager.h"
#include "server/zone/objects/creature/VehicleObject.h"
#include "server/zone/objects/creature/damageovertime/DamageOverTime.h"
#include "server/zone/objects/creature/damageovertime/DamageOverTimeList.h"
#include "server/zone/objects/creature/commands/effect/CommandEffect.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "server/zone/objects/installation/InstallationObject.h"
#include "server/zone/objects/installation/components/TurretDataComponent.h"
#include "server/zone/objects/installation/components/TurretFireTask.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/sui/SuiWindowType.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/structure/StructureObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/tangible/threat/ThreatMap.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/tangible/terminal/components/TurretControlTerminalDataComponent.h"
#include "templates/faction/Factions.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "templates/params/creature/CreatureFlag.h"
#include "templates/params/creature/CreatureState.h"
#include "templates/params/creature/CreatureAttribute.h"

using namespace KnightPvpPolicy;

#ifdef COMPILE_CORE3_TESTS
namespace KnightPvpPolicy {
void resetDelayedDamageAttemptsForTests();
uint64_t getDelayedDamageAttemptsForTests();
}
#endif

TEST(VluPvpDamagePolicyTest, JediWeaponPvpRetainsThreeQuarterDamage) {
	EXPECT_FLOAT_EQ(0.75f, PvpDamagePolicy::weaponMultiplier(true, true, false, true, true));
}

TEST(VluPvpDamagePolicyTest, OrdinaryMeleePvpRetainsThreeQuarterDamage) {
	EXPECT_FLOAT_EQ(0.75f, PvpDamagePolicy::weaponMultiplier(true, true, false, false, true));
}

TEST(VluPvpDamagePolicyTest, OrdinaryRangedPvpRetainsExistingQuarterDamage) {
	EXPECT_FLOAT_EQ(0.25f, PvpDamagePolicy::weaponMultiplier(true, true, false, false, false));
}

TEST(VluPvpDamagePolicyTest, ForceAndNonPvpDamageRemainUnmodified) {
	EXPECT_FLOAT_EQ(1.f, PvpDamagePolicy::weaponMultiplier(true, true, true, true, true));
	EXPECT_FLOAT_EQ(1.f, PvpDamagePolicy::weaponMultiplier(true, false, false, true, true));
	EXPECT_FLOAT_EQ(1.f, PvpDamagePolicy::weaponMultiplier(false, true, false, true, true));
}

TEST(PetDamagePolicyTest, PlayerOwnedPetsDealTenTimesCurrentDamage) {
	EXPECT_FLOAT_EQ(10.f, PetDamagePolicy::outgoingMultiplier(true, true));
	EXPECT_FLOAT_EQ(1.f, PetDamagePolicy::outgoingMultiplier(true, false));
	EXPECT_FLOAT_EQ(1.f, PetDamagePolicy::outgoingMultiplier(false, true));
}

TEST(PvpShotEffectPolicyTest, NamedPlayerPvpShotsUseNinetyFivePercentFinalChance) {
	EXPECT_TRUE(PvpShotEffectPolicy::applies(true, true, true));
	EXPECT_FALSE(PvpShotEffectPolicy::applies(true, false, true));
	EXPECT_FALSE(PvpShotEffectPolicy::applies(false, true, true));
	EXPECT_FALSE(PvpShotEffectPolicy::applies(true, true, false));

	int successes = 0;
	for (int roll = 0; roll < 100; ++roll) {
		if (PvpShotEffectPolicy::succeeds(roll))
			++successes;
	}

	EXPECT_EQ(95, successes);
	EXPECT_FALSE(PvpShotEffectPolicy::succeeds(-1));
	EXPECT_FALSE(PvpShotEffectPolicy::succeeds(100));
}

TEST(MastersFocusPolicyTest, ExactlyThirtyPercentOfPercentileRollsBypassDefenses) {
	int bypasses = 0;
	for (int roll = 0; roll < 100; ++roll) {
		if (MastersFocusPolicy::bypassesDefenses(roll))
			++bypasses;
	}

	EXPECT_EQ(30, bypasses);
	EXPECT_FALSE(MastersFocusPolicy::bypassesDefenses(-1));
	EXPECT_FALSE(MastersFocusPolicy::bypassesDefenses(100));
}

TEST(MastersFocusPolicyTest, RequiresEarnedRankZeroOrHigher) {
	EXPECT_FALSE(MastersFocusPolicy::hasRequiredRank(-1));
	EXPECT_TRUE(MastersFocusPolicy::hasRequiredRank(0));
	EXPECT_TRUE(MastersFocusPolicy::hasRequiredRank(1));
	EXPECT_TRUE(MastersFocusPolicy::hasRequiredRank(11));
}

TEST(MastersFocusPolicyTest, AppliesOnlyToNonForceSaberAbilitiesInPlayerPvp) {
	EXPECT_TRUE(MastersFocusPolicy::isQualifyingStrike(true, true, false, true, true));
	EXPECT_FALSE(MastersFocusPolicy::isQualifyingStrike(false, true, false, true, true));
	EXPECT_FALSE(MastersFocusPolicy::isQualifyingStrike(true, false, false, true, true));
	EXPECT_FALSE(MastersFocusPolicy::isQualifyingStrike(true, true, true, true, true));
	EXPECT_FALSE(MastersFocusPolicy::isQualifyingStrike(true, true, false, false, true));
	EXPECT_FALSE(MastersFocusPolicy::isQualifyingStrike(true, true, false, true, false));
}

namespace {

template<typename Tag, typename Tag::type member>
struct PrivateMemberAccess {
	friend typename Tag::type privateMember(Tag) { return member; }
};

// Wire the real award path in an isolated zone without starting login or SQL.
struct FixturePlayerManagerMember {
	using type = ManagedReference<PlayerManager*> ZoneServerImplementation::*;
	friend type privateMember(FixturePlayerManagerMember);
};
template struct PrivateMemberAccess<FixturePlayerManagerMember, &ZoneServerImplementation::playerManager>;

struct FixtureProcessMember {
	using type = ManagedReference<ZoneProcessServer*> SceneObjectImplementation::*;
	friend type privateMember(FixtureProcessMember);
};
template struct PrivateMemberAccess<FixtureProcessMember, &SceneObjectImplementation::server>;

class BadgeFixtureManagerImplementation : public PlayerManagerImplementation {
public:
	BadgeFixtureManagerImplementation() : PlayerManagerImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};

class BadgeFixtureManager : public PlayerManager {
public:
	BadgeFixtureManager() : PlayerManager(DummyConstructorParameter::instance()) {
		auto impl = new BadgeFixtureManagerImplementation();
		_setImplementation(impl);
		impl->attach(this);
	}
};

struct BrokerNamingDirectoryMember {
	using type = NamingDirectoryService* DistributedObjectBroker::*;
	friend type privateMember(BrokerNamingDirectoryMember);
};

template struct PrivateMemberAccess<BrokerNamingDirectoryMember,
		&DistributedObjectBroker::namingDirectoryService>;

class KnightRankSkill : public Skill {
public:
	KnightRankSkill() { skillName = "force_title_jedi_rank_03"; }
};

class PolicyPlayerImplementation : public CreatureObjectImplementation {
private:
	Reference<Skill*> knightSkill;

public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost, bool knight) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
		for (int attribute = 0; attribute < 9; ++attribute) {
			baseHAM.add(0);
			hamList.add(0);
			maxHamList.add(0);
			wounds.add(0);
		}
		if (knight) {
			knightSkill = new KnightRankSkill();
			skillList.add(knightSkill, nullptr);
		}
	}

	bool isPlayerCreature() override { return true; }
	void setFixtureGroup(GroupObject* value) { group = value; }
	void bindCreditsForStores() { creditObject = new CreditObject(); }
};

class PolicyPlayer : public CreatureObject {
public:
	void setFixtureGroup(GroupObject* value) {
		static_cast<PolicyPlayerImplementation*>(_getImplementation())->setFixtureGroup(value);
	}
	PolicyPlayer(PlayerObject* ghost, bool knight) : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new PolicyPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this, ghost, knight);
	}
};

class PolicyInstallationImplementation : public InstallationObjectImplementation {
public:
	PolicyInstallationImplementation() :
			InstallationObjectImplementation(DummyConstructorParameter::instance()) {}

	void attach(DistributedObjectStub* stub, DataObjectComponent* component) {
		_setStub(stub);
		if (component != nullptr) {
			dataObjectComponent = component;
			component->setParent(dynamic_cast<SceneObject*>(stub));
		}
	}
};

class PolicyInstallation : public InstallationObject {
public:
	explicit PolicyInstallation(DataObjectComponent* component = nullptr) :
			InstallationObject(DummyConstructorParameter::instance()) {
		auto implementation = new PolicyInstallationImplementation();
		_setImplementation(implementation);
		implementation->attach(this, component);
	}
};

class PolicyTangibleImplementation : public TangibleObjectImplementation {
public:
	PolicyTangibleImplementation() :
			TangibleObjectImplementation(DummyConstructorParameter::instance()) {}

	void attach(DistributedObjectStub* stub, DataObjectComponent* component) {
		_setStub(stub);
		if (component != nullptr) {
			dataObjectComponent = component;
			component->setParent(dynamic_cast<SceneObject*>(stub));
		}
	}
};

class PolicyTangible : public TangibleObject {
public:
	explicit PolicyTangible(DataObjectComponent* component) :
			TangibleObject(DummyConstructorParameter::instance()) {
		auto implementation = new PolicyTangibleImplementation();
		_setImplementation(implementation);
		implementation->attach(this, component);
	}
};

class PolicyWeaponImplementation : public WeaponObjectImplementation {
public:
	PolicyWeaponImplementation() :
			WeaponObjectImplementation(DummyConstructorParameter::instance()) {}

	void attach(DistributedObjectStub* stub, bool saber) {
		_setStub(stub);
		weaponTemplate = new SharedWeaponObjectTemplate();
		if (saber)
			weaponTemplate->addDerivedFile("object/weapon/melee/sword/base/shared_crafted_lightsaber_base.iff");
		// A real equipped weapon always has a primary secondary-defense entry.
		// PvP's production hit calculation indexes it even at zero skill rating.
		Vector<String> defenses; defenses.add("dodge");
		weaponTemplate->setDefenderSecondaryDefenseModifiers(defenses);
	}
};

class PolicyWeapon : public WeaponObject {
public:
	explicit PolicyWeapon(bool saber = false) : WeaponObject(DummyConstructorParameter::instance()) {
		auto implementation = new PolicyWeaponImplementation();
		_setImplementation(implementation);
		implementation->attach(this, saber);
	}
};

class PolicyObjectManager : public DOBObjectManager {
private:
	HashTable<uint64, DistributedObject*> objects;

public:
	PolicyObjectManager() {
		// DOBObjectManager starts the persistence commit watcher. This fixture
		// has no database and uses only the in-memory lookup override, so stop
		// that watcher immediately and leave its singleton in a clean terminal
		// state for process teardown.
		CommitMasterTransactionThread::instance()->shutdown();
	}

	Reference<DistributedObject*> getObject(uint64 objectID) override {
		return objects.get(objectID);
	}

	Reference<DistributedObjectStub*> loadPersistentObject(uint64 objectID) override {
		return nullptr;
	}

	void registerObject(DistributedObject* object) {
		objects.put(object->_getObjectID(), object);
	}
};

struct PolicyWorld {
	PolicyObjectManager* objectManager;
	Reference<ZoneServer*> zoneServer;
	Reference<ZoneProcessServer*> processServer;
	Reference<Zone*> zone;

	PolicyWorld() {
		DistributedObjectBroker* broker = DistributedObjectBroker::instance();
		Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
		objectManager = new PolicyObjectManager();
		broker->*privateMember(BrokerNamingDirectoryMember{}) =
				new NamingDirectoryService();
		broker->setCustomObjectManager(objectManager);
		zoneServer = new ZoneServer(ConfigManager::instance());
		processServer = new ZoneProcessServer(zoneServer);
		zone = new Zone(processServer, "knight_tangible_policy_test");
		zone->createContainerComponent();
		zone->_setObjectID(0x77000000);
	}

	void registerObject(DistributedObject* object) {
		objectManager->registerObject(object);
	}
};

bool isolatedObjectLookupFixtureEnabled() {
	const char* enabled = std::getenv("BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST");
	if (enabled == nullptr || String(enabled) != "1")
		return false;

	DOBObjectManager* manager =
			DistributedObjectBroker::instance()->getObjectManager();
	return manager == nullptr ||
			dynamic_cast<PolicyObjectManager*>(manager) != nullptr;
}

PolicyWorld& policyWorld() {
	static auto* world = new PolicyWorld();
	return *world;
}

std::vector<Reference<CreatureObject*>>& retainedPlayers() {
	static auto* objects = new std::vector<Reference<CreatureObject*>>();
	return *objects;
}

std::vector<Reference<PlayerObject*>>& retainedGhosts() {
	static auto* objects = new std::vector<Reference<PlayerObject*>>();
	return *objects;
}

std::vector<Reference<SceneObject*>>& retainedScenes() {
	static auto* objects = new std::vector<Reference<SceneObject*>>();
	return *objects;
}

std::vector<Reference<SuiBox*>>& retainedSuiBoxes() {
	static auto* objects = new std::vector<Reference<SuiBox*>>();
	return *objects;
}

class OnlinePolicyGhostImplementation : public PlayerObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); onlineStatus = ONLINE; }
};
class OnlinePolicyGhost : public PlayerObject {
public:
	OnlinePolicyGhost() : PlayerObject(DummyConstructorParameter::instance()) {
		auto impl = new OnlinePolicyGhostImplementation();
		_setImplementation(impl);
		impl->attach(this);
	}
};

Reference<CreatureObject*> makePolicyPlayer(bool knight, uint64 id, bool online = false) {
	// Set fixture login state without starting real login/recovery services.
	Reference<PlayerObject*> ghost = online ? new OnlinePolicyGhost() : new PlayerObject();
	ghost->initializeContainerObjectsMap();
	Reference<CreatureObject*> creature = new PolicyPlayer(ghost, knight);
	creature->initializeContainerObjectsMap();
	Reference<WeaponObject*> weapon = new PolicyWeapon();
	weapon->initializeContainerObjectsMap();
	weapon->_setObjectID(id + 0x200000);
	creature->setWeapon(weapon, false);
	creature->_setObjectID(id);
	ghost->_setObjectID(id + 0x100000);
	// These unmanaged fixtures must outlive TestCore's ObjectManager shutdown;
	// destroying a PlayerObject schedules an asynchronous child-store task.
	retainedGhosts().push_back(ghost);
	retainedPlayers().push_back(creature);
	retainedScenes().push_back(static_cast<SceneObject*>(weapon.get()));
	return creature;
}

void deployPolicyObject(SceneObject* object, const String& label) {
	object->initializeContainerObjectsMap();
	policyWorld().registerObject(object);
	retainedScenes().push_back(object);
}

Reference<InstallationObject*> makePolicyDefense(uint64 id, uint64 ownerID,
		DataObjectComponent* component = nullptr) {
	Reference<InstallationObject*> defense = new PolicyInstallation(component);
	defense->_setObjectID(id);
	defense->setOwner(ownerID);
	deployPolicyObject(defense, "KnightPvpPolicyDefense" + String::valueOf(id));
	return defense;
}

Reference<StructureObject*> makePolicyBase(uint64 id, uint64 ownerID) {
	Reference<StructureObject*> base = new BuildingObject();
	base->_setObjectID(id);
	base->setOwner(ownerID);
	deployPolicyObject(base, "KnightPvpPolicyBase" + String::valueOf(id));
	return base;
}

void deployPolicyPlayer(CreatureObject* player) {
	player->initializeContainerObjectsMap();
	policyWorld().registerObject(player);
}

void configureOpposingCombat(CreatureObject* player, InstallationObject* defense) {
	player->setFaction(Factions::FACTIONREBEL);
	player->setFactionStatus(FactionStatus::OVERT);
	player->setPvpStatusBitmask(CreatureFlag::OVERT | CreatureFlag::ATTACKABLE);
	defense->setFaction(Factions::FACTIONIMPERIAL);
	defense->setPvpStatusBitmask(CreatureFlag::ATTACKABLE);
}

void placeForTurretCheck(SceneObject* object, float x, float y) {
	object->setPosition(x, 0.f, y);
	object->setZone(policyWorld().zone);
}

void configureVluTestFaction(CreatureObject* player, uint32 faction, uint32 status) {
	// This zone intentionally has no planetary GCW services. Set the fixture's
	// faction while unzoned, as character loading does; combat queries below
	// still run against the real CreatureObject permission implementation.
	ManagedReference<Zone*> previous = player->getZone();
	player->setZone(nullptr);
	player->setFaction(faction);
	player->setFactionStatus(status);
	player->setZone(previous);
}

void prepareDelayedDamageTarget(CreatureObject* target) {
	for (int attribute = 0; attribute < 9; ++attribute) {
		target->setBaseHAM(attribute, 1000, false);
		target->setMaxHAM(attribute, 1000, false);
		target->setHAM(attribute, 1000, false);
		target->setWounds(attribute, 0, false);
	}
	target->setShockWounds(0);
}

bool waitForTickCompletion(const std::shared_ptr<std::atomic<bool>>& completed) {
	for (int elapsed = 0; elapsed < 5000 &&
			!completed->load(std::memory_order_acquire); elapsed += 5)
		Thread::sleep(5);
	return completed->load(std::memory_order_acquire);
}

bool applyDelayedDamage(CreatureObject* target, CreatureObject* source, uint64 type) {
	prepareDelayedDamageTarget(target);
	DamageOverTime dot(target, source, type, CreatureAttribute::HEALTH, 25, 60, 5);
	auto completed = std::make_shared<std::atomic<bool>>(false);
	dot.setTestTickCompletionSignal(completed);
	dot.setNextTick(Time((uint32) 0));
	dot.applyDot(target);
	if (!waitForTickCompletion(completed))
		return false;
	return target->getHAM(CreatureAttribute::HEALTH) < 1000 ||
			target->getWounds(CreatureAttribute::HEALTH) > 0 ||
			target->getShockWounds() > 0;
}

class PolicyEngineThread final : public Thread {
	std::function<void()> action;

public:
	explicit PolicyEngineThread(std::function<void()> action) :
			Thread("KnightPvpPolicyContentionTest"), action(std::move(action)) {}

	void run() override {
		action();
	}
};

void openTurretControl(CreatureObject* controller,
		TurretControlTerminalDataComponent* controlData) {
	Reference<SuiListBox*> box = new SuiListBox(controller,
			SuiWindowType::HQ_TURRET_TERMINAL);
	controller->getPlayerObject()->addSuiBox(box);
	controlData->setSuiBoxID(box->getBoxID());
	retainedSuiBoxes().push_back(static_cast<SuiBox*>(box.get()));
}

class ScopedPolicyMode {
private:
	String previous;

public:
	explicit ScopedPolicyMode(const String& mode) {
		previous = ConfigManager::instance()->getString(configKey(), "FORCED_OVERT_PVP");
		ConfigManager::instance()->setString(configKey(), mode);
	}

	~ScopedPolicyMode() { ConfigManager::instance()->setString(configKey(), previous); }
};

Participant player(bool knight, std::uint64_t id) {
	return {ControllerKind::PLAYER, knight, id};
}

Participant proxy(bool knightOwner, std::uint64_t ownerID) {
	return {ControllerKind::PLAYER_PROXY, knightOwner, ownerID};
}

const Participant npc = {ControllerKind::NPC, false, 0};
const Participant unknownProxy = {ControllerKind::UNKNOWN_PLAYER_PROXY, false, 0};

} // namespace

namespace {
struct WalkerCommandFixture {
	Reference<CreatureObject*> pilot;
	Reference<VehicleObject*> hull;
	Reference<InstallationObject*> target;
	Reference<WeaponObject*> weapon;
	explicit WalkerCommandFixture(uint64 id) {
		pilot = makePolicyPlayer(false, id, true);
		deployPolicyPlayer(pilot);
		prepareDelayedDamageTarget(pilot);
		hull = new VehicleObject(); hull->_setObjectID(id + 1);
		deployPolicyObject(hull, "VluWalkerCommandHull");
		hull->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/walker_at_st.iff"));
		hull->setMaxCondition(1000000, false); hull->setConditionDamage(0, false);
		hull->setCreatureLink(pilot, false);
		target = makePolicyDefense(id + 2, 0);
		configureOpposingCombat(pilot, target);
		pilot->setPvpStatusBitmask(pilot->getPvpStatusBitmask() | CreatureFlag::PLAYER);
		target->setMaxCondition(100000000, false);
		placeForTurretCheck(pilot, 0, 0); placeForTurretCheck(hull, 0, 0);
		placeForTurretCheck(target, 10, 0);
		pilot->setParent(hull, false); pilot->setState(CreatureState::RIDINGMOUNT, false);
		pilot->setTargetID(target->getObjectID(), false);
		weapon = new PolicyWeapon(); weapon->_setObjectID(id + 3);
		deployPolicyObject(weapon, "VluWalkerCommandWeapon");
		weapon->setMaxCondition(1000, false);
	}
	void expireCooldowns() {
		Locker pilotLock(pilot);
		Locker hullLock(hull, pilot);
		*pilot->getCooldownTimerMap()->updateToCurrentTime("vlu_walker_cannon") = Time((uint32)0);
		*hull->getCooldownTimerMap()->updateToCurrentTime("vlu_walker_cannon") = Time((uint32)0);
	}
};
class InMemoryWalkerCommand : public VluWalkerCannonCommand {
	WalkerCommandFixture& fixture;
protected:
	ManagedReference<WeaponObject*> createCannon() const override {
		EXPECT_TRUE(fixture.pilot->isLockedByCurrentThread());
		EXPECT_FALSE(fixture.hull->isLockedByCurrentThread());
		EXPECT_FALSE(fixture.target->isLockedByCurrentThread());
		return fixture.weapon.get();
	}
public:
	InMemoryWalkerCommand(WalkerCommandFixture& fixture, const char* name = "firelasercannon") :
		VluWalkerCannonCommand(name, policyWorld().processServer), fixture(fixture) {}
};
}

TEST(VluWalkerPvp, EveryWalkerCannonDamagesLegalFootAndMountedPlayers) {
	ASSERT_TRUE(isolatedObjectLookupFixtureEnabled());
	ASSERT_FALSE(ConfigManager::instance()->getPvpMode());
	const char* names[] = {"tcg_at_pt_walker", "walker_at_rt_camo", "walker_at_rt_reg",
		"walker_at_xt", "walker_at_xt_player", "vehicle_atpt", "vehicle_atrt", "vehicle_atxt",
		"walker_at_st", "hoth_at_st", "temp_walker1", "vehicle_atst", "vehicle_atat"};
	int pair = 0;
	for (const char* name : names) for (bool mounted : {false, true}) {
		SCOPED_TRACE(String(name).toCharArray());
		WalkerCommandFixture a(0x79000000 + pair * 0x100), b(0x79000010 + pair * 0x100);
		++pair;
		a.hull->setServerObjectCRC((String("object/mobile/vehicle/") + name + ".iff").hashCode());
		b.hull->setServerObjectCRC(a.hull->getServerObjectCRC());
		// Vehicle riders retain world coordinates; only building children use
		// parent-relative coordinates in SceneObject::getWorldPosition.
		placeForTurretCheck(b.hull, 10, 0); placeForTurretCheck(b.pilot, 10, 0);
		if (!mounted) { b.pilot->setParent(nullptr, false); b.pilot->clearState(CreatureState::RIDINGMOUNT, false); }
		for (auto pilot : {a.pilot.get(), b.pilot.get()}) {
			pilot->getPlayerObject()->setOnLoadScreen(false);
			for (int pool = 0; pool < 9; ++pool) {
				pilot->setBaseHAM(pool, 1000000, false); pilot->setMaxHAM(pool, 1000000, false); pilot->setHAM(pool, 1000000, false);
			}
		}
		a.pilot->getPlayerObject()->addToDuelList(b.pilot);
		b.pilot->getPlayerObject()->addToDuelList(a.pilot);
		ASSERT_TRUE(b.pilot->isAttackableBy(a.pilot));
		ASSERT_FALSE(a.pilot->isInvulnerable()); ASSERT_FALSE(b.pilot->isInvulnerable());
		ASSERT_TRUE(CollisionManager::checkLineOfSight(a.pilot, b.pilot));
		ASSERT_TRUE(CollisionManager::checkLineOfSight(b.pilot, a.pilot));
		InMemoryWalkerCommand command(a); command.setAccuracyBonus(1000);
		for (int attempt = 0; attempt < 10 && b.pilot->getHAM(0) == 1000000; ++attempt) {
			a.expireCooldowns();
			Locker pilotLock(a.pilot);
			ASSERT_EQ(int(QueueCommand::SUCCESS), command.doQueueCommand(a.pilot, b.pilot->getObjectID(), ""));
		}
		EXPECT_LT(b.pilot->getHAM(0), 1000000);
		EXPECT_TRUE(a.pilot->hasDefender(b.pilot));
		EXPECT_TRUE(b.pilot->hasDefender(a.pilot));
		if (mounted) {
			InMemoryWalkerCommand reply(b); reply.setAccuracyBonus(1000);
			for (int attempt = 0; attempt < 10 && a.pilot->getHAM(0) == 1000000; ++attempt) {
				b.expireCooldowns(); Locker pilotLock(b.pilot);
				ASSERT_EQ(int(QueueCommand::SUCCESS), reply.doQueueCommand(b.pilot, a.pilot->getObjectID(), ""));
			}
			EXPECT_LT(a.pilot->getHAM(0), 1000000);
		}
	}
}

TEST(VluWalkerPvp, VisibilityNeverGrantsPvpConsentOrBypassesRange) {
	ASSERT_TRUE(isolatedObjectLookupFixtureEnabled());
	WalkerCommandFixture a(0x79010000), b(0x79010100);
	a.pilot->getPlayerObject()->setOnLoadScreen(false); b.pilot->getPlayerObject()->setOnLoadScreen(false);
	placeForTurretCheck(b.hull, 10, 0);
	ASSERT_TRUE(CollisionManager::checkLineOfSight(a.pilot, b.pilot));
	ASSERT_FALSE(b.pilot->isAttackableBy(a.pilot));
	InMemoryWalkerCommand command(a);
	Locker pilotLock(a.pilot);
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(a.pilot, b.pilot->getObjectID(), ""));
	EXPECT_FALSE(a.pilot->hasDefender(b.pilot));
	EXPECT_TRUE(a.pilot->checkCooldownRecovery("vlu_walker_cannon"));
	a.pilot->getPlayerObject()->addToDuelList(b.pilot);
	EXPECT_FALSE(b.pilot->isAttackableBy(a.pilot));
	b.pilot->getPlayerObject()->addToDuelList(a.pilot);
	ASSERT_TRUE(b.pilot->isAttackableBy(a.pilot));
	placeForTurretCheck(b.hull, 1000, 0); placeForTurretCheck(b.pilot, 1000, 0);
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(a.pilot, b.pilot->getObjectID(), ""));
	EXPECT_EQ(1000, b.pilot->getHAM(0));
	EXPECT_FALSE(a.pilot->hasDefender(b.pilot));
}

TEST(VluWalkerPvp, SeparateBuildingsAndOrdinaryVehiclePairsKeepPriorLosRules) {
	ASSERT_TRUE(isolatedObjectLookupFixtureEnabled());
	WalkerCommandFixture a(0x79020000), b(0x79020100);
	placeForTurretCheck(b.hull, 10, 0);
	ASSERT_TRUE(CollisionManager::checkLineOfSight(a.pilot, b.pilot));
	const uint32 walker = a.hull->getServerObjectCRC();
	a.hull->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/speederbike.iff"));
	b.hull->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/speederbike.iff"));
	EXPECT_FALSE(CollisionManager::checkLineOfSight(a.pilot, b.pilot));
	a.hull->setServerObjectCRC(walker); b.hull->setServerObjectCRC(walker);
	a.hull->setCreatureLink(nullptr, false); b.hull->setCreatureLink(nullptr, false);
	EXPECT_FALSE(CollisionManager::checkLineOfSight(a.pilot, b.pilot));
	a.hull->setCreatureLink(a.pilot, false); b.hull->setCreatureLink(b.pilot, false);
	auto buildingA = makePolicyBase(0x79020200, 0), buildingB = makePolicyBase(0x79020300, 0);
	a.hull->setParent(buildingA, false); b.hull->setParent(buildingB, false);
	EXPECT_FALSE(CollisionManager::checkLineOfSight(a.pilot, b.pilot));
}

TEST(VluWalkerToolbar, RealCommandUsesSelectedTargetAndSharesAliasCooldown) {
	ASSERT_TRUE(isolatedObjectLookupFixtureEnabled());
	WalkerCommandFixture f(0x78100100);
	InMemoryWalkerCommand command(f), radial(f, "vluwalkercannon");
	Locker pilotLock(f.pilot);
	ASSERT_EQ(int(QueueCommand::SUCCESS), command.doQueueCommand(f.pilot, 0, ""));
	EXPECT_GT(f.target->getConditionDamage(), 0);
	EXPECT_TRUE(f.pilot->hasDefender(f.target));
	EXPECT_TRUE(f.target->hasDefender(f.pilot));
	const int before = f.target->getConditionDamage();
	EXPECT_EQ(int(QueueCommand::GENERALERROR), radial.doQueueCommand(f.pilot, f.target->getObjectID(), String::valueOf(f.hull->getObjectID())));
	EXPECT_EQ(before, f.target->getConditionDamage());
	EXPECT_FALSE(f.hull->isLockedByCurrentThread());
	EXPECT_FALSE(f.target->isLockedByCurrentThread());
	EXPECT_FALSE(f.weapon->isLockedByCurrentThread());
}

TEST(VluWalkerToolbar, RealCommandRejectsInvalidHullTargetStateAndStaleMenu) {
	ASSERT_TRUE(isolatedObjectLookupFixtureEnabled());
	WalkerCommandFixture f(0x78100200);
	InMemoryWalkerCommand command(f);
	Locker pilotLock(f.pilot);
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(f.pilot, 0, "999"));
	f.hull->setDisabled(true);
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(f.pilot, 0, ""));
	f.hull->setDisabled(false); f.hull->setCreatureLink(nullptr, false);
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(f.pilot, 0, ""));
	f.hull->setCreatureLink(f.pilot, false);
	f.hull->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/speederbike.iff"));
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(f.pilot, 0, ""));
	f.hull->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/walker_at_st.iff"));
	f.target->setPvpStatusBitmask(CreatureFlag::NONE);
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(f.pilot, 0, ""));
	f.target->setPvpStatusBitmask(CreatureFlag::ATTACKABLE); f.target->setPosition(1000, 0, 0);
	EXPECT_EQ(int(QueueCommand::INVALIDTARGET), command.doQueueCommand(f.pilot, 0, ""));
	f.pilot->getPlayerObject()->setOffline();
	EXPECT_EQ(int(QueueCommand::INVALIDSTATE), command.doQueueCommand(f.pilot, 0, ""));
	EXPECT_EQ(0, f.target->getConditionDamage());
	EXPECT_FALSE(f.pilot->hasDefender(f.target));
}

TEST(VluWalkerToolbar, BusyHullFailsPromptlyAndDoesNotConsumeCooldown) {
	ASSERT_TRUE(isolatedObjectLookupFixtureEnabled());
	WalkerCommandFixture f(0x78100300);
	InMemoryWalkerCommand command(f);
	std::atomic<bool> held{false}, release{false};
	PolicyEngineThread worker([&] {
		Locker hullLock(f.hull);
		held.store(true);
		while (!release.load()) Thread::sleep(1);
	});
	worker.start();
	while (!held.load()) Thread::sleep(1);
	{
		Locker pilotLock(f.pilot);
		EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(f.pilot, 0, ""));
		EXPECT_TRUE(f.pilot->checkCooldownRecovery("vlu_walker_cannon"));
		EXPECT_FALSE(CombatManager::instance()->startCombat(f.pilot, f.target, true, false, STRING_HASHCODE("firelasercannon")));
	}
	release.store(true); worker.join();
	EXPECT_EQ(0, f.target->getConditionDamage());
}

TEST(VluWalkerToolbar, ConcurrentTargetHullAndPilotOperationsFinishWithoutCarriedLocks) {
	ASSERT_TRUE(isolatedObjectLookupFixtureEnabled());
	WalkerCommandFixture f(0x78100400);
	InMemoryWalkerCommand command(f);
	std::atomic<int> operations{0};
	PolicyEngineThread competitor([&] {
		for (int i = 0; i < 200; ++i) {
			{
				Locker targetLock(f.target);
				Locker hullLock(f.hull);
				++operations;
			}
			Thread::sleep(1);
		}
	});
	competitor.start();
	int hits = 0;
	for (int i = 0; i < 50; ++i) {
		f.expireCooldowns();
		{
			Locker pilotLock(f.pilot);
			if (command.doQueueCommand(f.pilot, 0, "") == QueueCommand::SUCCESS) ++hits;
		}
		Thread::sleep(1);
	}
	competitor.join(); // Runner kills any deadlocked test process at its deadline.
	EXPECT_EQ(200, operations.load());
	EXPECT_GT(hits, 0); EXPECT_GT(f.target->getConditionDamage(), 0);
	RecordProperty("successfulShots", hits);
	Locker pilotLock(f.pilot);
	EXPECT_FALSE(CombatManager::instance()->startCombat(f.pilot, f.target));
}

TEST(KnightPvpPolicyTest, ForcedModePreservesEveryExistingPvpReason) {
	const Participant knight = player(true, 10);
	const Participant other = player(false, 20);

	EXPECT_FALSE(blocksAttack(Mode::FORCED_OVERT_PVP, knight, other, false));
	EXPECT_FALSE(blocksAttack(Mode::FORCED_OVERT_PVP, other, knight, false));
	EXPECT_FALSE(blocksAttack(Mode::FORCED_OVERT_PVP, proxy(true, 10), other, false));
	EXPECT_FALSE(blocksAttack(Mode::FORCED_OVERT_PVP, knight, unknownProxy, false));
}

TEST(KnightPvpPolicyTest, VoluntaryModeBlocksKnightPvpSymmetrically) {
	const Participant knight = player(true, 10);
	const Participant other = player(false, 20);

	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, knight, other, false));
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, other, knight, false));
}

TEST(KnightPvpPolicyTest, MutuallyAcceptedOwnerDuelIsTheOnlyKnightPvpException) {
	const Participant knight = player(true, 10);
	const Participant other = player(false, 20);

	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, knight, other, true));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, other, knight, true));

	// Faction, bounty, guild-war, personal-enemy, TEF, and global-PvP reasons all
	// arrive here without a mutually accepted owner duel and remain blocked.
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, knight, other, false));
}

TEST(KnightPvpPolicyTest, KnightOwnerPetsAndVehiclesAreProtectedInBothDirections) {
	const Participant knightProxy = proxy(true, 10);
	const Participant other = player(false, 20);
	const Participant otherProxy = proxy(false, 20);

	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, knightProxy, other, false));
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, other, knightProxy, false));
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, player(true, 10), otherProxy, false));
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, otherProxy, player(true, 10), false));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, knightProxy, otherProxy, true));
}

TEST(KnightPvpPolicyTest, NpcCombatIsPreservedForKnightsAndTheirProxies) {
	const Participant knight = player(true, 10);
	const Participant knightProxy = proxy(true, 10);

	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, knight, npc, false));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, npc, knight, false));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, knightProxy, npc, false));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, npc, knightProxy, false));
}

TEST(KnightPvpPolicyTest, GeneralNonKnightPvpIsUnaffected) {
	const Participant first = player(false, 10);
	const Participant second = player(false, 20);

	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, first, second, false));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, second, first, false));
}

TEST(KnightPvpPolicyTest, UnknownProxyOwnerFailsClosedOnlyAgainstPlayerControlledActors) {
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, unknownProxy, player(false, 20), false));
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, player(false, 20), unknownProxy, false));
	EXPECT_TRUE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, unknownProxy, proxy(true, 10), true));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, unknownProxy, npc, false));
	EXPECT_FALSE(blocksAttack(Mode::VOLUNTARY_OVERT_PVE, npc, unknownProxy, false));
}

TEST(KnightPvpPolicyTest, KnightQualificationRequiresRank03OrValidatedHigherFrsState) {
	EXPECT_TRUE(hasRecognizedKnightState(true, false, false, 0, -1, false));
	EXPECT_TRUE(hasRecognizedKnightState(false, true, false, 1, 4, true));
	EXPECT_TRUE(hasRecognizedKnightState(false, false, true, 2, 8, true));

	EXPECT_FALSE(hasRecognizedKnightState(false, false, true, 0, -1, false));
	EXPECT_FALSE(hasRecognizedKnightState(false, true, false, 1, 3, true));
	EXPECT_FALSE(hasRecognizedKnightState(false, false, false, 1, 0, true));
}

TEST(KnightPvpPolicyTest, ConfigurationDefaultsAndUnknownValuesRemainPortableForcedMode) {
	EXPECT_EQ(Mode::FORCED_OVERT_PVP, parseMode(""));
	EXPECT_EQ(Mode::FORCED_OVERT_PVP, parseMode("FORCED_OVERT_PVP"));
	EXPECT_EQ(Mode::FORCED_OVERT_PVP, parseMode("unexpected"));
	EXPECT_EQ(Mode::VOLUNTARY_OVERT_PVE, parseMode("VOLUNTARY_OVERT_PVE"));
}

TEST(KnightPvpPolicyTest, VoluntaryTransitionClearsLegacyForcedOvertExactlyOnce) {
	EXPECT_EQ(FactionStatusAction::FORCE_OVERT,
			factionStatusAction(Mode::FORCED_OVERT_PVP, voluntaryMigrationMarker(), false));

	EXPECT_EQ(FactionStatusAction::CLEAR_LEGACY_FORCED_OVERT,
			factionStatusAction(Mode::VOLUNTARY_OVERT_PVE, forcedMigrationMarker(), true));

	// After the migration marker is persisted, later overt choices survive login.
	EXPECT_EQ(FactionStatusAction::PRESERVE,
			factionStatusAction(Mode::VOLUNTARY_OVERT_PVE, voluntaryMigrationMarker(), true));
	EXPECT_EQ(FactionStatusAction::PRESERVE,
			factionStatusAction(Mode::VOLUNTARY_OVERT_PVE, voluntaryMigrationMarker(), false));
}

TEST(KnightPvpPolicyTest, ProductionResolverBlocksRealKnightPlayerSymmetrically) {
	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	auto knight = makePolicyPlayer(true, 10);
	auto other = makePolicyPlayer(false, 20);

	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knight, other));
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(other, knight));
}

TEST(KnightPvpPolicyTest, ProductionResolverHandlesVehicleOwnersCyclesAndNullOwners) {
	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	auto knight = makePolicyPlayer(true, 10);
	auto other = makePolicyPlayer(false, 20);
	Reference<VehicleObject*> knightVehicle = new VehicleObject();
	Reference<VehicleObject*> otherVehicle = new VehicleObject();
	knightVehicle->setCreatureLink(knight, false);
	otherVehicle->setCreatureLink(other, false);

	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knightVehicle, other));
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(other, knightVehicle));
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knight, otherVehicle));

	Reference<VehicleObject*> cyclicA = new VehicleObject();
	Reference<VehicleObject*> cyclicB = new VehicleObject();
	cyclicA->setCreatureLink(cyclicB, false);
	cyclicB->setCreatureLink(cyclicA, false);
	Reference<VehicleObject*> noOwner = new VehicleObject();
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(cyclicA, other));
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(other, cyclicA));
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(noOwner, other));
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(other, noOwner));
}

TEST(KnightPvpPolicyTest, ProductionResolverUsesMutuallyAcceptedOwnerDuelForProxies) {
	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	auto knight = makePolicyPlayer(true, 10);
	auto other = makePolicyPlayer(false, 20);
	Reference<VehicleObject*> knightVehicle = new VehicleObject();
	Reference<VehicleObject*> otherVehicle = new VehicleObject();
	knightVehicle->setCreatureLink(knight, false);
	otherVehicle->setCreatureLink(other, false);

	knight->getPlayerObject()->addToDuelList(other);
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knightVehicle, otherVehicle));
	other->getPlayerObject()->addToDuelList(knight);
	EXPECT_FALSE(KnightPvpPolicy::blocksAttack(knightVehicle, otherVehicle));
	EXPECT_FALSE(KnightPvpPolicy::blocksAttack(otherVehicle, knightVehicle));
}

TEST(KnightPvpPolicyTest, ProductionResolverPreservesNpcCombatAndForcedMode) {
	auto knight = makePolicyPlayer(true, 10);
	Reference<CreatureObject*> npcActor = new CreatureObject();

	{
		ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
		EXPECT_FALSE(KnightPvpPolicy::blocksAttack(knight, npcActor));
		EXPECT_FALSE(KnightPvpPolicy::blocksAttack(npcActor, knight));
	}
	{
		ScopedPolicyMode mode("FORCED_OVERT_PVP");
		auto other = makePolicyPlayer(false, 20);
		EXPECT_FALSE(KnightPvpPolicy::blocksAttack(knight, other));
		EXPECT_FALSE(KnightPvpPolicy::blocksAttack(other, knight));
	}
}

TEST(KnightPvpPolicyTest, DelayedSourceCaptureBindsPlayerAndProxyControllers) {
	auto knight = makePolicyPlayer(true, 0x700001);
	Reference<VehicleObject*> proxySource = new VehicleObject();
	proxySource->setCreatureLink(knight, false);

	const DelayedDamageSource direct = captureDelayedDamageSource(knight);
	EXPECT_EQ(DelayedSourceKind::PLAYER_CONTROLLED, direct.kind);
	EXPECT_EQ(knight->getObjectID(), direct.controllerID);
	EXPECT_TRUE(direct.protectedKnight);

	const DelayedDamageSource proxy = captureDelayedDamageSource(proxySource);
	EXPECT_EQ(DelayedSourceKind::PLAYER_CONTROLLED, proxy.kind);
	EXPECT_EQ(knight->getObjectID(), proxy.controllerID);
	EXPECT_TRUE(proxy.protectedKnight);

	Reference<CreatureObject*> npcSource = new CreatureObject();
	EXPECT_EQ(DelayedSourceKind::NPC, captureDelayedDamageSource(npcSource).kind);
	EXPECT_EQ(DelayedSourceKind::ENVIRONMENT,
			captureDelayedDamageSource(nullptr).kind);

	DamageOverTime persisted(knight, knight, CreatureState::BLEEDING,
			CreatureAttribute::HEALTH, 25, 60);
	DamageOverTime copied(persisted);
	EXPECT_EQ(static_cast<uint8>(DelayedSourceKind::PLAYER_CONTROLLED),
			copied.getDelayedSourceKind());
	EXPECT_EQ(knight->getObjectID(), copied.getResponsiblePlayerID());
	EXPECT_TRUE(copied.wasSourceProtectedKnight());

	ObjectOutputStream output(500);
	ASSERT_TRUE(persisted.toBinaryStream(&output));
	output.reset();
	ObjectInputStream input;
	output.copy(&input, 0);
	input.reset();
	DamageOverTime restored;
	ASSERT_TRUE(restored.parseFromBinaryStream(&input));
	EXPECT_EQ(static_cast<uint8>(DelayedSourceKind::PLAYER_CONTROLLED),
			restored.getDelayedSourceKind());
	EXPECT_EQ(knight->getObjectID(), restored.getResponsiblePlayerID());
	EXPECT_TRUE(restored.wasSourceProtectedKnight());
	EXPECT_FALSE(restored.hasCapturedTrialOrigin());

	// Historical records omit the new fields. Constructor defaults are the
	// conservative migration state used when named fields are absent.
	DamageOverTime historical;
	EXPECT_EQ(static_cast<uint8>(DelayedSourceKind::LEGACY_UNKNOWN),
			historical.getDelayedSourceKind());
	EXPECT_EQ(0u, historical.getResponsiblePlayerID());
	EXPECT_FALSE(historical.wasSourceProtectedKnight());
	EXPECT_FALSE(historical.hasCapturedTrialOrigin());
}

TEST(ZKnightTangiblePvpPolicyTest, ProductionStructuralDefensePolicyIsSymmetricAndDuelOnly) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	auto knight = makePolicyPlayer(true, 0x710001);
	auto owner = makePolicyPlayer(false, 0x710002);
	deployPolicyPlayer(knight);
	deployPolicyPlayer(owner);
	auto base = makePolicyBase(0x710003, owner->getObjectID());
	auto turretData = new TurretDataComponent();
	auto turret = makePolicyDefense(0x710004, base->getObjectID(), turretData);
	configureOpposingCombat(knight, turret);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(turret, 2.f, 1.f);

	{
		ScopedPolicyMode mode("FORCED_OVERT_PVP");
		EXPECT_FALSE(KnightPvpPolicy::blocksAttack(knight, turret));
		EXPECT_TRUE(knight->isAttackableBy(turret));
		EXPECT_TRUE(turret->isAttackableBy(knight));
	}

	{
		ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
		EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knight, turret));
		EXPECT_FALSE(knight->isAttackableBy(turret));
		EXPECT_FALSE(turret->isAttackableBy(knight));
		EXPECT_FALSE(turretData->checkTarget(knight, turret, false));

		knight->getPlayerObject()->addToDuelList(owner);
		EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knight, turret));
		owner->getPlayerObject()->addToDuelList(knight);
		EXPECT_FALSE(KnightPvpPolicy::blocksAttack(knight, turret));
		EXPECT_TRUE(knight->isAttackableBy(turret));
		EXPECT_TRUE(turret->isAttackableBy(knight));
		EXPECT_TRUE(turretData->checkTarget(knight, turret, false));
	}
}

TEST(ZKnightTangiblePvpPolicyTest, ProductionStructuralResolverPreservesNpcAndNarrowsUnknownFailure) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	auto knight = makePolicyPlayer(true, 0x720001);
	auto other = makePolicyPlayer(false, 0x720002);
	deployPolicyPlayer(knight);
	deployPolicyPlayer(other);

	auto ownerZero = makePolicyDefense(0x720003, 0);
	configureOpposingCombat(knight, ownerZero);
	EXPECT_FALSE(KnightPvpPolicy::blocksAttack(knight, ownerZero));
	EXPECT_TRUE(knight->isAttackableBy(ownerZero));
	EXPECT_TRUE(ownerZero->isAttackableBy(knight));

	auto missingOwner = makePolicyDefense(0x720004, 0x72FFFF);
	configureOpposingCombat(knight, missingOwner);
	configureOpposingCombat(other, missingOwner);
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knight, missingOwner));
	EXPECT_FALSE(KnightPvpPolicy::blocksAttack(other, missingOwner));
	EXPECT_FALSE(knight->isAttackableBy(missingOwner));
	EXPECT_TRUE(other->isAttackableBy(missingOwner));

	auto cyclicBase = makePolicyBase(0x720005, 0x720006);
	auto cyclicDefense = makePolicyDefense(0x720006, cyclicBase->getObjectID());
	configureOpposingCombat(knight, cyclicDefense);
	EXPECT_TRUE(KnightPvpPolicy::blocksAttack(knight, cyclicDefense));
	EXPECT_FALSE(KnightPvpPolicy::blocksAttack(other, cyclicDefense));

	Reference<CreatureObject*> npcOwner = new CreatureObject();
	npcOwner->_setObjectID(0x720007);
	deployPolicyObject(npcOwner, "KnightPvpPolicyNpcOwner");
	auto npcBase = makePolicyBase(0x720008, npcOwner->getObjectID());
	auto npcDefense = makePolicyDefense(0x720009, npcBase->getObjectID());
	configureOpposingCombat(knight, npcDefense);
	EXPECT_FALSE(KnightPvpPolicy::blocksAttack(knight, npcDefense));
	EXPECT_TRUE(knight->isAttackableBy(npcDefense));
	EXPECT_TRUE(npcDefense->isAttackableBy(knight));
}

TEST(ZKnightTangiblePvpPolicyTest, ProductionManualTurretRequiresEveryLivePlayerParticipantDuel) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	auto knight = makePolicyPlayer(true, 0x730001);
	auto owner = makePolicyPlayer(false, 0x730002);
	auto controller = makePolicyPlayer(false, 0x730003);
	deployPolicyPlayer(knight);
	deployPolicyPlayer(owner);
	deployPolicyPlayer(controller);
	auto base = makePolicyBase(0x730004, owner->getObjectID());
	auto turretData = new TurretDataComponent();
	auto turret = makePolicyDefense(0x730005, base->getObjectID(), turretData);
	auto controlData = new TurretControlTerminalDataComponent();
	Reference<TangibleObject*> terminal = new PolicyTangible(controlData);
	terminal->_setObjectID(0x730006);
	deployPolicyObject(terminal, "KnightPvpPolicyControlTerminal");
	configureOpposingCombat(knight, turret);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(turret, 2.f, 1.f);
	placeForTurretCheck(terminal, 2.f, 2.f);
	turretData->setController(controller);
	TurretFireTask task(turret, terminal, true);

	// The structural owner has consent, but a borrowed live controller does not.
	knight->getPlayerObject()->addToDuelList(owner);
	owner->getPlayerObject()->addToDuelList(knight);
	openTurretControl(controller, controlData);
	EXPECT_TRUE(task.checkTurretController(turretData, controller));
	EXPECT_FALSE(task.checkTarget(turret, knight));

	knight->getPlayerObject()->addToDuelList(controller);
	controller->getPlayerObject()->addToDuelList(knight);
	openTurretControl(controller, controlData);
	EXPECT_TRUE(task.checkTarget(turret, knight));

	knight->getPlayerObject()->removeFromDuelList(owner);
	owner->getPlayerObject()->removeFromDuelList(knight);
	knight->getPlayerObject()->removeFromDuelList(controller);
	controller->getPlayerObject()->removeFromDuelList(knight);
	{
		ScopedPolicyMode forced("FORCED_OVERT_PVP");
		openTurretControl(controller, controlData);
		EXPECT_TRUE(task.checkTarget(turret, knight));
	}

	// Automatic fire supplies no controller and therefore uses structural
	// ownership only; an owner-zero defense remains NPC/environmental PvE.
	auto npcTurretData = new TurretDataComponent();
	auto npcTurret = makePolicyDefense(0x730007, 0, npcTurretData);
	configureOpposingCombat(knight, npcTurret);
	placeForTurretCheck(npcTurret, 2.f, 1.f);
	EXPECT_FALSE(KnightPvpPolicy::blocksManualTangibleAttack(
			knight, npcTurret, nullptr));
	EXPECT_TRUE(npcTurretData->checkTarget(knight, npcTurret, false));

	auto unrelatedController = makePolicyPlayer(false, 0x730008);
	deployPolicyPlayer(unrelatedController);
	npcTurretData->setController(unrelatedController);
	TurretFireTask npcTask(npcTurret, terminal, true);
	openTurretControl(unrelatedController, controlData);
	EXPECT_FALSE(npcTask.checkTarget(npcTurret, knight));
	knight->getPlayerObject()->addToDuelList(unrelatedController);
	unrelatedController->getPlayerObject()->addToDuelList(knight);
	openTurretControl(unrelatedController, controlData);
	EXPECT_TRUE(npcTask.checkTarget(npcTurret, knight));

	// A Knight owner's consent cannot be lent to an unrelated controller.
	auto nonKnightTarget = makePolicyPlayer(false, 0x730009);
	auto knightOwner = makePolicyPlayer(true, 0x73000A);
	deployPolicyPlayer(nonKnightTarget);
	deployPolicyPlayer(knightOwner);
	auto knightBase = makePolicyBase(0x73000B, knightOwner->getObjectID());
	auto knightTurretData = new TurretDataComponent();
	auto knightTurret = makePolicyDefense(0x73000C,
			knightBase->getObjectID(), knightTurretData);
	configureOpposingCombat(nonKnightTarget, knightTurret);
	placeForTurretCheck(nonKnightTarget, 1.f, 1.f);
	placeForTurretCheck(knightTurret, 2.f, 1.f);
	knightTurretData->setController(controller);
	TurretFireTask knightOwnerTask(knightTurret, terminal, true);
	nonKnightTarget->getPlayerObject()->addToDuelList(knightOwner);
	knightOwner->getPlayerObject()->addToDuelList(nonKnightTarget);
	openTurretControl(controller, controlData);
	EXPECT_FALSE(knightOwnerTask.checkTarget(knightTurret, nonKnightTarget));
	nonKnightTarget->getPlayerObject()->addToDuelList(controller);
	controller->getPlayerObject()->addToDuelList(nonKnightTarget);
	openTurretControl(controller, controlData);
	EXPECT_TRUE(knightOwnerTask.checkTarget(knightTurret, nonKnightTarget));

	// A known Knight controller cannot make an unknown nonzero structure owner
	// safe merely by having the controller's own duel accepted.
	auto knightController = makePolicyPlayer(true, 0x73000D);
	deployPolicyPlayer(knightController);
	auto unknownTurretData = new TurretDataComponent();
	auto unknownTurret = makePolicyDefense(0x73000E, 0x73FFFF,
			unknownTurretData);
	configureOpposingCombat(nonKnightTarget, unknownTurret);
	placeForTurretCheck(unknownTurret, 2.f, 1.f);
	unknownTurretData->setController(knightController);
	nonKnightTarget->getPlayerObject()->addToDuelList(knightController);
	knightController->getPlayerObject()->addToDuelList(nonKnightTarget);
	TurretFireTask unknownOwnerTask(unknownTurret, terminal, true);
	openTurretControl(knightController, controlData);
	EXPECT_FALSE(unknownOwnerTask.checkTarget(unknownTurret, nonKnightTarget));
}

TEST(ZKnightTangiblePvpPolicyTest, ProductionDelayedPolicyRevalidatesCurrentOwnerDuel) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	auto knight = makePolicyPlayer(true, 0x740001);
	auto other = makePolicyPlayer(false, 0x740002);
	deployPolicyPlayer(knight);
	deployPolicyPlayer(other);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(other, 2.f, 1.f);

	const DelayedDamageSource source = captureDelayedDamageSource(knight);
	EXPECT_TRUE(blocksDelayedDamage(other, source.kind, source.controllerID,
			source.protectedKnight));
	knight->getPlayerObject()->addToDuelList(other);
	EXPECT_TRUE(blocksDelayedDamage(other, source.kind, source.controllerID,
			source.protectedKnight));
	other->getPlayerObject()->addToDuelList(knight);
	EXPECT_FALSE(blocksDelayedDamage(other, source.kind, source.controllerID,
			source.protectedKnight));
	EXPECT_FALSE(blocksDelayedDamage(knight, source.kind, source.controllerID,
			source.protectedKnight));

	other->getPlayerObject()->removeFromDuelList(knight);
	EXPECT_TRUE(blocksDelayedDamage(other, source.kind, source.controllerID,
			source.protectedKnight));
	EXPECT_FALSE(blocksDelayedDamage(knight, DelayedSourceKind::ENVIRONMENT, 0, false));
	EXPECT_FALSE(blocksDelayedDamage(knight, DelayedSourceKind::NPC, 0, false));
	EXPECT_TRUE(blocksDelayedDamage(knight, DelayedSourceKind::LEGACY_UNKNOWN, 0, false));

	// A retained object outside the active zone represents a disappearing or
	// logged-out source and cannot be used as a live consent participant.
	knight->setZone(nullptr);
	EXPECT_TRUE(blocksDelayedDamage(other, source.kind, source.controllerID,
			source.protectedKnight));
}

TEST(ZKnightTangiblePvpPolicyTest, ProductionDelayedTicksGateAllFiveFamilies) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	auto knight = makePolicyPlayer(true, 0x741001);
	auto other = makePolicyPlayer(false, 0x741002);
	deployPolicyPlayer(knight);
	deployPolicyPlayer(other);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(other, 2.f, 1.f);

	const uint64 families[] = {CreatureState::BLEEDING, CreatureState::POISONED,
			CreatureState::DISEASED, CreatureState::ONFIRE, CommandEffect::FORCECHOKE};
	for (uint64 type : families)
		EXPECT_FALSE(applyDelayedDamage(other, knight, type)) << type;

	knight->getPlayerObject()->addToDuelList(other);
	other->getPlayerObject()->addToDuelList(knight);
	for (uint64 type : families)
		EXPECT_TRUE(applyDelayedDamage(other, knight, type)) << type;

	other->getPlayerObject()->removeFromDuelList(knight);
	for (uint64 type : families)
		EXPECT_FALSE(applyDelayedDamage(other, knight, type)) << type;
}

TEST(ZKnightTangiblePvpPolicyTest, ForcedModeScheduledDotPreservesLegacyExecution) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("FORCED_OVERT_PVP");
	auto source = makePolicyPlayer(true, 0x741101);
	auto target = makePolicyPlayer(false, 0x741102);
	deployPolicyPlayer(source);
	deployPolicyPlayer(target);
	placeForTurretCheck(source, 1.f, 1.f);
	placeForTurretCheck(target, 2.f, 1.f);

	// No duel is present. Forced mode must use the original locked callback
	// path rather than voluntary participant try-lock/retry policy.
	EXPECT_TRUE(applyDelayedDamage(target, source, CreatureState::BLEEDING));
}

TEST(ZKnightTangiblePvpPolicyTest, VluForceChokeShieldCannotWrapAtOrAboveOneHundred) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("FORCED_OVERT_PVP");
	Reference<AiAgent*> source = new AiAgent();
	source->_setObjectID(0x74F001);
	deployPolicyObject(source, "VluPercentageNpc");
	placeForTurretCheck(source, 1.f, 1.f);
	int index = 0;
	for (int shield : {0, 45, 99, 100, 101, 115, 200, 1000}) {
		auto target = makePolicyPlayer(false, 0x74F010 + index++);
		deployPolicyPlayer(target);
		placeForTurretCheck(target, 2.f, 1.f);
		prepareDelayedDamageTarget(target);
		target->addSkillMod(SkillModManager::BUFF, "force_shield", shield, false);
		DamageOverTime dot(target, source, CommandEffect::FORCECHOKE,
				CreatureAttribute::HEALTH, 200, 60, 5);
		auto completed = std::make_shared<std::atomic<bool>>(false);
		dot.setTestTickCompletionSignal(completed);
		dot.setNextTick(Time((uint32) 0));
		dot.applyDot(target);
		ASSERT_TRUE(waitForTickCompletion(completed)) << shield;
		const uint32 expected = shield >= 100 ? 0 : uint32(200 * (1.f - shield / 100.f));
		EXPECT_EQ(1000 - expected, target->getHAM(CreatureAttribute::HEALTH)) << shield;
		EXPECT_EQ(shield, target->getSkillMod("force_shield"));
	}
}

TEST(ZKnightTangiblePvpPolicyTest, VluDirectForceShieldAndForceCostsRemainNonnegative) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";
	auto target = makePolicyPlayer(false, 0x74F101);
	auto source = makePolicyPlayer(false, 0x74F102);
	deployPolicyPlayer(target);
	deployPolicyPlayer(source);
	placeForTurretCheck(target, 1.f, 1.f);
	placeForTurretCheck(source, 2.f, 1.f);
	class PercentageForceCommand : public ForcePowersQueueCommand {
	public:
		PercentageForceCommand() : ForcePowersQueueCommand("vluPercentageFixture", nullptr) {}
		int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override { return SUCCESS; }
	} attack;
	class PercentageCombatManager : public CombatManager {
	public:
		using CombatManager::getArmorReduction;
	} combat;
	attack.setForceAttack(true);
	CreatureAttackData data("", &attack, target->getObjectID());
	int previous = 0;
	for (int shield : {0, 45, 99, 100, 101, 115, 200, 1000}) {
		target->addSkillMod(SkillModManager::BUFF, "force_shield", shield - previous, false);
		previous = shield;
		const int result = combat.getArmorReduction(source,
			source->getWeapon(), target, 200, CombatManager::HIT_BODY, data);
		EXPECT_EQ(shield >= 100 ? 0 : int(200 * (1.f - shield / 100.f)), result) << shield;
	}
	JediQueueCommand buff("vluPercentageBuffFixture", nullptr);
	buff.setForceCost(100);
	buff.setFrsLightForceCostModifier(-1.f);
	buff.setFrsLightExtraForceCostModifier(-0.01f);
	attack.setForceCost(100);
	attack.setFrsLightForceCostModifier(-1.f);
	source->getPlayerObject()->getFrsData()->setCouncilType(FrsManager::COUNCIL_LIGHT);
	previous = 0;
	for (int manipulation : {0, 25, 99, 100, 101, 200, 1000}) {
		source->addSkillMod(SkillModManager::BUFF, "force_manipulation_light", manipulation - previous, false);
		previous = manipulation;
		EXPECT_GE(buff.getFrsModifiedForceCost(source), 0);
		EXPECT_GE(buff.getEffectiveExtraForceCost(source, target, .3f), 0.f);
		EXPECT_GE(attack.getEffectiveForceCost(source, target), 0);
		EXPECT_EQ(manipulation, source->getSkillMod("force_manipulation_light"));
	}
}

TEST(ZKnightTangiblePvpPolicyTest, ForcedModeMissingOriginalSourceUsesVictimAttribution) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("FORCED_OVERT_PVP");
	auto source = makePolicyPlayer(true, 0x741111);
	auto target = makePolicyPlayer(false, 0x741112);
	deployPolicyPlayer(source);
	deployPolicyPlayer(target);
	placeForTurretCheck(source, 1.f, 1.f);
	placeForTurretCheck(target, 2.f, 1.f);
	prepareDelayedDamageTarget(target);

	DamageOverTime dot(target, source, CreatureState::BLEEDING,
			CreatureAttribute::HEALTH, 25, 60, 5);
	ASSERT_EQ(source->getObjectID(), dot.getResponsiblePlayerID());
	// Preserve captured provenance while making only the original attacker
	// lookup fail, matching a proxy/source object disappearing between ticks.
	dot.setAttackerID(0x7FFFFFFFFFFFF111ULL);
	auto completed = std::make_shared<std::atomic<bool>>(false);
	dot.setTestTickCompletionSignal(completed);
	dot.setNextTick(Time((uint32) 0));
	dot.applyDot(target);

	ASSERT_TRUE(waitForTickCompletion(completed));
	EXPECT_LT(target->getHAM(CreatureAttribute::HEALTH), 1000);
	// The legacy victim fallback is self-attribution, which ThreatMap deliberately
	// ignores. Crediting the captured responsible player would create an entry.
	ASSERT_NE(nullptr, target->getThreatMap());
	EXPECT_EQ(0, target->getThreatMap()->size());
}

TEST(ZKnightTangiblePvpPolicyTest, ScheduledDotRetriesThenRevalidatesRevokedConsent) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	// Keep the held target first in the production lock order so retries do not
	// transiently monopolize the source while this thread revokes consent.
	auto knight = makePolicyPlayer(true, 0x741202);
	auto target = makePolicyPlayer(false, 0x741201);
	deployPolicyPlayer(knight);
	deployPolicyPlayer(target);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(target, 2.f, 1.f);
	knight->getPlayerObject()->addToDuelList(target);
	target->getPlayerObject()->addToDuelList(knight);
	prepareDelayedDamageTarget(target);

	DamageOverTime dot(target, knight, CreatureState::BLEEDING,
			CreatureAttribute::HEALTH, 25, 60, 5);
	auto completed = std::make_shared<std::atomic<bool>>(false);
	dot.setTestTickCompletionSignal(completed);
	dot.setNextTick(Time((uint32) 0));
	KnightPvpPolicy::resetDelayedDamageAttemptsForTests();
	bool retryObserved = false;
	{
		Locker targetLocker(target);
		dot.applyDot(target);
		knight->getPlayerObject()->removeFromDuelList(target);
		target->getPlayerObject()->removeFromDuelList(knight);
		for (int elapsed = 0; elapsed < 2000 && !retryObserved; ++elapsed) {
			retryObserved = KnightPvpPolicy::getDelayedDamageAttemptsForTests() >= 2;
			if (!retryObserved)
				Thread::sleep(1);
		}
		EXPECT_TRUE(retryObserved);
		EXPECT_FALSE(completed->load(std::memory_order_acquire));
	}

	ASSERT_TRUE(waitForTickCompletion(completed));
	EXPECT_EQ(1000, target->getHAM(CreatureAttribute::HEALTH));
	EXPECT_EQ(0, target->getWounds(CreatureAttribute::HEALTH));
	EXPECT_EQ(0, target->getShockWounds());
}

TEST(ZKnightTangiblePvpPolicyTest, PartialContentionReleasesEachAcquiredParticipantOnce) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
	// Production sorts participants by object ID. The worker therefore acquires
	// source first, then encounters the target lock held by this thread.
	auto source = makePolicyPlayer(true, 0x741301);
	auto target = makePolicyPlayer(false, 0x741302);
	deployPolicyPlayer(source);
	deployPolicyPlayer(target);
	placeForTurretCheck(source, 1.f, 1.f);
	placeForTurretCheck(target, 2.f, 1.f);
	const DelayedDamageSource captured = captureDelayedDamageSource(source);

	DelayedDamageExecutionResult result = DelayedDamageExecutionResult::APPLIED;
	std::atomic<bool> mutationRan{false};
	{
		Locker targetLocker(target);
		PolicyEngineThread contender([&]() {
			EXPECT_NE(nullptr, Thread::getCurrentThread());
			result = runAuthorizedDelayedDamage(target, source, captured.kind,
					captured.controllerID, captured.protectedKnight,
					[&]() { mutationRan.store(true, std::memory_order_release); });
		});
		contender.start();
		contender.join();
		EXPECT_EQ(DelayedDamageExecutionResult::CONTENDED, result);
		EXPECT_FALSE(mutationRan.load(std::memory_order_acquire));
		EXPECT_TRUE(target->isLockedByCurrentThread());
	}

	// A duplicate unlock underflows glibc's rwlock state and makes this
	// immediate acquisition fail permanently. Successful acquisition proves
	// the partially acquired source was released exactly once.
	ASSERT_TRUE(source->tryWLock());
	source->unlock();
	ASSERT_TRUE(target->tryWLock());
	target->unlock();
}

TEST(ZKnightTangiblePvpPolicyTest, ProductionDotRefreshPreservesOrReplacesCapturedSource) {
	if (!isolatedObjectLookupFixtureEnabled())
		GTEST_SKIP() << "requires BOSSMAN_KNIGHT_TANGIBLE_PVP_TEST=1 in a dedicated runner";

	auto knight = makePolicyPlayer(true, 0x742001);
	auto other = makePolicyPlayer(false, 0x742002);
	deployPolicyPlayer(knight);
	deployPolicyPlayer(other);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(other, 2.f, 1.f);
	prepareDelayedDamageTarget(other);

	DamageOverTimeList dots;
	const uint64 parentID = 0x742100;
	ASSERT_GT(dots.addDot(other, knight, parentID, 60, CreatureState::BLEEDING,
			CreatureAttribute::HEALTH, 100, -1.f, 0), 0u);
	nlohmann::json retained;
	to_json(retained, dots);
	EXPECT_NE(std::string::npos, retained.dump().find(
			"\"responsiblePlayerID\":" + std::to_string(knight->getObjectID())));

	// A weaker refresh retains the existing DOT and therefore its provenance.
	ASSERT_GT(dots.addDot(other, other, parentID, 60, CreatureState::BLEEDING,
			CreatureAttribute::HEALTH, 50, -1.f, 0), 0u);
	retained.clear();
	to_json(retained, dots);
	EXPECT_NE(std::string::npos, retained.dump().find(
			"\"responsiblePlayerID\":" + std::to_string(knight->getObjectID())));

	// Equal/stronger refreshes replace the DOT and bind the current source.
	ASSERT_GT(dots.addDot(other, other, parentID, 60, CreatureState::BLEEDING,
			CreatureAttribute::HEALTH, 100, -1.f, 0), 0u);
	nlohmann::json replaced;
	to_json(replaced, dots);
	EXPECT_NE(std::string::npos, replaced.dump().find(
			"\"responsiblePlayerID\":" + std::to_string(other->getObjectID())));

	ObjectOutputStream output(1000);
	ASSERT_TRUE(dots.toBinaryStream(&output));
	output.reset();
	ObjectInputStream input;
	output.copy(&input, 0);
	input.reset();
	DamageOverTimeList restored;
	ASSERT_TRUE(restored.parseFromBinaryStream(&input));
	nlohmann::json roundTripped;
	to_json(roundTripped, restored);
	EXPECT_NE(std::string::npos, roundTripped.dump().find(
			"\"responsiblePlayerID\":" + std::to_string(other->getObjectID())));
}

TEST(VluLoginLockTest, IdentityReadCompletesWhileOtherPlayerAndGhostAreLocked) {
	auto source = makePolicyPlayer(false, 0x790001);
	auto target = makePolicyPlayer(false, 0x790002);
	// Legacy recognition without title skills must remain true; ordinary and
	// malformed identities must remain false. No fallback on lock contention.
	for (const String& snapshot : {String("2;C;1;8;0;L;1;0;0;E;0;0"),
			String(""), String("invalid")}) {
		target->getPlayerObject()->setScreenPlayData(
				EarnedFrsState::dataNamespace(), "snapshot", snapshot);
		std::atomic<bool> entered{false}, completed{false};
		bool recognized = false;
		PolicyEngineThread reader([&]() {
			Locker sourceLocker(source);
			entered.store(true, std::memory_order_release);
			recognized = KnightPvpPolicy::isProtectedKnight(target);
			completed.store(true, std::memory_order_release);
		});
		{
			Locker targetLocker(target);
			Locker ghostLocker(target->getPlayerObject(), target);
			reader.start();
			for (int i = 0; i < 2000 && !completed.load(std::memory_order_acquire); ++i)
				Thread::sleep(1);
			EXPECT_TRUE(entered.load(std::memory_order_acquire));
			EXPECT_TRUE(completed.load(std::memory_order_acquire))
					<< "Identity lookup waited for another player's object lock";
		}
		// Release held locks even on the old implementation: regression failure
		// remains bounded instead of leaving the fixture deadlocked forever.
		reader.join();
		EXPECT_EQ(snapshot.beginsWith("2;C"), recognized);
	}
}

TEST(VluLoginLockTest, ReciprocalStatusUpdatesCompleteWithEachPlayerLocked) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	auto first = makePolicyPlayer(false, 0x791001);
	auto second = makePolicyPlayer(false, 0x791002);
	// Persisted evaluated non-members activate the earned-state fallback even
	// if the isolated runner's default progression mode is legacy. This must
	// exercise the same lookup which deadlocked ordinary players on Live.
	for (CreatureObject* player : {first.get(), second.get()})
		player->getPlayerObject()->setScreenPlayData(EarnedFrsState::dataNamespace(),
				"snapshot", "2;C;0;-1;0;N;0;-1;0;E;0;0");
	placeForTurretCheck(first, 1.f, 1.f);
	placeForTurretCheck(second, 2.f, 1.f);
	first->getPlayerObject()->setOnLoadScreen(false);
	second->getPlayerObject()->setOnLoadScreen(false);
	// Isolated tests skip server boot. Initialize the skill/performance tables
	// before the workers contend on players, as they would in a running galaxy.
	first->sendPvpStatusTo(second);
	std::atomic<int> ready{0}, finished{0};
	auto update = [&](CreatureObject* held, CreatureObject* receiver) {
		Locker playerLocker(held);
		ready.fetch_add(1, std::memory_order_release);
		while (ready.load(std::memory_order_acquire) < 2)
			Thread::sleep(1);
		for (int i = 0; i < 100; ++i) {
			held->sendPvpStatusTo(receiver);
			receiver->sendPvpStatusTo(held);
		}
		finished.fetch_add(1, std::memory_order_release);
	};
	PolicyEngineThread a([&]() { update(first, second); });
	PolicyEngineThread b([&]() { update(second, first); });
	a.start();
	b.start();
	a.join();
	b.join();
	EXPECT_EQ(2, finished.load());
}

TEST(VluLoginLockTest, ConcurrentScreenplayReadWriteDeleteAndClearAreWholeSnapshots) {
	auto target = makePolicyPlayer(false, 0x792001);
	PlayerObject* ghost = target->getPlayerObject();
	const String ns = EarnedFrsState::dataNamespace();
	const String valid = "2;C;1;8;0;L;1;0;0;E;0;0";
	const String other = "2;C;0;-1;0;N;0;-1;0;E;0;0";
	std::atomic<bool> start{false};
	PolicyEngineThread writer([&]() {
		while (!start.load(std::memory_order_acquire))
			Thread::sleep(1);
		for (int i = 0; i < 5000; ++i) {
			Locker playerLocker(target);
			Locker ghostLocker(ghost, target);
			ghost->setScreenPlayData(ns, "snapshot", valid);
			ghost->setScreenPlayData(ns, "snapshot", other);
			ghost->deleteScreenPlayData(ns, "snapshot");
			ghost->setScreenPlayData(ns, "snapshot", valid);
			ghost->clearScreenPlayData(ns);
		}
	});
	writer.start();
	start.store(true, std::memory_order_release);
	for (int i = 0; i < 10000; ++i) {
		const String value = ghost->getScreenPlayData(ns, "snapshot");
		EXPECT_TRUE(value.isEmpty() || value == valid || value == other);
		EarnedFrsState::hasLegacyRecognizedIdentity(target);
	}
	writer.join();
}

TEST(VluKnightPvpTest, ConfigurationCannotEnableVoluntaryKnightImmunity) {
	auto knight = makePolicyPlayer(true, 10);
	PlayerObject* ghost = knight->getPlayerObject();
	knight->setFactionStatus(FactionStatus::COVERT);

	{
		ScopedPolicyMode mode("FORCED_OVERT_PVP");
		KnightPvpPolicy::reconcileFactionAndOvert(knight, Factions::FACTIONREBEL);
		EXPECT_EQ(Factions::FACTIONREBEL, knight->getFaction());
		EXPECT_TRUE(knight->getFactionStatus() == FactionStatus::OVERT);
		EXPECT_EQ(String(forcedMigrationMarker()),
				ghost->getScreenPlayData("KnightPvpPolicy", "factionOvertVersion"));
	}

	{
		ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
		KnightPvpPolicy::reconcileFactionAndOvert(knight, Factions::FACTIONIMPERIAL);
		EXPECT_EQ(Factions::FACTIONIMPERIAL, knight->getFaction());
		EXPECT_TRUE(knight->getFactionStatus() == FactionStatus::OVERT);
		EXPECT_EQ(String(forcedMigrationMarker()),
				ghost->getScreenPlayData("KnightPvpPolicy", "factionOvertVersion"));

		knight->setFactionStatus(FactionStatus::OVERT);
		KnightPvpPolicy::reconcileFactionAndOvert(knight, Factions::FACTIONIMPERIAL);
		EXPECT_TRUE(knight->getFactionStatus() == FactionStatus::OVERT);
	}

	{
		ScopedPolicyMode mode("FORCED_OVERT_PVP");
		KnightPvpPolicy::reconcileFactionAndOvert(knight, Factions::FACTIONIMPERIAL);
		EXPECT_TRUE(knight->getFactionStatus() == FactionStatus::OVERT);
		EXPECT_EQ(String(forcedMigrationMarker()),
				ghost->getScreenPlayData("KnightPvpPolicy", "factionOvertVersion"));
	}

	{
		ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE");
		KnightPvpPolicy::reconcileFactionAndOvert(knight, Factions::FACTIONIMPERIAL);
		EXPECT_TRUE(knight->getFactionStatus() == FactionStatus::OVERT);
		EXPECT_EQ(String(forcedMigrationMarker()),
				ghost->getScreenPlayData("KnightPvpPolicy", "factionOvertVersion"));
	}
}

TEST(VluKnightPvpTest, UnarmedKnightIsAttackableAcrossFactionAndStatusMatrix) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	ScopedPolicyMode mode("VOLUNTARY_OVERT_PVE"); // ignored on Vlu
	auto knight = makePolicyPlayer(true, 0x780001);
	auto other = makePolicyPlayer(false, 0x780002);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(other, 2.f, 1.f);
	knight->getPlayerObject()->setOnLoadScreen(false);
	other->getPlayerObject()->setOnLoadScreen(false);
	ASSERT_FALSE(knight->getWeapon()->isJediWeapon());
	ASSERT_FALSE(knight->getPlayerObject()->hasJediTef());
	for (uint32 targetFaction : {Factions::FACTIONREBEL, Factions::FACTIONIMPERIAL}) {
		configureVluTestFaction(knight, targetFaction, FactionStatus::OVERT);
		for (uint32 attackerFaction : {uint32(0), uint32(Factions::FACTIONREBEL), uint32(Factions::FACTIONIMPERIAL)}) {
			for (uint32 status : {FactionStatus::ONLEAVE, FactionStatus::COVERT, FactionStatus::OVERT}) {
				configureVluTestFaction(other, attackerFaction, status);
				EXPECT_TRUE(knight->isAttackableBy(other));
			}
		}
	}
}

TEST(VluKnightPvpTest, PermanentTargetPermissionDoesNotBlockExistingAlliedHealing) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	auto knight = makePolicyPlayer(true, 0x781001);
	auto healer = makePolicyPlayer(false, 0x781002);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(healer, 2.f, 1.f);
	knight->getPlayerObject()->setOnLoadScreen(false);
	healer->getPlayerObject()->setOnLoadScreen(false);
	configureVluTestFaction(knight, Factions::FACTIONREBEL, FactionStatus::OVERT);
	configureVluTestFaction(healer, Factions::FACTIONREBEL, FactionStatus::OVERT);
	EXPECT_TRUE(knight->isAttackableBy(healer));
	EXPECT_FALSE(knight->isAttackableBy(healer, false, false));
	EXPECT_TRUE(knight->isHealableBy(healer));
	EXPECT_FALSE(healer->isAttackableBy(knight));
}

TEST(VluKnightPvpTest, LoadingAndDifferentZoneAreNotBypassed) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	auto knight = makePolicyPlayer(true, 0x782001);
	auto other = makePolicyPlayer(false, 0x782002);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(other, 2.f, 1.f);
	knight->getPlayerObject()->setOnLoadScreen(true);
	EXPECT_FALSE(knight->isAttackableBy(other));
	knight->getPlayerObject()->setOnLoadScreen(false);
	other->setZone(nullptr);
	EXPECT_FALSE(knight->isAttackableBy(other));
	EXPECT_FALSE(knight->isAttackableBy(knight));
}

TEST(VluKnightPvpTest, SameGroupKnightBlocksAttacksAndRetaliationWithoutLosingAlliedHealing) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	auto knight = makePolicyPlayer(true, 0x783001);
	auto other = makePolicyPlayer(false, 0x783002);
	Reference<GroupObject*> sharedGroup = new GroupObject();
	sharedGroup->_setObjectID(0x783003);
	retainedScenes().push_back(static_cast<SceneObject*>(sharedGroup.get()));
	static_cast<PolicyPlayer*>(knight.get())->setFixtureGroup(sharedGroup);
	static_cast<PolicyPlayer*>(other.get())->setFixtureGroup(sharedGroup);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(other, 2.f, 1.f);
	configureVluTestFaction(knight, Factions::FACTIONREBEL, FactionStatus::OVERT);
	configureVluTestFaction(other, Factions::FACTIONREBEL, FactionStatus::COVERT);
	knight->getPlayerObject()->setOnLoadScreen(false);
	other->getPlayerObject()->setOnLoadScreen(false);
	EXPECT_EQ(knight->getGroupID(), other->getGroupID());
	EXPECT_FALSE(knight->isAttackableBy(other));
	EXPECT_FALSE(knight->isAggressiveTo(other));
	EXPECT_TRUE(knight->isHealableBy(other));
	EXPECT_FALSE(other->isAttackableBy(knight));
	// A combat TEF earned before joining does not override current friendship.
	other->getPlayerObject()->setParent(other, false);
	other->getPlayerObject()->updateLastJediPvpCombatActionTimestamp();
	ASSERT_TRUE(other->getPlayerObject()->hasJediTef());
	EXPECT_FALSE(other->isAttackableBy(knight));
	static_cast<PolicyPlayer*>(other.get())->setFixtureGroup(nullptr);
	EXPECT_TRUE(knight->isAttackableBy(other));
	EXPECT_TRUE(other->isAttackableBy(knight));
}

TEST(VluKnightPvpTest, FriendlyIdentityRejectsOnlyMatchingNonzeroAccountOrGroup) {
	EXPECT_TRUE(blocksFriendlyPlayers(7, 7, 0, 0));
	EXPECT_TRUE(blocksFriendlyPlayers(7, 8, 55, 55));
	EXPECT_FALSE(blocksFriendlyPlayers(0, 0, 0, 0));
	EXPECT_FALSE(blocksFriendlyPlayers(7, 8, 55, 56));
	EXPECT_FALSE(blocksFriendlyPlayers(0, 8, 0, 55));
}

TEST(VluKnightPvpTest, SameAccountRequiresMutualDuelAndRestoresProtectionOnEnd) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	auto knight = makePolicyPlayer(true, 0x784001);
	auto other = makePolicyPlayer(false, 0x784002);
	placeForTurretCheck(knight, 1.f, 1.f);
	placeForTurretCheck(other, 2.f, 1.f);
	knight->getPlayerObject()->setOnLoadScreen(false);
	other->getPlayerObject()->setOnLoadScreen(false);
	knight->getPlayerObject()->setAccountID(784);
	other->getPlayerObject()->setAccountID(784);
	configureVluTestFaction(knight, Factions::FACTIONREBEL, FactionStatus::OVERT);
	configureVluTestFaction(other, Factions::FACTIONIMPERIAL, FactionStatus::OVERT);
	EXPECT_FALSE(knight->isAttackableBy(other));
	EXPECT_FALSE(other->isAttackableBy(knight));
	knight->getPlayerObject()->addToDuelList(other);
	EXPECT_FALSE(knight->isAttackableBy(other));
	EXPECT_FALSE(other->isAttackableBy(knight));
	other->getPlayerObject()->addToDuelList(knight);
	EXPECT_TRUE(knight->isAttackableBy(other));
	EXPECT_TRUE(other->isAttackableBy(knight));
	EXPECT_TRUE(knight->isAggressiveTo(other));
	EXPECT_TRUE(other->isAggressiveTo(knight));
	other->getPlayerObject()->removeFromDuelList(knight);
	EXPECT_FALSE(knight->isAttackableBy(other));
	EXPECT_FALSE(other->isAttackableBy(knight));
	knight->getPlayerObject()->removeFromDuelList(other);
	other->getPlayerObject()->setAccountID(785);
	EXPECT_TRUE(knight->isAttackableBy(other));
}

TEST(VluKnightPvpTest, GroupDuelsRequireBothPlayersAndExcludeBystanders) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	for (bool jedi : {false, true}) {
		auto first = makePolicyPlayer(jedi, jedi ? 0x787001 : 0x787011);
		auto second = makePolicyPlayer(jedi, jedi ? 0x787002 : 0x787012);
		auto third = makePolicyPlayer(false, jedi ? 0x787003 : 0x787013);
		Reference<GroupObject*> group = new GroupObject();
		group->_setObjectID(jedi ? 0x787004 : 0x787014);
		retainedScenes().push_back(static_cast<SceneObject*>(group.get()));
		for (auto player : {first, second, third}) {
			static_cast<PolicyPlayer*>(player.get())->setFixtureGroup(group);
			placeForTurretCheck(player, 1.f, 1.f);
			player->getPlayerObject()->setOnLoadScreen(false);
			configureVluTestFaction(player, Factions::FACTIONREBEL, FactionStatus::OVERT);
		}
		EXPECT_FALSE(first->isAttackableBy(second));
		{
			Locker firstLocker(first);
			CombatManager::instance()->requestDuel(first, second);
		}
		EXPECT_FALSE(first->isAttackableBy(second));
		EXPECT_FALSE(second->isAttackableBy(first));
		{
			Locker secondLocker(second);
			CombatManager::instance()->requestDuel(second, first);
		}
		EXPECT_TRUE(first->isAttackableBy(second));
		EXPECT_TRUE(second->isAttackableBy(first));
		EXPECT_FALSE(first->isAttackableBy(third));
		EXPECT_FALSE(third->isAttackableBy(first));
		{
			Locker secondLocker(second);
			CombatManager::instance()->requestEndDuel(second, first);
		}
		EXPECT_FALSE(first->isAttackableBy(second));
		EXPECT_FALSE(second->isAttackableBy(first));
		EXPECT_FALSE(first->isAttackableBy(first));
	}
}

TEST(VluKnightPvpTest, AllPetTypesRespectOwnerGroupAndCannotAcquireFriendlyDefenders) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	auto owner = makePolicyPlayer(false, 0x785001);
	auto target = makePolicyPlayer(true, 0x785002);
	auto nonKnight = makePolicyPlayer(false, 0x785004);
	placeForTurretCheck(owner, 1.f, 1.f);
	placeForTurretCheck(target, 2.f, 1.f);
	placeForTurretCheck(nonKnight, 3.f, 1.f);
	owner->getPlayerObject()->setOnLoadScreen(false);
	target->getPlayerObject()->setOnLoadScreen(false);
	nonKnight->getPlayerObject()->setOnLoadScreen(false);
	owner->getPlayerObject()->setAccountID(785);
	target->getPlayerObject()->setAccountID(786);
	Reference<GroupObject*> group = new GroupObject();
	group->_setObjectID(0x785003);
	retainedScenes().push_back(static_cast<SceneObject*>(group.get()));
	static_cast<PolicyPlayer*>(owner.get())->setFixtureGroup(group);
	static_cast<PolicyPlayer*>(target.get())->setFixtureGroup(group);
	static_cast<PolicyPlayer*>(nonKnight.get())->setFixtureGroup(group);
	for (int type : {PetManager::CREATUREPET, PetManager::DROIDPET, PetManager::FACTIONPET}) {
		Reference<AiAgent*> pet = new AiAgent();
		Reference<PetControlDevice*> control = new PetControlDevice();
		pet->initializeContainerObjectsMap();
		control->initializeContainerObjectsMap();
		control->setPetType(type);
		pet->setControlDevice(control);
		pet->setCreatureLink(owner, false);
		pet->_setObjectID(0x785100 + type);
		placeForTurretCheck(pet, 1.f, 2.f);
		retainedScenes().push_back(static_cast<SceneObject*>(pet.get()));
		retainedScenes().push_back(static_cast<SceneObject*>(control.get()));
		ASSERT_TRUE(pet->isPet());
		EXPECT_TRUE(KnightPvpPolicy::blocksAttack(target, pet));
		EXPECT_FALSE(target->isAttackableBy(pet));
		EXPECT_FALSE(nonKnight->isAttackableBy(pet));
		pet->setDefender(target);
		pet->addDefender(target);
		EXPECT_FALSE(pet->hasDefender(target));
		EXPECT_NE(target.get(), pet->getFollowObject().get().get());
		static_cast<PolicyPlayer*>(target.get())->setFixtureGroup(nullptr);
		EXPECT_FALSE(KnightPvpPolicy::blocksAttack(target, pet));
		EXPECT_TRUE(target->isAttackableBy(pet));
		target->getPlayerObject()->setAccountID(785);
		EXPECT_FALSE(target->isAttackableBy(pet));
		target->getPlayerObject()->setAccountID(786);
		static_cast<PolicyPlayer*>(target.get())->setFixtureGroup(group);
	}
}

TEST(VluKnightPvpTest, GroupJoinBlocksScheduledPlayerAndPetDamageButNotEnvironment) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated VLU_KNIGHT_PVP_TEST runner";
	auto target = makePolicyPlayer(true, 0x786001);
	auto source = makePolicyPlayer(false, 0x786002);
	deployPolicyPlayer(target);deployPolicyPlayer(source);
	placeForTurretCheck(target, 1.f, 1.f);placeForTurretCheck(source, 2.f, 1.f);
	auto captured = captureDelayedDamageSource(source);
	int mutations = 0;
	EXPECT_EQ(DelayedDamageExecutionResult::APPLIED, runAuthorizedDelayedDamage(
			target, source, captured.kind, captured.controllerID, captured.protectedKnight, [&] { ++mutations; }));
	Reference<GroupObject*> group = new GroupObject();group->_setObjectID(0x786003);
	retainedScenes().push_back(static_cast<SceneObject*>(group.get()));
	static_cast<PolicyPlayer*>(target.get())->setFixtureGroup(group);
	static_cast<PolicyPlayer*>(source.get())->setFixtureGroup(group);
	EXPECT_EQ(DelayedDamageExecutionResult::BLOCKED, runAuthorizedDelayedDamage(
			target, source, captured.kind, captured.controllerID, captured.protectedKnight, [&] { ++mutations; }));
	EXPECT_EQ(1, mutations);
	source->getPlayerObject()->addToDuelList(target);
	EXPECT_EQ(DelayedDamageExecutionResult::BLOCKED, runAuthorizedDelayedDamage(
			target, source, captured.kind, captured.controllerID, captured.protectedKnight, [&] { ++mutations; }));
	target->getPlayerObject()->addToDuelList(source);
	EXPECT_EQ(DelayedDamageExecutionResult::APPLIED, runAuthorizedDelayedDamage(
			target, source, captured.kind, captured.controllerID, captured.protectedKnight, [&] { ++mutations; }));
	target->getPlayerObject()->removeFromDuelList(source);
	EXPECT_EQ(DelayedDamageExecutionResult::BLOCKED, runAuthorizedDelayedDamage(
			target, source, captured.kind, captured.controllerID, captured.protectedKnight, [&] { ++mutations; }));
	source->getPlayerObject()->removeFromDuelList(target);
	EXPECT_EQ(2, mutations);
	Reference<AiAgent*> pet = new AiAgent();
	Reference<PetControlDevice*> control = new PetControlDevice();
	pet->initializeContainerObjectsMap();control->initializeContainerObjectsMap();
	control->setPetType(PetManager::CREATUREPET);
	pet->setControlDevice(control);pet->setCreatureLink(source, false);
	pet->_setObjectID(0x786004);
	retainedScenes().push_back(static_cast<SceneObject*>(pet.get()));
	retainedScenes().push_back(static_cast<SceneObject*>(control.get()));
	const auto petCaptured = captureDelayedDamageSource(pet);
	ASSERT_EQ(DelayedSourceKind::PLAYER_CONTROLLED, petCaptured.kind);
	ASSERT_EQ(source->getObjectID(), petCaptured.controllerID);
	EXPECT_EQ(DelayedDamageExecutionResult::BLOCKED, runAuthorizedDelayedDamage(
			target, pet, petCaptured.kind, petCaptured.controllerID, petCaptured.protectedKnight, [&] { ++mutations; }));
	EXPECT_EQ(2, mutations);
	EXPECT_EQ(DelayedDamageExecutionResult::APPLIED, runAuthorizedDelayedDamage(
			target, target, DelayedSourceKind::ENVIRONMENT, 0, false, [&] { ++mutations; }));
	EXPECT_EQ(3, mutations);
	static_cast<PolicyPlayer*>(source.get())->setFixtureGroup(nullptr);
	EXPECT_EQ(DelayedDamageExecutionResult::APPLIED, runAuthorizedDelayedDamage(
			target, source, captured.kind, captured.controllerID, captured.protectedKnight, [&] { ++mutations; }));
}

TEST(VluStrongholdIntegration, NativeEnrollmentIsolationPetsAndGenerationRevocation) {
	if (std::getenv("VLU_KNIGHT_PVP_TEST") == nullptr)
		GTEST_SKIP() << "requires isolated synthetic object runner";
	auto bs=makePolicyPlayer(false,0x790101,true);
	auto ally=makePolicyPlayer(false,0x790102,true);
	auto dw=makePolicyPlayer(false,0x790103,true);
	auto outsider=makePolicyPlayer(false,0x790104,true);
	configureVluTestFaction(bs,Factions::FACTIONREBEL,FactionStatus::COVERT);
	configureVluTestFaction(dw,Factions::FACTIONIMPERIAL,FactionStatus::COVERT);
	for(auto player:{bs,ally,dw,outsider}) {
		player->setPvpStatusBitmask(CreatureFlag::PLAYER);
		player->getPlayerObject()->setParent(player,false);
		deployPolicyPlayer(player);placeForTurretCheck(player,1.f,1.f);
		player->setZoneProcessServer(policyWorld().processServer);
		player->getPlayerObject()->setOnLoadScreen(false);
	}
	bs->getPlayerObject()->setScreenPlayData("VluFactionMembership","black_sun","1");
	ally->getPlayerObject()->setScreenPlayData("VluFactionMembership","black_sun","1");
	dw->getPlayerObject()->setScreenPlayData("VluFactionMembership","death_watch","1");
	Reference<TangibleObject*> anchor=new PolicyTangible(nullptr);
	anchor->_setObjectID(0x790200);anchor->setServerObjectCRC(STRING_HASHCODE("object/tangible/furniture/all/vlu_underworld_stronghold.iff"));
	deployPolicyObject(anchor,"VluStrongholdFixture");
	anchor->setZoneProcessServer(policyWorld().processServer);placeForTurretCheck(anchor,0.f,0.f);
	const auto faction=bs->getFaction();const auto status=bs->getFactionStatus();
	const std::string roster=std::to_string(bs->getObjectID())+"=1,"+
		std::to_string(ally->getObjectID())+"=1,"+std::to_string(dw->getObjectID())+"=2";
	const std::string anchorID=std::to_string(anchor->getObjectID());
	auto lua=[&](const std::string& source) {
		auto state=luaL_newstate();luaL_openlibs(state);
		lua_pushlightuserdata(state,anchor.get());lua_setglobal(state,"anchor");
		lua_pushlightuserdata(state,bs.get());lua_setglobal(state,"actor");
		lua_pushcfunction(state,VluStronghold::canEnroll);lua_setglobal(state,"canEnroll");
		lua_pushcfunction(state,VluStronghold::sync);lua_setglobal(state,"sync");
		lua_pushcfunction(state,VluStronghold::close);lua_setglobal(state,"close");
		lua_pushcfunction(state,VluStronghold::presence);lua_setglobal(state,"presence");
		const int result=luaL_dostring(state,source.c_str());
		if(result)std::cerr<<lua_tostring(state,-1)<<std::endl;
		lua_close(state);return result==0;
	};
	ASSERT_TRUE(lua("assert(not sync()); assert(not sync({},'test:1',false,'')); assert(not close({},'test:1')); assert(presence({},'test:1')==nil)"));
	ASSERT_TRUE(lua("assert(canEnroll(anchor,actor,1)); assert(not canEnroll(anchor,actor,2)); assert(not canEnroll(anchor,actor,1.5))"));
	ASSERT_TRUE(lua("assert(sync(anchor,'test:1',false,'"+roster+"'))"));
	EXPECT_EQ(VluStronghold::Access::PASS,VluStronghold::interaction(bs,dw));
	ASSERT_TRUE(lua("assert(sync(anchor,'test:1',true,'"+roster+"')); assert(type(presence(anchor,'test:1'))=='string')"));
	EXPECT_TRUE(bs->isAttackableBy(dw));
	EXPECT_TRUE(dw->isAttackableBy(bs));
	bool gcw=false,bounty=false,jedi=false;
	CombatManager::instance()->checkForTefs(bs,dw,&gcw,&bounty,&jedi);
	EXPECT_FALSE(gcw);EXPECT_FALSE(bounty);EXPECT_FALSE(jedi);
	gcw=true;
	CombatManager::instance()->checkForTefs(bs,dw,&gcw,&bounty,&jedi);
	EXPECT_TRUE(gcw); // Never clear an already-earned global combat flag.
	EXPECT_FALSE(bs->isAttackableBy(ally));
	EXPECT_FALSE(bs->isAttackableBy(outsider));
	EXPECT_FALSE(outsider->isAttackableBy(bs));
	EXPECT_TRUE(bs->isHealableBy(ally));
	EXPECT_FALSE(bs->isHealableBy(dw));
	EXPECT_FALSE(bs->isHealableBy(outsider));
	EXPECT_TRUE(VluStronghold::travelLocked(bs->getObjectID()));
	EXPECT_TRUE(bs->getPlayerObject()->hasPvpTef());
	ASSERT_TRUE(lua("assert(not canEnroll(anchor,actor,1))"));
	dw->getPlayerObject()->setOnLoadScreen(true);
	EXPECT_FALSE(bs->isAttackableBy(dw));
	dw->getPlayerObject()->setOnLoadScreen(false);
	dw->getPlayerObject()->setScreenPlayData("VluFactionMembership","death_watch","0");
	EXPECT_FALSE(bs->isAttackableBy(dw));
	dw->getPlayerObject()->setScreenPlayData("VluFactionMembership","death_watch","1");
	placeForTurretCheck(dw,170.f,0.f);
	EXPECT_FALSE(bs->isAttackableBy(dw));
	placeForTurretCheck(dw,1.f,1.f);
	Reference<AiAgent*> pet=new AiAgent();Reference<PetControlDevice*> device=new PetControlDevice();
	pet->initializeContainerObjectsMap();device->initializeContainerObjectsMap();
	device->setPetType(PetManager::CREATUREPET);pet->setControlDevice(device);pet->setCreatureLink(dw,false);
	pet->setPvpStatusBitmask(CreatureFlag::ATTACKABLE);
	pet->_setObjectID(0x790301);placeForTurretCheck(pet,2.f,1.f);
	retainedScenes().push_back(static_cast<SceneObject*>(pet.get()));
	retainedScenes().push_back(static_cast<SceneObject*>(device.get()));
	EXPECT_TRUE(bs->isAttackableBy(pet));
	EXPECT_FALSE(dw->isAttackableBy(pet));
	const String origin=VluStronghold::generation(bs,dw);
	EXPECT_EQ(String("test:1"),origin);
	DamageOverTime persisted(bs,dw,CreatureState::BLEEDING,CreatureAttribute::HEALTH,25,60);
	ObjectOutputStream serialized(500);
	ASSERT_TRUE(persisted.toBinaryStream(&serialized));
	serialized.reset();ObjectInputStream input;serialized.copy(&input,0);input.reset();
	DamageOverTime restored;
	ASSERT_TRUE(restored.parseFromBinaryStream(&input));
	DamageOverTime copied(restored),assigned;assigned=restored;
	for(const auto* dot:{&persisted,&restored,&copied,&assigned}) {
		nlohmann::json fields;to_json(fields,*dot);
		EXPECT_EQ(std::string("test:1"),fields["underworldGeneration"].get<std::string>());
	}
	ASSERT_TRUE(lua("assert(not close('"+anchorID+"','wrong'))"));
	std::atomic<bool> closed{false}, closePassed{false};
	auto inFlight=std::make_unique<VluStronghold::DamageLease>(bs,dw,origin);
	EXPECT_TRUE(inFlight->allowed());
	EXPECT_TRUE(inFlight->scoped());
	PolicyEngineThread closer([&] {
		closePassed.store(lua("assert(close('"+anchorID+"','test:1'))"));
		closed.store(true);
	});
	closer.start();
	// Close revokes admission before draining the existing hit. Reads and a
	// rejected second hit must not block behind the first mutation's lease.
	for(int i=0;i<1000 && !VluStronghold::generation(bs,dw).isEmpty();++i)Thread::sleep(1);
	EXPECT_TRUE(VluStronghold::generation(bs,dw).isEmpty());
	EXPECT_FALSE(closed.load());
	EXPECT_TRUE(inFlight->scoped()); // Closing cannot turn this hit into global combat.
	{ VluStronghold::DamageLease rejected(bs,dw,origin);EXPECT_FALSE(rejected.allowed()); }
	inFlight.reset();closer.join();
	EXPECT_TRUE(closed.load());EXPECT_TRUE(closePassed.load());
	{ VluStronghold::DamageLease lease(bs,dw,origin);EXPECT_FALSE(lease.allowed()); }
	ASSERT_TRUE(lua("assert(not sync(anchor,'test:1',true,'"+roster+"')); assert(close('"+anchorID+"','test:1'))"));
	EXPECT_EQ(VluStronghold::Access::PASS,VluStronghold::interaction(bs,dw));
	EXPECT_EQ(faction,bs->getFaction());EXPECT_EQ(status,bs->getFactionStatus());
	gcw=false;
	CombatManager::instance()->checkForTefs(bs,dw,&gcw,&bounty,&jedi);
	EXPECT_TRUE(gcw); // Ordinary opposing-faction combat still uses normal rules.
}

TEST(VluKnightPvpTest, CovertSupportUsesTheAlliedFactionFlag) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST"))
		GTEST_SKIP();
	class SupportCommand : public QueueCommand {
	public:
		SupportCommand() : QueueCommand("heal", nullptr) {}
		int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override { return SUCCESS; }
	} support;
	auto medic = makePolicyPlayer(false, 0x798001);
	auto ally = makePolicyPlayer(false, 0x798002);
	auto imperial = makePolicyPlayer(false, 0x798003);
	for (auto player : {medic, ally, imperial}) {
		player->getPlayerObject()->setParent(player, false);
		player->getPlayerObject()->setOnLoadScreen(false);
	}
	configureVluTestFaction(medic, Factions::FACTIONREBEL, FactionStatus::COVERT);
	configureVluTestFaction(ally, Factions::FACTIONREBEL, FactionStatus::COVERT);
	configureVluTestFaction(imperial, Factions::FACTIONIMPERIAL, FactionStatus::OVERT);
	ally->getPlayerObject()->updateLastBhPvpCombatActionTimestamp();
	support.checkForTef(medic, ally);
	EXPECT_FALSE(medic->getPlayerObject()->hasPvpTef());
	EXPECT_FALSE(imperial->isHealableBy(medic));
	support.checkForTef(medic, imperial);
	EXPECT_FALSE(medic->getPlayerObject()->hasPvpTef());
	configureVluTestFaction(ally, Factions::FACTIONREBEL, FactionStatus::OVERT);
	EXPECT_TRUE(ally->isHealableBy(medic));
	support.checkForTef(medic, ally);
	EXPECT_FALSE(medic->getPlayerObject()->getLastGcwPvpCombatActionTimestamp().isPast());
	EXPECT_TRUE(medic->isAttackableBy(imperial));
	EXPECT_FALSE(medic->isAttackableBy(ally));
}

TEST(VluKnightPvpTest, NeutralPerformanceExceptionRequiresAnOvertFactionPatron) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST"))
		GTEST_SKIP();
	const auto performance = ClassicFactionPvp::AidType::PerformanceBuff;
	auto performer = makePolicyPlayer(false, 0x79E001);
	auto patron = makePolicyPlayer(false, 0x79E002);
	performer->getPlayerObject()->setParent(performer, false);
	patron->getPlayerObject()->setParent(patron, false);
	configureVluTestFaction(patron, Factions::FACTIONREBEL, FactionStatus::COVERT);
	EXPECT_TRUE(ClassicFactionPvp::allowsAid(performer, patron, performance));
	ClassicFactionPvp::apply(performer, patron, performance);
	EXPECT_FALSE(performer->getPlayerObject()->hasPvpTef());
	patron->getPlayerObject()->updateLastGcwPvpCombatActionTimestamp();
	EXPECT_FALSE(ClassicFactionPvp::allowsAid(performer, patron, performance));
	configureVluTestFaction(patron, Factions::FACTIONREBEL, FactionStatus::OVERT);
	EXPECT_FALSE(ClassicFactionPvp::allowsAid(performer, patron));
	EXPECT_TRUE(ClassicFactionPvp::allowsAid(performer, patron, performance));
	performer->getPlayerObject()->addToDuelList(patron);
	patron->getPlayerObject()->addToDuelList(performer);
	ClassicFactionPvp::apply(performer, patron, performance);
	EXPECT_FALSE(performer->getPlayerObject()->hasPvpTef());
	configureVluTestFaction(performer, Factions::FACTIONIMPERIAL, FactionStatus::OVERT);
	EXPECT_FALSE(ClassicFactionPvp::allowsAid(performer, patron, performance));
	configureVluTestFaction(performer, Factions::FACTIONREBEL, FactionStatus::ONLEAVE);
	EXPECT_FALSE(ClassicFactionPvp::allowsAid(performer, patron, performance));
}

TEST(VluEntertainerBuffTest, NeutralDanceAndMusicBuffOvertPatronsAndFlagOnlyThePerformer) {
	// Run in a dedicated scratch process with its own buff database.
	if (!std::getenv("VLU_ENTERTAINER_BUFF_TEST"))
		GTEST_SKIP();
	Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
	engine::db::DatabaseManager::CONVERT_DATABASES = false;
	auto manager = new ObjectManager(false);
	ObjectManager::setSingletonInstance(manager);
	auto broker = DistributedObjectBroker::instance();
	broker->*privateMember(BrokerNamingDirectoryMember{}) = new NamingDirectoryService();
	broker->setCustomObjectManager(manager);
	Reference<ZoneServer*> zone = new ZoneServer(ConfigManager::instance());
	Reference<ZoneProcessServer*> process = new ZoneProcessServer(zone);
	auto zoneImpl = static_cast<ZoneServerImplementation*>(zone->_getImplementation());
	zoneImpl->*privateMember(FixturePlayerManagerMember{}) = new BadgeFixtureManager();
	auto badges = BadgeList::instance();
	if (!badges->get(155))
		badges->add(new Badge(155, "vlu_played_both_sides", 2, 0, Badge::CONTENT));
	const int styles[] = {PerformanceType::DANCE, PerformanceType::MUSIC};
	const uint32 factions[] = {Factions::FACTIONIMPERIAL, Factions::FACTIONREBEL};
	Reference<CreatureObject*> performers[2], patrons[2];
	Reference<EntertainingSession*> sessions[2];
	Reference<GroupObject*> group = new GroupObject();
	group->_setObjectID(0x79F030);
	for (int i = 0; i < 2; ++i) {
		performers[i] = makePolicyPlayer(false, 0x79F010 + i);
		patrons[i] = makePolicyPlayer(false, 0x79F020 + i);
		auto performer = performers[i];
		auto patron = patrons[i];
		auto ghostImpl = static_cast<SceneObjectImplementation*>(performer->getPlayerObject()->_getImplementation());
		ghostImpl->*privateMember(FixtureProcessMember{}) = process;
		performer->getPlayerObject()->setParent(performer, false);
		performer->getPlayerObject()->setOnLoadScreen(false);
		configureVluTestFaction(patron, factions[i], FactionStatus::OVERT);
		prepareDelayedDamageTarget(patron);
		if (i == 0) {
			static_cast<PolicyPlayer*>(performer.get())->setFixtureGroup(group);
			static_cast<PolicyPlayer*>(patron.get())->setFixtureGroup(group);
		} else {
			performer->getPlayerObject()->setPerformanceBuffTarget(patron->getObjectID());
		}
		performer->addSkillMod(SkillModManager::BUFF, "private_buff_mind", 1, false);
		performer->addSkillMod(SkillModManager::BUFF, i == 0 ? "healing_dance_mind" : "healing_music_mind", 100, false);
		sessions[i] = new EntertainingSession(performer);
		if (i == 0)
			sessions[i]->addWatcher(patron);
		else
			sessions[i]->addListener(patron);
		sessions[i]->activateEntertainerBuff(patron, styles[i]);
		EXPECT_FALSE(performer->getPlayerObject()->hasPvpTef());
		EXPECT_EQ(1000, patron->getMaxHAM(CreatureAttribute::MIND));
	}
	sessions[0]->addWatcher(patrons[1]);
	sessions[1]->addListener(patrons[0]);
	Thread::sleep(60050);
	for (int i = 0; i < 2; ++i) {
		auto performer = performers[i];
		auto patron = patrons[i];
		sessions[i]->addToDenyServiceList(patron);
		sessions[i]->activateEntertainerBuff(patron, styles[i]);
		EXPECT_FALSE(performer->getPlayerObject()->hasPvpTef());
		EXPECT_EQ(1000, patron->getMaxHAM(CreatureAttribute::MIND));
		sessions[i]->removeFromDenyServiceList(patron);
		sessions[i]->activateEntertainerBuff(patron, styles[i]);
		for (int attribute : {CreatureAttribute::MIND, CreatureAttribute::FOCUS, CreatureAttribute::WILLPOWER})
			EXPECT_EQ(21000, patron->getMaxHAM(attribute));
		auto remaining = -performer->getPlayerObject()->getLastGcwPvpCombatActionTimestamp().miliDifference();
		EXPECT_GT(remaining, FactionManager::TEFTIMER - 5000);
		EXPECT_LE(remaining, static_cast<int>(FactionManager::TEFTIMER));
		EXPECT_TRUE(performer->isAttackableBy(patrons[1 - i]));
		EXPECT_EQ(i != 0, performer->isAttackableBy(patron));
		EXPECT_EQ(0u, performer->getFaction());
		EXPECT_FALSE(patron->getPlayerObject()->hasPvpTef());
	}
	for (int i = 0; i < 2; ++i) {
		auto ghost = performers[i]->getPlayerObject();
		EXPECT_FALSE(ghost->hasBadge(155));
		ghost->setPerformanceBuffTarget(patrons[1-i]->getObjectID());
		sessions[i]->activateEntertainerBuff(patrons[1-i], styles[i]);
		EXPECT_TRUE(ghost->hasBadge(155));
		EXPECT_FALSE(patrons[i]->getPlayerObject()->hasBadge(155));
	}
}

TEST(VluKnightPvpTest, CrossFactionDuelDoesNotCreateAGalaxyWideFactionFlag) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST"))
		GTEST_SKIP();
	auto rebel = makePolicyPlayer(false, 0x799001);
	auto imperial = makePolicyPlayer(false, 0x799002);
	configureVluTestFaction(rebel, Factions::FACTIONREBEL, FactionStatus::OVERT);
	configureVluTestFaction(imperial, Factions::FACTIONIMPERIAL, FactionStatus::OVERT);
	rebel->getPlayerObject()->addToDuelList(imperial);
	imperial->getPlayerObject()->addToDuelList(rebel);
	bool gcw = false, bounty = false, jedi = false;
	CombatManager::instance()->checkForTefs(rebel, imperial, &gcw, &bounty, &jedi);
	EXPECT_FALSE(gcw);
	EXPECT_FALSE(bounty);
	EXPECT_FALSE(jedi);
}

TEST(VluKnightPvpTest, SaberExposureStartsInCombatAndLastsFiveMinutes) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST"))
		GTEST_SKIP();
	for (bool drawDuringCombat : {false, true}) {
		auto jedi = makePolicyPlayer(false, drawDuringCombat ? 0x79A001 : 0x79A002);
		auto ghost = jedi->getPlayerObject();
		ghost->setParent(jedi, false);
		ghost->setJediState(2, false);
		Reference<WeaponObject*> saber = new PolicyWeapon(true);
		saber->initializeContainerObjectsMap();
		retainedScenes().push_back(static_cast<SceneObject*>(saber.get()));
		if (drawDuringCombat) {
			jedi->setCombatState();
			EXPECT_FALSE(ghost->hasJediTef());
			jedi->setWeapon(saber, false);
		} else {
			jedi->setWeapon(saber, false);
			EXPECT_FALSE(ghost->hasJediTef());
			jedi->setCombatState();
		}
		EXPECT_TRUE(ghost->hasJediTef());
		auto remaining = -ghost->getLastJediAttackableTimestamp().miliDifference();
		EXPECT_GT(remaining, 295000);
		EXPECT_LE(remaining, 300000);
	}
}

TEST(VluKnightPvpTest, CovertGroupDefenseIsLimitedToTheAggressorAndAlliedGroup) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST"))
		GTEST_SKIP();
	auto rebel = makePolicyPlayer(false, 0x79B001);
	auto attacker = makePolicyPlayer(false, 0x79B002);
	auto member = makePolicyPlayer(false, 0x79B003);
	auto bystander = makePolicyPlayer(false, 0x79B004);
	Reference<GroupObject*> group = new GroupObject();
	group->_setObjectID(0x79B005);
	retainedScenes().push_back(static_cast<SceneObject*>(group.get()));
	static_cast<PolicyPlayer*>(rebel.get())->setFixtureGroup(group);
	static_cast<PolicyPlayer*>(member.get())->setFixtureGroup(group);
	configureVluTestFaction(rebel, Factions::FACTIONREBEL, FactionStatus::OVERT);
	configureVluTestFaction(attacker, Factions::FACTIONIMPERIAL, FactionStatus::OVERT);
	configureVluTestFaction(member, Factions::FACTIONREBEL, FactionStatus::COVERT);
	configureVluTestFaction(bystander, Factions::FACTIONREBEL, FactionStatus::COVERT);
	EXPECT_FALSE(attacker->isAttackableBy(member));
	ClassicFactionPvp::recordFirstStrike(attacker, rebel);
	EXPECT_TRUE(attacker->isAttackableBy(member));
	EXPECT_FALSE(attacker->isAttackableBy(bystander));
	EXPECT_FALSE(member->getPlayerObject()->hasPvpTef());
	static_cast<PolicyPlayer*>(member.get())->setFixtureGroup(nullptr);
	EXPECT_FALSE(attacker->isAttackableBy(member));
}

TEST(VluKnightPvpTest, FactionSoldiersFlagCovertAttackersAndTownfolkDoNot) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST"))
		GTEST_SKIP();
	auto attacker = makePolicyPlayer(false, 0x79C001);
	configureVluTestFaction(attacker, Factions::FACTIONREBEL, FactionStatus::COVERT);
	Reference<AiAgent*> npc = new AiAgent();
	npc->_setObjectID(0x79C002);
	retainedScenes().push_back(static_cast<SceneObject*>(npc.get()));
	const uint32 factions[] = {0, STRING_HASHCODE("townsperson"), Factions::FACTIONREBEL, Factions::FACTIONIMPERIAL};
	for (uint32 faction : factions) {
		npc->setFaction(faction);
		bool gcw = false, bounty = false, jedi = false;
		CombatManager::instance()->checkForTefs(attacker, npc, &gcw, &bounty, &jedi);
		EXPECT_EQ(faction == Factions::FACTIONIMPERIAL, gcw);
		EXPECT_FALSE(bounty);
		EXPECT_FALSE(jedi);
	}
}

TEST(VluKnightPvpTest, DrawingASaberDuringAPrivateDuelKeepsBystandersOut) {
	if (!std::getenv("VLU_KNIGHT_PVP_TEST"))
		GTEST_SKIP();
	auto jedi = makePolicyPlayer(false, 0x79D001);
	auto opponent = makePolicyPlayer(false, 0x79D002);
	auto ghost = jedi->getPlayerObject();
	ghost->setParent(jedi, false);
	ghost->setJediState(2, false);
	ghost->addToDuelList(opponent);
	opponent->getPlayerObject()->addToDuelList(jedi);
	jedi->addDefender(opponent);
	Reference<WeaponObject*> saber = new PolicyWeapon(true);
	saber->initializeContainerObjectsMap();
	retainedScenes().push_back(static_cast<SceneObject*>(saber.get()));
	jedi->setWeapon(saber, false);
	EXPECT_TRUE(jedi->isInCombat());
	EXPECT_FALSE(ghost->hasJediTef());
}

#include "VluFieldStoresTest.h"
