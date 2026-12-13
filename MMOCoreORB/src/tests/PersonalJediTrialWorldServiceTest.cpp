#include "gtest/gtest.h"

#include <atomic>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <vector>

#include "conf/ConfigManager.h"
#include "engine/engine.h"
#include "server/chat/ChatManager.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneProcessServer.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/objectcontroller/ObjectController.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/managers/creature/CreatureManager.h"
#include "server/zone/managers/creature/CreatureTemplateManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialWorldService.h"
#include "server/zone/managers/jedi/PersonalJediSiegeLayout.h"
#include "server/zone/objects/creature/commands/ForceHealQueueCommand.h"
#include "server/zone/objects/area/ActiveArea.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/messagebox/SuiMessageBox.h"
#include "templates/manager/TemplateManager.h"
#include "templates/manager/DataArchiveStore.h"
#include "templates/params/creature/CreatureFlag.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "terrain/manager/TerrainManager.h"

using namespace PersonalJediTrials;
using namespace PersonalJediTrialState;

namespace {

// C++ explicitly permits an explicit template instantiation to name a private
// member. This keeps the production ZoneServer API unchanged while allowing a
// dedicated-process fixture to attach an isolated ObjectManager.
template <typename Tag, typename Tag::type member>
struct PrivateMemberAccess {
	friend typename Tag::type privateMember(Tag) { return member; }
};

struct ZoneServerObjectManagerMember {
	using type = Reference<ObjectManager*> ZoneServerImplementation::*;
	friend type privateMember(ZoneServerObjectManagerMember);
};

template struct PrivateMemberAccess<ZoneServerObjectManagerMember,
		&ZoneServerImplementation::objectManager>;

struct WorldPublicationCurrentMember {
	using type = bool (WorldService::*)(CreatureObject*, uint64_t, Phase) const;
	friend type privateMember(WorldPublicationCurrentMember);
};

template struct PrivateMemberAccess<WorldPublicationCurrentMember,
		&WorldService::publicationCurrent>;

struct ZoneServerProcessorMember {
	using type = ManagedReference<ZoneProcessServer*> ZoneServerImplementation::*;
	friend type privateMember(ZoneServerProcessorMember);
};

template struct PrivateMemberAccess<ZoneServerProcessorMember,
		&ZoneServerImplementation::processor>;

struct ProcessObjectControllerMember {
	using type = ManagedReference<ObjectController*> ZoneProcessServerImplementation::*;
	friend type privateMember(ProcessObjectControllerMember);
};

template struct PrivateMemberAccess<ProcessObjectControllerMember,
		&ZoneProcessServerImplementation::objectController>;

struct ZoneServerPlayerManagerMember {
	using type = ManagedReference<PlayerManager*> ZoneServerImplementation::*;
	friend type privateMember(ZoneServerPlayerManagerMember);
};

template struct PrivateMemberAccess<ZoneServerPlayerManagerMember,
		&ZoneServerImplementation::playerManager>;

class WorldPlayerManagerImplementation : public PlayerManagerImplementation {
public:
	WorldPlayerManagerImplementation() : PlayerManagerImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};

class WorldPlayerManager : public PlayerManager {
public:
	WorldPlayerManager() : PlayerManager(DummyConstructorParameter::instance()) {
		auto implementation = new WorldPlayerManagerImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

struct ZoneServerChatManagerMember {
	using type = ManagedReference<ChatManager*> ZoneServerImplementation::*;
	friend type privateMember(ZoneServerChatManagerMember);
};

template struct PrivateMemberAccess<ZoneServerChatManagerMember,
		&ZoneServerImplementation::chatManager>;

struct BrokerNamingDirectoryMember {
	using type = NamingDirectoryService* DistributedObjectBroker::*;
	friend type privateMember(BrokerNamingDirectoryMember);
};

template struct PrivateMemberAccess<BrokerNamingDirectoryMember,
		&DistributedObjectBroker::namingDirectoryService>;

struct ZonePlanetManagerMember {
	using type = ManagedReference<PlanetManager*> ZoneImplementation::*;
	friend type privateMember(ZonePlanetManagerMember);
};

template struct PrivateMemberAccess<ZonePlanetManagerMember,
		&ZoneImplementation::planetManager>;

struct ZoneCreatureManagerMember {
	using type = ManagedReference<CreatureManager*> ZoneImplementation::*;
	friend type privateMember(ZoneCreatureManagerMember);
};

template struct PrivateMemberAccess<ZoneCreatureManagerMember,
		&ZoneImplementation::creatureManager>;

class WorldSkill : public Skill {
public:
	explicit WorldSkill(const String& name) { skillName = name; }
};

class WorldGhostImplementation : public PlayerObjectImplementation {
public:
	WorldGhostImplementation() : PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void initializeNoticeFixture() {
		onlineStatus = ONLINE;
		suiBoxNextID = 0;
	}
};

class WorldGhost : public PlayerObject {
public:
	WorldGhost() : PlayerObject(DummyConstructorParameter::instance()) {
		auto implementation = new WorldGhostImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
	void initializeNoticeFixture() {
		static_cast<WorldGhostImplementation*>(_getImplementation())->initializeNoticeFixture();
	}
};

class WorldPlayerImplementation : public CreatureObjectImplementation {
	std::vector<Reference<Skill*>> retainedSkills;

public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
		for (int attribute = 0; attribute < 9; ++attribute) {
			baseHAM.add(1000);
			hamList.add(1000);
			maxHamList.add(1000);
			wounds.add(0);
		}
	}
	bool isPlayerCreature() override { return true; }
	void addExactSkill(const String& name) {
		Reference<Skill*> skill = new WorldSkill(name);
		retainedSkills.push_back(skill);
		skillList.add(skill, nullptr);
	}
};

class WorldPlayer : public CreatureObject {
	WorldPlayerImplementation* implementation;

public:
	explicit WorldPlayer(PlayerObject* ghost) :
			CreatureObject(DummyConstructorParameter::instance()) {
		implementation = new WorldPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this, ghost);
	}
	void addExactSkill(const String& name) { implementation->addExactSkill(name); }
};

struct DisposableWorld {
	Reference<ObjectManager*> objectManager;
	Reference<ZoneServer*> zoneServer;
	Reference<ChatManager*> chatManager;
	Reference<ZoneProcessServer*> processServer;
	Reference<Zone*> zone;
	std::vector<Reference<CreatureObject*>> players;
	std::vector<Reference<PlayerObject*>> ghosts;
	std::atomic<uint64_t> nextID{0x7a000000};
	bool initialized = false;

	DisposableWorld() {
		ConfigManager::instance()->loadConfigData();
		DataArchiveStore::instance()->loadTres(ConfigManager::instance()->getTrePath(),
				ConfigManager::instance()->getTreFiles());
		Core::setProperty("ObjectManager.initialUpdateModifiedObjectsThreads", "0");
		// Build an unmanaged ZoneServer/Zone graph. No service is deployed and the
		// test main cannot enter ServerCore; only explicitly attached managers below
		// participate in this disposable process.
		zoneServer = new ZoneServer(ConfigManager::instance());
		processServer = new ZoneProcessServer(zoneServer);
		zone = new Zone(processServer, "tatooine");
		objectManager = new ObjectManager(true);
		auto* broker = DistributedObjectBroker::instance();
		// ObjectManager's real create path deploys every instantiated object into
		// a naming directory. Provide only that in-process directory, without
		// starting broker threads,
		// opening a listener, or attaching a remote broker.
		broker->*privateMember(BrokerNamingDirectoryMember{}) =
				new NamingDirectoryService();
		broker->setCustomObjectManager(objectManager);
		auto* serverImplementation = static_cast<ZoneServerImplementation*>(
				zoneServer->_getImplementation());
		serverImplementation->*privateMember(ZoneServerObjectManagerMember{}) = objectManager;
		// AI template setup follows ZoneServer -> processor -> controller. Wire
		// the real local command table without starting production services.
		serverImplementation->*privateMember(ZoneServerProcessorMember{}) = processServer;
		// Ordinary NPC death calls the real corpse-reschedule policy even when
		// no XP/loot threat leader exists. Avoid the normal SQL-loading ctor.
		serverImplementation->*privateMember(ZoneServerPlayerManagerMember{}) = new WorldPlayerManager();
		auto* processImplementation = static_cast<ZoneProcessServerImplementation*>(
				processServer->_getImplementation());
		processImplementation->*privateMember(ProcessObjectControllerMember{}) =
				new ObjectController(processServer);
		// Real AI transient initialization resolves its default mood through the
		// server ChatManager. Its ordinary constructor reads local BDB mail plus
		// read-only chat/mood tables; it is deliberately not deployed or started.
		chatManager = new ChatManager(zoneServer, 16);
		serverImplementation->*privateMember(ZoneServerChatManagerMember{}) = chatManager;
		objectManager->setZoneProcessor(processServer);
		zone->_setObjectID(++nextID);
		zone->createContainerComponent();
		// Attach only the two managers exercised by this fixture. Calling
		// Zone::initializePrivateData deploys CreatureManager through the ORB
		// naming service; TestCore deliberately has no broker/naming directory.
		auto* zoneImplementation = static_cast<ZoneImplementation*>(
				zone->_getImplementation());
		ManagedReference<PlanetManager*> planetManager =
				new PlanetManager(zone, processServer);
		ManagedReference<CreatureManager*> creatureManager =
				new CreatureManager(zone);
		creatureManager->setZoneProcessor(processServer);
		zoneImplementation->*privateMember(ZonePlanetManagerMember{}) = planetManager;
		zoneImplementation->*privateMember(ZoneCreatureManagerMember{}) = creatureManager;
		auto* terrain = zone->getPlanetManager() == nullptr ? nullptr :
				zone->getPlanetManager()->getTerrainManager();
		initialized = TemplateManager::instance()->loadedTemplatesCount > 0 &&
				CreatureTemplateManager::instance()->loadTemplates() == 0 &&
				terrain != nullptr && terrain->getProceduralTerrainAppearance() != nullptr;
	}

	Reference<Zone*> makeZone(const String& name) {
		Reference<Zone*> extra = new Zone(processServer, name);
		extra->_setObjectID(++nextID);
		extra->createContainerComponent();
		auto* implementation = static_cast<ZoneImplementation*>(extra->_getImplementation());
		implementation->*privateMember(ZonePlanetManagerMember{}) = new PlanetManager(extra, processServer);
		ManagedReference<CreatureManager*> creatures = new CreatureManager(extra);
		creatures->setZoneProcessor(processServer);
		implementation->*privateMember(ZoneCreatureManagerMember{}) = creatures;
		return extra;
	}

	Reference<CreatureObject*> makeCandidate(float x = 0, float y = 0, Zone* targetZone = nullptr,
			bool light = true) {
		if (targetZone == nullptr) targetZone = zone;
		Reference<PlayerObject*> ghost = new WorldGhost();
		Reference<WorldPlayer*> player = new WorldPlayer(ghost);
		player->_setObjectID(++nextID);
		ghost->_setObjectID(++nextID);
		ghost->initializeContainerObjectsMap();
		player->initializeContainerObjectsMap();
		player->setPvpStatusBitmask(CreatureFlag::PLAYER, false);
		player->addExactSkill("force_title_jedi_rank_02");
		for (const char* branch : {"master", "saber_04", "healing_04", "force_power_04", "force_manipulation_04"})
			player->addExactSkill(String(light ? "jedi_light_side_master_" : "jedi_dark_side_master_") + branch);
		player->initializePosition(x, targetZone->getHeight(x, y), y);
		player->setZone(targetZone);
		Reference<CreatureObject*> creature = player.get();
		players.push_back(creature);
		ghosts.push_back(ghost);
		return creature;
	}

	Reference<SceneObject*> makeShrine(float x = 0, float y = 0, Zone* targetZone = nullptr) {
		if (targetZone == nullptr) targetZone = zone;
		Reference<SceneObject*> shrine = zoneServer->createObject(
				STRING_HASHCODE("object/tangible/jedi/force_shrine_stone.iff"), 0);
		if (shrine != nullptr) {
			shrine->initializePosition(x, targetZone->getHeight(x, y), y);
			shrine->setZone(targetZone);
		}
		return shrine;
	}
};

bool worldFixtureEnabled() {
	const char* value = std::getenv("BOSSMAN_PERSONAL_TRIAL_WORLD_TEST");
	return value != nullptr && String(value) == "1";
}

DisposableWorld& world() {
	static auto* value = new DisposableWorld();
	return *value;
}

bool waitUntil(const std::function<bool()>& condition, int milliseconds = 10000) {
	for (int elapsed = 0; elapsed < milliseconds; elapsed += 10) {
		if (condition())
			return true;
		Thread::sleep(10);
	}
	return condition();
}

std::vector<ManagedReference<AiAgent*>> actorsAt(Zone* zone, float x, float y,
		const String& mobile) {
	SortedVector<ManagedReference<QuadTreeEntry*>> objects;
	zone->getInRangeObjects(x, y, 80, &objects, true);
	std::vector<ManagedReference<AiAgent*>> result;
	for (int index = 0; index < objects.size(); ++index) {
		SceneObject* scene = cast<SceneObject*>(objects.get(index).get());
		AiAgent* actor = scene == nullptr ? nullptr : scene->asAiAgent();
		const CreatureTemplate* creatureTemplate = actor == nullptr ? nullptr :
				actor->getCreatureTemplate();
		if (creatureTemplate != nullptr &&
				(creatureTemplate->getTemplateName() == mobile ||
				 creatureTemplate->getTemplateName().beginsWith(mobile + "_")) && !actor->isDead())
			result.emplace_back(actor);
	}
	return result;
}

} // namespace

TEST(PersonalJediTrialWorldServiceTest, ShrinePresentationMarkerIsOwnerBoundAndCanonical) {
	const ShrinePresentationMarker light{1001, 1, 9001};
	EXPECT_EQ("1;1001;1;9001", encodeShrinePresentationMarker(light));
	ShrinePresentationMarker decoded;
	ASSERT_TRUE(decodeShrinePresentationMarker("1;1001;1;9001", decoded));
	EXPECT_EQ(light.ownerID, decoded.ownerID);
	EXPECT_EQ(light.council, decoded.council);
	EXPECT_EQ(light.waypointID, decoded.waypointID);
	EXPECT_TRUE(encodeShrinePresentationMarker({1001, 0, 9001}).empty());
	EXPECT_TRUE(encodeShrinePresentationMarker({0, 1, 9001}).empty());
	EXPECT_TRUE(encodeShrinePresentationMarker({1001, 2, 0}).empty());
	for (const char* malformed : {"", "2;1001;1;9001", "1;0;1;9001",
			"1;1001;3;9001", "1;1001;1;0", "1;1001;1;9001;extra",
			"1;1001x;1;9001"})
		EXPECT_FALSE(decodeShrinePresentationMarker(malformed, decoded)) << malformed;
}

TEST(PersonalJediTrialWorldServiceTest, AscensionContainerAccessIsOwnerAndGenerationSessionBound) {
	constexpr uint64_t owner = 1001;
	constexpr uint64_t building = 2001;
	constexpr uint64_t ordinaryCell = 2002;
	constexpr uint64_t chamber = 2017;
	AscensionContainerAccess access;
	access.ownerID = owner;
	access.requesterID = owner;
	access.sessionGeneration = 41;
	access.snapshotOwnerID = owner;
	access.snapshotGeneration = 41;
	access.buildingID = building;
	access.containerID = building;
	access.chamberCellID = chamber;
	access.snapshotTrial = Trial::ASCENSION;
	access.sessionPhase = Phase::ASCENSION_GUARDIANS;
	access.snapshotPhase = Phase::ASCENSION_GUARDIANS;
	EXPECT_TRUE(allowsAscensionContainer(access));
	access.containerID = ordinaryCell;
	access.containerParentID = building;
	EXPECT_TRUE(allowsAscensionContainer(access));
	access.requesterID = owner + 1;
	EXPECT_FALSE(allowsAscensionContainer(access));
	access.requesterID = owner;
	access.containerParentID = building + 1;
	EXPECT_FALSE(allowsAscensionContainer(access));
	access.containerParentID = building;
	access.containerID = chamber;
	EXPECT_FALSE(allowsAscensionContainer(access));
	for (uint8_t mask = 0; mask < 7; ++mask) {
		access.sessionPhase = Phase::ASCENSION_CHAMBER;
		access.snapshotPhase = Phase::ASCENSION_CHAMBER;
		access.sessionGuardianMask = mask;
		access.snapshotGuardianMask = mask;
		EXPECT_FALSE(allowsAscensionContainer(access));
	}
	access.sessionGuardianMask = 7;
	access.snapshotGuardianMask = 7;
	for (Phase phase : {Phase::ASCENSION_CHAMBER, Phase::ASCENSION_ARTIFACT,
			Phase::ASCENSION_REFLECTION}) {
		access.sessionPhase = phase;
		access.snapshotPhase = phase;
		EXPECT_TRUE(allowsAscensionContainer(access));
	}
	access.cancelRequested = true;
	EXPECT_FALSE(allowsAscensionContainer(access));
	access.cancelRequested = false;
	access.snapshotGeneration = 42;
	EXPECT_FALSE(allowsAscensionContainer(access));
	access.snapshotGeneration = access.sessionGeneration;
	access.snapshotPhase = Phase::ASCENSION_ARTIFACT;
	EXPECT_FALSE(allowsAscensionContainer(access));
	access.snapshotPhase = access.sessionPhase;
	access.snapshotGuardianMask = 6;
	EXPECT_FALSE(allowsAscensionContainer(access));
	access.snapshotGuardianMask = access.sessionGuardianMask;
	access.snapshotTrial = Trial::BLADE;
	EXPECT_FALSE(allowsAscensionContainer(access));

	EXPECT_EQ(64.f, personalTrialSiteExtent(Trial::BLADE));
	EXPECT_EQ(120.f, personalTrialSiteExtent(Trial::ASCENSION));
	EXPECT_GT(personalTrialSiteExtent(Trial::ASCENSION), 79.f);
	EXPECT_STREQ("custom_knight_trial_ascension_reflection_dark",
			ascensionReflectionTemplate(Alignment::LIGHT));
	EXPECT_STREQ("custom_knight_trial_ascension_reflection_light",
			ascensionReflectionTemplate(Alignment::DARK));
	EXPECT_EQ(nullptr, ascensionReflectionTemplate(Alignment::NONE));
}

TEST(PersonalJediTrialWorldServiceTest, NoticeCallbackAcknowledgesOnlyOkAndRetriesOnLogin) {
	using namespace PersonalJediTrialNotice;
	Reference<WorldGhost*> ghost = new WorldGhost();
	Reference<WorldPlayer*> player = new WorldPlayer(ghost);
	player->_setObjectID(0x7b000001);
	ghost->_setObjectID(0x7b000002);
	ghost->initializeNoticeFixture();
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, player->getObjectID(), Alignment::DARK));
	snapshot.completedPrefix = 2;
	snapshot.currentTrial = Trial::LOST_JEDI;
	snapshot.generation = 2;
	ASSERT_TRUE(validate(snapshot));
	const std::string encoded = encode(snapshot);
	const Notice notice = fromSnapshot(snapshot);
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encoded.c_str());
	ghost->setScreenPlayData(Manager::dataNamespace(), "trialNoticeSeen", notice.key.c_str());
	ManagedReference<SuiMessageBox*> unrelated = new SuiMessageBox(player, SuiWindowType::NONE);
	ghost->addSuiBox(unrelated);
	auto& service = WorldService::instance();
	service.deliverTrialNotice(player, notice, 0);
	ManagedReference<SuiBox*> first = ghost->getSuiBoxFromWindowType(SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE);
	ASSERT_NE(nullptr, first);
	EXPECT_TRUE(ghost->getScreenPlayData(Manager::dataNamespace(), ACKNOWLEDGED_KEY).isEmpty());
	service.deliverTrialNotice(player, notice, 0);
	EXPECT_EQ(first->getBoxID(), ghost->getSuiBoxFromWindowType(SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE)->getBoxID());
	Reference<SuiCallback*> callback = first->getCallback();
	ASSERT_NE(nullptr, callback);
	// SuiManager removes a responding window before dispatching its callback.
	ghost->removeSuiBox(first->getBoxID());
	Vector<UnicodeString> args;
	callback->run(player, first, 1, &args);
	EXPECT_TRUE(ghost->getScreenPlayData(Manager::dataNamespace(), ACKNOWLEDGED_KEY).isEmpty());
	Snapshot newer = snapshot;
	++newer.generation;
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(newer).c_str());
	callback->run(player, first, 0, &args);
	EXPECT_TRUE(ghost->getScreenPlayData(Manager::dataNamespace(), ACKNOWLEDGED_KEY).isEmpty());
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encoded.c_str());
	service.deliverTrialNotice(player, notice, 0);
	ManagedReference<SuiBox*> unacknowledged = ghost->getSuiBoxFromWindowType(SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE);
	ASSERT_NE(nullptr, unacknowledged);
	EXPECT_NE(first->getBoxID(), unacknowledged->getBoxID());
	service.recoverOwnerOnLogin(player);
	ASSERT_TRUE(waitUntil([&] {
		Locker lock(player);
		return ghost->hasSuiBoxWindowType(SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE);
	}, 5000));
	ManagedReference<SuiBox*> retried = ghost->getSuiBoxFromWindowType(SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE);
	ASSERT_NE(nullptr, retried);
	EXPECT_NE(unacknowledged->getBoxID(), retried->getBoxID());
	callback = retried->getCallback();
	ASSERT_NE(nullptr, callback);
	ghost->removeSuiBox(retried->getBoxID());
	callback->run(player, retried, 0, &args);
	EXPECT_EQ(String(notice.key.c_str()), ghost->getScreenPlayData(Manager::dataNamespace(), ACKNOWLEDGED_KEY));
	service.deliverTrialNotice(player, notice, 0);
	EXPECT_FALSE(ghost->hasSuiBoxWindowType(SuiWindowType::PERSONAL_JEDI_TRIAL_NOTICE));
	EXPECT_TRUE(ghost->hasSuiBox(unrelated->getBoxID()));
	EXPECT_EQ(String(encoded.c_str()), ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot"));
	EXPECT_EQ(String(notice.key.c_str()), ghost->getScreenPlayData(Manager::dataNamespace(), "trialNoticeSeen"));
}

TEST(PersonalJediTrialWorldServiceTest, DathomirGuidanceResultPreservesZoneRestriction) {
	EXPECT_EQ(12, static_cast<int>(WorldCode::WRONG_PLANET));
	EXPECT_EQ(13, static_cast<int>(WorldCode::RESTART_CONFIRMATION));
	EXPECT_EQ(14, static_cast<int>(WorldCode::ALIGNMENT_CONFLICT));
	EXPECT_TRUE(WorldService::isTrialZoneAllowed(Trial::LOST_JEDI, "dathomir"));
	for (const char* planet : {"tatooine", "naboo", "corellia", "dantooine", ""}) {
		EXPECT_FALSE(WorldService::isTrialZoneAllowed(Trial::LOST_JEDI, planet));
		EXPECT_TRUE(WorldService::isTrialZoneAllowed(Trial::BLADE, planet));
		EXPECT_TRUE(WorldService::isTrialZoneAllowed(Trial::HUNTER, planet));
	}
}

TEST(PersonalJediTrialWorldServiceTest, AlignmentRecoveryPublishesNamedFirstTrialButDoesNotTransferProgress) {
	if (!worldFixtureEnabled()) GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto& service = WorldService::instance();
	for (bool light : {false, true}) {
		auto player = world().makeCandidate(2600, -1600, nullptr, light);
		auto shrine = world().makeShrine(2600, -1600);
		ASSERT_NE(nullptr, shrine);
		auto ghost = player->getPlayerObject();
		Snapshot prior;
		ASSERT_TRUE(initialize(prior, player->getObjectID(), light ? Alignment::DARK : Alignment::LIGHT));
		prior.completedPrefix = 1;
		prior.currentTrial = Trial::HUNTER;
		prior.generation = 3;
		ASSERT_TRUE(validate(prior));
		ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(prior).c_str());
		EXPECT_EQ(WorldCode::ALIGNMENT_CONFLICT, service.startNextTrial(player, shrine));
		EXPECT_EQ(String(encode(prior).c_str()), ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot"));
		EXPECT_EQ(0, ghost->getWaypointListSize());
		EXPECT_TRUE(ghost->getScreenPlayData(Manager::dataNamespace(), "worldCleanup").isEmpty());
		// Synthetic reproduction of the reported failed, uncompleted first trial.
		prior.completedPrefix = 0;
		prior.currentTrial = Trial::BLADE;
		prior.failure = FailureReason::SPAWN_FAILED;
		prior.retry = RetryState::READY;
		ASSERT_TRUE(validate(prior));
		ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(prior).c_str());
		ASSERT_EQ(WorldCode::STARTED, service.startNextTrial(player, shrine));
		Snapshot after;
		ASSERT_TRUE(Manager::readSnapshot(player, after));
		EXPECT_EQ(light ? Alignment::LIGHT : Alignment::DARK, after.alignment);
		EXPECT_EQ(4, after.generation);
		EXPECT_EQ(0, after.completedPrefix);
		ASSERT_EQ(1, ghost->getWaypointListSize());
		EXPECT_EQ(UnicodeString("Knight Trial 1 - Starting Statue"), ghost->getWaypoint(0)->getCustomObjectName());
		EXPECT_TRUE(service.hasPhysicalSession(player->getObjectID(), after.generation));
		player->setPosture(CreaturePosture::CROUCHED, false, false);
		ASSERT_TRUE(service.restartAttemptAtShrine(player, shrine, after.generation, after.currentTrial));
		ASSERT_TRUE(waitUntil([&] { return !service.hasPhysicalSession(player->getObjectID(), after.generation); }));
	}
}

TEST(PersonalJediTrialWorldServiceTest, DisposableWorldEntryPhasesAndCleanup) {
	if (!worldFixtureEnabled())
		GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto player = world().makeCandidate();
	auto shrine = world().makeShrine();
	ASSERT_NE(nullptr, shrine);
	ASSERT_EQ(WorldCode::STARTED,
			WorldService::instance().startNextTrial(player, shrine));
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_EQ(1, ghost->getWaypointListSize());
	WaypointObject* waypoint = ghost->getWaypoint(0);
	ASSERT_NE(nullptr, waypoint);
	EXPECT_EQ(UnicodeString("Knight Trial 1 - Starting Statue"), waypoint->getCustomObjectName());
	const float siteX = waypoint->getPositionX();
	const float siteY = waypoint->getPositionY();
	SortedVector<ManagedReference<QuadTreeEntry*>> siteObjects;
	world().zone->getInRangeObjects(siteX, siteY, 8, &siteObjects, true);
	ManagedReference<SceneObject*> beacon;
	for (int index = 0; index < siteObjects.size(); ++index) {
		SceneObject* object = cast<SceneObject*>(siteObjects.get(index).get());
		if (object != nullptr && object->getServerObjectCRC() ==
				STRING_HASHCODE("object/tangible/item/quest/force_sensitive/fs_sculpture_1.iff")) {
			beacon = object;
			break;
		}
	}
	ASSERT_NE(nullptr, beacon);
	player->initializePosition(siteX, world().zone->getHeight(siteX, siteY), siteY);
	ASSERT_EQ(WorldCode::ADVANCED,
			WorldService::instance().activateApproachBeacon(player, beacon));

	// Current content uses mixed-role cohorts exposed in bounded waves, not
	// the historical one-template/one-wave fixture. Verify every wave and kill.
	const struct PhaseExpectation { const char* mobile; int count; int total; } phases[] = {
		{"custom_knight_trial_blade_technique", 3, 9},
		{"custom_knight_trial_blade_control", 3, 9},
		{"custom_knight_trial_blade_endurance", 4, 16},
		{"custom_knight_trial_blade_battlemaster", 1, 1}
	};
	for (const auto& phase : phases) {
	  for (int defeated = 0; defeated < phase.total; defeated += phase.count) {
		ASSERT_TRUE(waitUntil([&] {
			return static_cast<int>(actorsAt(world().zone, siteX, siteY, phase.mobile).size()) ==
					phase.count;
		})) << phase.mobile;
		auto actors = actorsAt(world().zone, siteX, siteY, phase.mobile);
		for (auto& actor : actors) {
			// Native death processing temporarily unlocks/relocks the attacker.
			// Match the real combat caller's two-object locking contract.
			Locker playerLocker(player);
			Locker actorLocker(actor, player);
			const int health = actor->getHAM(CreatureAttribute::HEALTH);
			actor->inflictDamage(player, CreatureAttribute::HEALTH,
					health * 3 + 1, true, false, true);
		}
	  }
	}
	ASSERT_TRUE(waitUntil([&] {
		Snapshot current;
		if (!Manager::readSnapshot(player, current))
			return false;
		return !WorldService::instance().hasPhysicalSession(
				player->getObjectID(), current.generation);
	}));
	EXPECT_EQ(0, ghost->getWaypointListSize());
	Snapshot snapshot;
	ASSERT_TRUE(Manager::readSnapshot(player, snapshot));
	EXPECT_EQ(1, snapshot.completedPrefix);
	EXPECT_EQ(Phase::NONE, snapshot.phase);
}

TEST(PersonalJediTrialWorldServiceTest, LostObjectivesPublishWithNamedMovingWaypoints) {
	if (!worldFixtureEnabled()) GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto zone = world().makeZone("dathomir");
	auto player = world().makeCandidate(0, 0, zone);
	auto shrine = world().makeShrine(0, 0, zone);
	PlayerObject* ghost = player->getPlayerObject();
	Snapshot ready;
	ASSERT_TRUE(initialize(ready, player->getObjectID(), Alignment::LIGHT));
	ready.completedPrefix = 2;
	ready.currentTrial = Trial::LOST_JEDI;
	ready.generation = 2;
	ASSERT_TRUE(validate(ready));
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(ready).c_str());
	auto& service = WorldService::instance();
	ASSERT_EQ(WorldCode::STARTED, service.startNextTrial(player, shrine));
	for (const char* label : {"Knight Trial 3 - Starting Statue", "Knight Trial 3 - Camp Records",
			"Knight Trial 3 - Ruin Inscription", "Knight Trial 3 - Missing Jedi"}) {
		ASSERT_TRUE(waitUntil([&] {
			Locker lock(player);
			return ghost->getWaypointListSize() == 1 && ghost->getWaypoint(0)->getCustomObjectName() == UnicodeString(label);
		})) << label;
		WaypointObject* waypoint = ghost->getWaypoint(0);
		const float x = waypoint->getPositionX(), y = waypoint->getPositionY();
		player->initializePosition(x, zone->getHeight(x, y), y);
		ManagedReference<SceneObject*> objective;
		SortedVector<ManagedReference<QuadTreeEntry*>> objects;
		zone->getInRangeObjects(x, y, 2, &objects, true);
		for (int index = 0; index < objects.size(); ++index) {
			SceneObject* candidate = cast<SceneObject*>(objects.get(index).get());
			if (candidate != nullptr && (candidate->isAiAgent() || candidate->getServerObjectCRC() ==
					STRING_HASHCODE("object/tangible/item/quest/force_sensitive/fs_sculpture_1.iff"))) {
				objective = candidate;
				break;
			}
		}
		ASSERT_NE(nullptr, objective) << label;
		if (String(label).contains("Missing Jedi")) break;
		ASSERT_EQ(WorldCode::ADVANCED, service.activateObjective(player, objective, 0));
	}
	Snapshot current;
	ASSERT_TRUE(Manager::readSnapshot(player, current));
	EXPECT_EQ(Phase::LOST_DIALOGUE, current.phase);
	EXPECT_EQ(2, current.completedPrefix);
	player->initializePosition(0, zone->getHeight(0, 0), 0);
	player->setPosture(CreaturePosture::CROUCHED, false, false);
	ASSERT_TRUE(service.restartAttemptAtShrine(player, shrine, current.generation, current.currentTrial));
	ASSERT_TRUE(waitUntil([&] { return !service.hasPhysicalSession(player->getObjectID(), current.generation); }));
}

static void exerciseSiegeWorld(bool exhaustRetries, bool lairIntrusion = false, bool beforeActivation = false, bool fireAudit = false, bool protectIntrusion = false, bool fireProtection = false) {
	if (!worldFixtureEnabled()) GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto player = world().makeCandidate();
	auto stranger = world().makeCandidate();
	auto shrine = world().makeShrine();
	Snapshot ready;
	ASSERT_TRUE(initialize(ready, player->getObjectID(), Alignment::LIGHT));
	ready.completedPrefix = 3;
	ready.currentTrial = Trial::SIEGE;
	ready.generation = 3;
	ASSERT_TRUE(validate(ready));
	auto ghost = player->getPlayerObject();
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(ready).c_str());
	auto& service = WorldService::instance();
	ASSERT_EQ(WorldCode::STARTED, service.startNextTrial(player, shrine));
	auto waypoint = ghost->getWaypoint(0);
	ASSERT_NE(nullptr, waypoint);
	const float x = waypoint->getPositionX(), y = waypoint->getPositionY();
	player->initializePosition(x, world().zone->getHeight(x, y), y);
	ManagedReference<SceneObject*> beacon;
	SortedVector<ManagedReference<QuadTreeEntry*>> objects;
	world().zone->getInRangeObjects(x, y, 3, &objects, true);
	for (int index = 0; index < objects.size(); ++index) {
		auto object = cast<SceneObject*>(objects.get(index).get());
		ActorRecord record;
		if (object && Manager::instance().registry().lookup(object->getObjectID(), record) &&
				record.ownerID == player->getObjectID()) beacon = object;
	}
	ASSERT_NE(nullptr, beacon);
	auto planet = world().zone->getPlanetManager();
	ManagedReference<SceneObject*> intrusiveLair;
	auto introduceLair = [&] {
		const float lx = x + 70.f, ly = y;
		// The exact standard SpawnArea permission gate does not honor this lease.
		EXPECT_TRUE(planet->isSpawningPermittedAt(lx, ly, 80.f));
		EXPECT_FALSE(EncounterSiteLease::Registry::instance().available(
				EncounterSiteLease::Key::mission(0x7b000001), world().zone->getZoneName().toCharArray(), lx, ly, 64.f));
		if (protectIntrusion) {
			// Exercise every real CreatureManager publication path, not a mock
			// permission check. Existing diagnostic cases below deliberately use
			// raw transferObject to retain the exact original failure witness.
			auto cm = world().zone->getCreatureManager();
			const auto leases = EncounterSiteLease::Registry::instance().size();
			for (const char* name : {"tatooine_womprat_lair_neutral_small",
					"tatooine_jawa_outpost_neutral_medium_theater", "global_explorer_neutral_none"})
				ASSERT_NE(nullptr, CreatureTemplateManager::instance()->getLairTemplate(String(name).hashCode()));
			EXPECT_EQ(nullptr, cm->spawn(STRING_HASHCODE("tatooine_womprat_lair_neutral_small"),
					20, 1, lx, world().zone->getHeight(lx, ly), ly, 16));
			EXPECT_EQ(nullptr, cm->spawn(STRING_HASHCODE("tatooine_jawa_outpost_neutral_medium_theater"),
					20, 1, lx, world().zone->getHeight(lx, ly), ly, 16));
			EXPECT_EQ(nullptr, cm->spawn(STRING_HASHCODE("global_explorer_neutral_none"),
					20, 1, lx, world().zone->getHeight(lx, ly), ly, 16));
			EXPECT_EQ(leases, EncounterSiteLease::Registry::instance().size());
			EXPECT_FALSE(planet->isInObjectsNoBuildZone(x + 8.f, y, 2.f));
			return;
		}
		intrusiveLair = world().zoneServer->createObject(
				STRING_HASHCODE("object/tangible/lair/npc/lair_npc_general.iff"), 0);
		EXPECT_NE(nullptr, intrusiveLair);
		if (intrusiveLair == nullptr) return;
		EXPECT_FLOAT_EQ(64.f, intrusiveLair->getObjectTemplate()->getNoBuildRadius());
		intrusiveLair->initializePosition(lx, world().zone->getHeight(lx, ly), ly);
		EXPECT_TRUE(world().zone->transferObject(intrusiveLair, -1, true));
		EXPECT_TRUE(planet->isInObjectsNoBuildZone(x + 8.f, y, 2.f));
	};
	if (beforeActivation) {
		introduceLair();
	}
	if (beforeActivation && !protectIntrusion) {
		service.activateApproachBeacon(player, beacon);
		EXPECT_TRUE(waitUntil([&] {
			Snapshot failed;
			return Manager::readSnapshot(player, failed) && failed.failure == FailureReason::SPAWN_FAILED &&
				failed.phase == Phase::NONE && failed.completedPrefix == 3;
		}));
		if (intrusiveLair != nullptr) intrusiveLair->destroyObjectFromWorld(true);
		return;
	}
	ASSERT_EQ(WorldCode::ADVANCED, service.activateApproachBeacon(player, beacon));
	const struct Expected { Phase phase; unsigned waves; unsigned count; } phases[] = {
		{Phase::SIEGE_ASSAULT, 3, 4}, {Phase::SIEGE_HEAVY, 4, 3},
		{Phase::SIEGE_BREACH, 2, 4}, {Phase::SIEGE_COMMANDER, 1, 3}
	};
	ManagedReference<ActiveArea*> blocker;
	for (const auto& expected : phases) {
		for (unsigned wave = 0; wave < expected.waves; ++wave) {
			std::vector<ManagedReference<AiAgent*>> hostiles;
			ASSERT_TRUE(waitUntil([&] {
				hostiles.clear();
				for (auto actor : actorsAt(world().zone, x, y, "custom_knight_trial_siege")) {
					ActorRecord record;
					if (Manager::instance().registry().lookup(actor->getObjectID(), record) &&
							record.ownerID == player->getObjectID() && record.phase == expected.phase &&
							record.team == Team::HOSTILE) hostiles.push_back(actor);
				}
				// Raw inflictDamage below bypasses the normal command/AI cadence.
				// Object transfer becomes visible before publication finishes its
				// wave bookkeeping and AI setup. Do not delete the whole wave from
				// underneath that transaction just because the last object appeared.
				Snapshot current;
				return hostiles.size() == expected.count &&
						Manager::readSnapshot(player, current) && current.phase == expected.phase &&
						!(service.*privateMember(WorldPublicationCurrentMember{}))(
								player, current.generation, current.phase);
			})) << "phase=" << static_cast<int>(expected.phase) << " wave=" << wave;
			auto positions = actorsAt(world().zone, x, y, "custom_knight_trial_siege_position");
			ASSERT_EQ(3u, positions.size());
			for (auto objective : positions) {
				EXPECT_TRUE(Manager::instance().permitsSiegeForceSupport(objective, player));
				EXPECT_FALSE(Manager::instance().permitsSiegeForceSupport(objective, stranger));
			}
			if (expected.phase == Phase::SIEGE_ASSAULT && wave == 0) {
				ForceHealQueueCommand heal("totalhealother", world().processServer);
				heal.setRange(32);
				auto objective = positions.front();
				Locker playerLocker(player);
				Locker objectiveLocker(objective, player);
				ghost->setForcePowerMax(1000, false);
				ghost->setForcePower(1000);
				const int maximum = objective->getMaxHAM(CreatureAttribute::HEALTH);
				objective->setHAM(CreatureAttribute::HEALTH, maximum - 1000, false);
				EXPECT_EQ(static_cast<int>(QueueCommand::SUCCESS), heal.runCommandWithTarget(player, objective));
				EXPECT_EQ(maximum, objective->getHAM(CreatureAttribute::HEALTH));
				EXPECT_EQ(700, ghost->getForcePower());
				EXPECT_NE(static_cast<int>(QueueCommand::SUCCESS), heal.runCommandWithTarget(stranger, objective));
			}
			for (auto actor : hostiles) {
				EXPECT_FALSE(Manager::instance().permitsSiegeForceSupport(actor, player));
				if (fireProtection) {
					EXPECT_TRUE(Manager::instance().suppressesSiegeFire(actor));
					std::vector<ManagedReference<CreatureObject*>> targets;
					targets.push_back(player);
					for (auto objective : positions) targets.emplace_back(objective.get());
					for (auto ally : actorsAt(world().zone, x, y, "custom_knight_trial_siege_ally"))
						targets.emplace_back(ally.get());
					for (auto target : targets) {
						Locker targetLock(target);
						const int health = target->getHAM(CreatureAttribute::HEALTH);
						EXPECT_EQ(0u, target->addDotState(actor, CreatureState::ONFIRE,
							actor->getObjectID(), 100000, CreatureAttribute::HEALTH, 60, -1.f, 0, 100000));
						EXPECT_FALSE(target->isOnFire());
						EXPECT_EQ(health, target->getHAM(CreatureAttribute::HEALTH));
					}
				}
				if (expected.phase == Phase::SIEGE_COMMANDER) {
					for (auto objective : positions) {
						EXPECT_GE(actor->getWorldPosition().distanceTo(objective->getWorldPosition()), 23.9f);
					}
				}
			}
			if (fireAudit && expected.phase == Phase::SIEGE_ASSAULT && wave == 0) {
				auto objective = positions.front();
				Locker playerLock(player);
				Locker targetLock(objective, player);
				ghost->setForcePowerMax(10000, false);
				ghost->setForcePower(10000);
				// Deliberate non-Siege direct injection retains the old loaded heal
				// regression: source-scoped suppression must not give fire immunity.
				objective->addDotState(stranger, CreatureState::ONFIRE, 0x7b000002,
					6000, CreatureAttribute::HEALTH, 60, -1.f, 0);
				ASSERT_TRUE(objective->isOnFire());
				objective->setHAM(CreatureAttribute::HEALTH, objective->getMaxHAM(CreatureAttribute::HEALTH) - 1000, false);
				auto loaded = world().processServer->getObjectController()->getQueueCommand(String("totalhealother"));
				ASSERT_NE(nullptr, loaded);
				EXPECT_EQ(static_cast<int>(QueueCommand::SUCCESS), loaded->doQueueCommand(player, objective->getObjectID(), UnicodeString("")));
				EXPECT_FALSE(objective->isOnFire()) << "Master PvE Total Heal Other must extinguish through real command entry";
				EXPECT_EQ(objective->getMaxHAM(CreatureAttribute::HEALTH), objective->getHAM(CreatureAttribute::HEALTH));
				EXPECT_EQ(9700, ghost->getForcePower());
				// Demonstrate the separate PvP path without touching shared command settings.
				player->addDefender(stranger);
				objective->addDotState(stranger, CreatureState::ONFIRE, 0x7b000003,
					6000, CreatureAttribute::HEALTH, 60, -1.f, 0);
				ASSERT_TRUE(objective->isOnFire());
				objective->setHAM(CreatureAttribute::HEALTH, objective->getMaxHAM(CreatureAttribute::HEALTH) - 1000, false);
				EXPECT_EQ(static_cast<int>(QueueCommand::SUCCESS), loaded->doQueueCommand(player, objective->getObjectID(), UnicodeString("")));
				EXPECT_TRUE(objective->isOnFire()) << "Player combat selects ordinary command path, which lacks a fire cure";
				player->removeDefender(stranger);
				EXPECT_EQ(static_cast<int>(QueueCommand::SUCCESS), loaded->doQueueCommand(player, objective->getObjectID(), UnicodeString("")));
				EXPECT_FALSE(objective->isOnFire());
			}
			// A new protected area blocks the next wave, then disappears. The
			// real deferred publisher must recover without restarting the trial.
			if (expected.phase == Phase::SIEGE_ASSAULT && wave == 0 && lairIntrusion) {
				introduceLair();
			}
			if (expected.phase == Phase::SIEGE_ASSAULT && wave == 0 && !lairIntrusion) {
				blocker = world().zoneServer->createObject(
						STRING_HASHCODE("object/active_area.iff"), 0).castTo<ActiveArea*>();
				ASSERT_NE(nullptr, blocker);
				blocker->setRadius(64.f);
				blocker->setNoSpawnArea(true);
				blocker->initializePosition(x, 0, y);
				ASSERT_TRUE(world().zone->transferObject(blocker, -1, true));
				if (!exhaustRetries) {
					Core::getTaskManager()->scheduleTask([blocker] {
						Locker locker(blocker);
						blocker->destroyObjectFromWorld(true);
					}, "VluSiegeTestClearBlocker", 1500);
				}
			}
			// Kill guards first; only the commander is the final completion event.
			std::stable_sort(hostiles.begin(), hostiles.end(), [](const auto& a, const auto& b) {
				return a->getCreatureTemplate()->getTemplateName().contains("guard") &&
						!b->getCreatureTemplate()->getTemplateName().contains("guard");
			});
			for (auto actor : hostiles) {
				Locker playerLocker(player);
				Locker actorLocker(actor, player);
				actor->inflictDamage(player, CreatureAttribute::HEALTH,
						actor->getHAM(CreatureAttribute::HEALTH) * 3 + 1, true, false, true);
			}
			if (exhaustRetries) {
				const bool cleaned = waitUntil([&] {
					Snapshot current;
					return Manager::readSnapshot(player, current) && current.completedPrefix == 3 &&
							current.failure == FailureReason::SPAWN_FAILED && current.phase == Phase::NONE &&
							!service.hasPhysicalSession(player->getObjectID(), current.generation);
				});
				if (intrusiveLair != nullptr) intrusiveLair->destroyObjectFromWorld(true);
				if (blocker != nullptr) blocker->destroyObjectFromWorld(true);
				EXPECT_TRUE(cleaned);
				return;
			}
		}
	}
	ASSERT_TRUE(waitUntil([&] {
		Snapshot current;
		return Manager::readSnapshot(player, current) && current.completedPrefix == 4 &&
				!service.hasPhysicalSession(player->getObjectID(), current.generation);
	}));
	if (protectIntrusion) {
		// The same site is available again after cleanup, without a relog or
		// permanent no-spawn scar. Check positive real publication, not just a key.
		auto cm = world().zone->getCreatureManager();
		auto lair = cm->spawn(STRING_HASHCODE("tatooine_womprat_lair_neutral_small"),
				20, 1, x + 70.f, world().zone->getHeight(x + 70.f, y), y, 16);
		ASSERT_NE(nullptr, lair);
		EXPECT_EQ(world().zone.get(), lair->getZoneUnsafe());
		Locker lairLock(lair);
		lair->destroyObjectFromWorld(true);
	}
}

TEST(PersonalJediTrialWorldServiceTest, SiegeTraversesEveryWaveWithWallsAndExteriorCommander) {
	exerciseSiegeWorld(false);
}

TEST(PersonalJediTrialWorldServiceTest, SiegeBlockedWaveExhaustionCleansUpAndPreservesCompletedTrials) {
	exerciseSiegeWorld(true);
}

TEST(PersonalJediTrialWorldServiceTest, ShrineRestartRequiresCurrentOwnerConfirmationAndPreservesCompletion) {
	if (!worldFixtureEnabled()) GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto player = world().makeCandidate(-1600, 1000);
	auto shrine = world().makeShrine(-1600, 1000);
	auto foreign = world().makeCandidate(-1600, 1000);
	PlayerObject* ghost = player->getPlayerObject();
	static_cast<WorldGhost*>(ghost)->initializeNoticeFixture();
	Snapshot ready;
	ASSERT_TRUE(initialize(ready, player->getObjectID(), Alignment::LIGHT));
	ready.completedPrefix = 1;
	ready.currentTrial = Trial::HUNTER;
	ready.generation = 1;
	ASSERT_TRUE(validate(ready));
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(ready).c_str());
	auto& service = WorldService::instance();
	ASSERT_EQ(WorldCode::STARTED, service.startNextTrial(player, shrine));
	Snapshot before;
	ASSERT_TRUE(Manager::readSnapshot(player, before));
	ASSERT_EQ(1, ghost->getWaypointListSize());
	const float firstX = ghost->getWaypoint(0)->getPositionX();
	const float firstY = ghost->getWaypoint(0)->getPositionY();
	EXPECT_EQ(UnicodeString("Knight Trial 2 - Starting Statue"), ghost->getWaypoint(0)->getCustomObjectName());
	player->setPosture(CreaturePosture::CROUCHED, false, false);
	ASSERT_EQ(WorldCode::RESTART_CONFIRMATION, service.startNextTrial(player, shrine));
	ManagedReference<SuiBox*> box = ghost->getSuiBoxFromWindowType(SuiWindowType::PERSONAL_JEDI_TRIAL_RESTART);
	ASSERT_NE(nullptr, box);
	Reference<SuiCallback*> callback = box->getCallback();
	ASSERT_NE(nullptr, callback);
	Vector<UnicodeString> args;
	callback->run(player, box, 1, &args); // Cancel cannot mutate the attempt.
	callback->run(foreign, box, 0, &args);
	EXPECT_FALSE(service.restartAttemptAtShrine(player, shrine, before.generation + 1, before.currentTrial));
	Snapshot unchanged;
	ASSERT_TRUE(Manager::readSnapshot(player, unchanged));
	EXPECT_EQ(encode(before), encode(unchanged));
	ghost->removeSuiBox(box->getBoxID());
	callback->run(player, box, 0, &args);
	ASSERT_TRUE(waitUntil([&] { return !service.hasPhysicalSession(player->getObjectID(), before.generation); }));
	Snapshot ended;
	ASSERT_TRUE(Manager::readSnapshot(player, ended));
	EXPECT_EQ(1, ended.completedPrefix);
	EXPECT_EQ(Phase::NONE, ended.phase);
	EXPECT_EQ(0, ghost->getWaypointListSize());
	ASSERT_EQ(WorldCode::STARTED, service.startNextTrial(player, shrine));
	Snapshot next;
	ASSERT_TRUE(Manager::readSnapshot(player, next));
	EXPECT_GT(next.generation, before.generation);
	EXPECT_EQ(1, next.completedPrefix);
	ASSERT_EQ(1, ghost->getWaypointListSize());
	EXPECT_TRUE(firstX != ghost->getWaypoint(0)->getPositionX() || firstY != ghost->getWaypoint(0)->getPositionY());
	callback->run(player, box, 0, &args); // Old confirmation cannot cancel a new attempt.
	ASSERT_TRUE(Manager::readSnapshot(player, unchanged));
	EXPECT_EQ(encode(next), encode(unchanged));
	ASSERT_TRUE(service.restartAttemptAtShrine(player, shrine, next.generation, next.currentTrial));
	ASSERT_TRUE(waitUntil([&] { return !service.hasPhysicalSession(player->getObjectID(), next.generation); }));
}

TEST(PersonalJediTrialWorldServiceTest, ExhaustedSitesRecoverWithoutRelog) {
	if (!worldFixtureEnabled())
		GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto player = world().makeCandidate(1000, 1000);
	auto shrine = world().makeShrine(1000, 1000);
	// One legitimate enclosing mission lease covers every 300/400/500m trial
	// candidate. Closely spaced per-candidate blockers would themselves violate
	// the registry's 250m center-separation invariant.
	const EncounterSiteLease::Key blocker = EncounterSiteLease::Key::mission(0x900000);
	ASSERT_TRUE(EncounterSiteLease::Registry::instance().acquire(blocker, "tatooine",
			1000, 1000, 600));
	EXPECT_EQ(WorldCode::NO_SAFE_SITE,
			WorldService::instance().startNextTrial(player, shrine));
	Snapshot snapshot;
	ASSERT_TRUE(Manager::readSnapshot(player, snapshot));
	EXPECT_EQ(Phase::NONE, snapshot.phase);
	EXPECT_EQ(RetryState::READY, snapshot.retry);
	EXPECT_TRUE(EncounterSiteLease::Registry::instance().release(blocker));
}

TEST(PersonalJediTrialWorldServiceTest, LoginRecoversDurableOfflineCleanupRecord) {
	if (!worldFixtureEnabled())
		GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto player = world().makeCandidate(-800, -800);
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_NE(nullptr, ghost);
	Time now;
	std::string opaqueGeneration;
	ASSERT_EQ(StartCode::STARTED, Manager::instance().startAttempt(player,
			now.getMiliTime() + 60000, opaqueGeneration));
	Snapshot snapshot;
	ASSERT_TRUE(Manager::readSnapshot(player, snapshot));
	const uint64_t generation = snapshot.generation;
	auto waypoint = world().zoneServer->createObject(0xc456e788, 1).castTo<WaypointObject*>();
	ASSERT_NE(nullptr, waypoint);
	{
		Locker waypointLocker(waypoint);
		waypoint->setPlanetCRC(String("tatooine").hashCode());
		waypoint->setPosition(-500, 0, -500);
		waypoint->setCustomObjectName("Personal Blade Trial", false);
		waypoint->setActive(true);
	}
	ghost->addWaypoint(waypoint, false, false);
	ghost->setScreenPlayData(Manager::dataNamespace(), "worldCleanup",
			String("1;") + String::valueOf(player->getObjectID()) + ";" +
			String::valueOf(generation) + ";" + String::valueOf(waypoint->getObjectID()));
	ASSERT_TRUE(Manager::instance().notifyWorldFailure(player, generation,
			FailureReason::SPAWN_FAILED));
	Manager::instance().registry().invalidateOwner(player->getObjectID(), generation);
	WorldService::instance().recoverOwnerOnLogin(player);
	ASSERT_TRUE(Manager::readSnapshot(player, snapshot));
	EXPECT_EQ(Phase::NONE, snapshot.phase);
	EXPECT_EQ(RetryState::READY, snapshot.retry);
	EXPECT_FALSE(ghost->hasWaypoint(waypoint->getObjectID()));
	EXPECT_TRUE(ghost->getScreenPlayData(Manager::dataNamespace(), "worldCleanup").isEmpty());
}

TEST(PersonalJediTrialWorldServiceTest, CorruptCleanupRecordFailsClosedBeforeStart) {
	if (!worldFixtureEnabled())
		GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto player = world().makeCandidate(900, -900);
	auto shrine = world().makeShrine(900, -900);
	ASSERT_NE(nullptr, shrine);
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_NE(nullptr, ghost);
	ghost->setScreenPlayData(Manager::dataNamespace(), "worldCleanup", "future;record");
	WorldService::instance().recoverOwnerOnLogin(player);
	EXPECT_FALSE(WorldService::instance().mayStartTrial(player, shrine));
	EXPECT_EQ(WorldCode::CLEANUP_PENDING,
			WorldService::instance().startNextTrial(player, shrine));
	EXPECT_EQ("future;record",
			ghost->getScreenPlayData(Manager::dataNamespace(), "worldCleanup"));
}

TEST(PersonalJediTrialWorldServiceTest, IncompleteCleanupRoutesMeditationToCleanupRetry) {
	if (!worldFixtureEnabled())
		GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	ASSERT_TRUE(world().initialized);
	ConfigManager::instance()->setString(Manager::configKey(), "NATIVE_PERSONAL_TRIALS");
	auto player = world().makeCandidate(1200, -1200);
	auto shrine = world().makeShrine(1200, -1200);
	ASSERT_NE(nullptr, shrine);
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_NE(nullptr, ghost);
	Time now;
	std::string opaqueGeneration;
	ASSERT_EQ(StartCode::STARTED, Manager::instance().startAttempt(player,
			now.getMiliTime() + 60000, opaqueGeneration));
	Snapshot snapshot;
	ASSERT_TRUE(Manager::readSnapshot(player, snapshot));
	ASSERT_LT(snapshot.completedPrefix, 5);
	ghost->setScreenPlayData(Manager::dataNamespace(), "worldCleanup",
			String("1;") + String::valueOf(player->getObjectID()) + ";" +
			String::valueOf(snapshot.generation) + ";0");
	player->setPosture(CreaturePosture::CROUCHED, false, false);
	std::string confirmation;
	EXPECT_EQ(FinalTransitionCode::INELIGIBLE,
			WorldService::instance().prepareFinalTransition(player, shrine, confirmation));
	EXPECT_TRUE(confirmation.empty());
	EXPECT_EQ(WorldCode::CLEANUP_PENDING,
			WorldService::instance().startNextTrial(player, shrine));
	Snapshot after;
	ASSERT_TRUE(Manager::readSnapshot(player, after));
	EXPECT_EQ(snapshot.generation, after.generation);
	EXPECT_EQ(snapshot.phase, after.phase);
	EXPECT_EQ(snapshot.completedPrefix, after.completedPrefix);
	EXPECT_EQ(FinalState::NONE, after.finalState);
}


TEST(PersonalJediTrialWorldServiceTest, SiegeRootCauseLairIntrusionBeforeStatue) {
	exerciseSiegeWorld(true, true, true);
}
TEST(PersonalJediTrialWorldServiceTest, SiegeRootCauseLairIntrusionDuringWaves) {
	exerciseSiegeWorld(true, true);
}
TEST(PersonalJediTrialWorldServiceTest, SiegeRootCauseLoadedMasterAndPvpFireCurePaths) {
	exerciseSiegeWorld(false, false, false, true);
}

TEST(PersonalJediTrialWorldServiceTest, SiegeSiteProtectionBeforeStatueCompletesEveryWave) {
	exerciseSiegeWorld(false, true, true, false, true);
}

TEST(PersonalJediTrialWorldServiceTest, SiegeSiteProtectionDuringWavesCompletesEveryWave) {
	exerciseSiegeWorld(false, true, false, false, true);
}

TEST(PersonalJediTrialWorldServiceTest, SiegeAllEnemyFireBlockedButUnrelatedFireAndHealingPreserved) {
	exerciseSiegeWorld(false, false, false, true, false, true);
}

TEST(PersonalJediTrialWorldServiceTest, SiegeSiteProtectionAndFireRemovalOnDathomir) {
	if (!worldFixtureEnabled()) GTEST_SKIP() << "requires isolated disposable ObjectManager/TRE runtime";
	// A per-test zone swap lets the same complete encounter check run against
	// Dathomir terrain; restore even if a fatal gtest assertion returns early.
	struct RestoreZone {
		Reference<Zone*> saved;
		~RestoreZone() { world().zone = saved; }
	} restore{world().zone};
	world().zone = world().makeZone("dathomir");
	exerciseSiegeWorld(false, true, true, true, true, true);
}
