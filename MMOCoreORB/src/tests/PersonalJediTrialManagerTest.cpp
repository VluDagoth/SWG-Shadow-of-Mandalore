#include "gtest/gtest.h"

#include <atomic>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

#include "conf/ConfigManager.h"
#include "server/zone/managers/objectcontroller/command/CommandConfigManager.h"
#include "server/zone/managers/objectcontroller/command/CommandList.h"
#include "server/zone/managers/jedi/PersonalJediTrialManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialWorldService.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneProcessServer.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/creature/VehicleObject.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/frs/KnightPvpPolicy.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/objects/creature/commands/CombatQueueCommand.h"
#include "server/zone/objects/creature/commands/ForcePowersQueueCommand.h"
#include "server/zone/objects/tangible/threat/ThreatMap.h"
#include "server/zone/packets/object/CombatAction.h"
#include "server/utils/LambdaObserver.h"
#include "server/utils/LambdaObserverFunction.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "templates/params/creature/CreaturePosture.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"

using namespace PersonalJediTrials;
using namespace PersonalJediTrialState;

namespace {

class TrialSkill : public Skill {
public:
	explicit TrialSkill(const String& name) { skillName = name; }
};

class TrialGhostImplementation : public PlayerObjectImplementation {
public:
	TrialGhostImplementation() : PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};

class TrialGhost : public PlayerObject {
public:
	TrialGhost() : PlayerObject(DummyConstructorParameter::instance()) {
		auto implementation = new TrialGhostImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};

class TrialPlayerImplementation : public CreatureObjectImplementation {
	std::vector<Reference<Skill*>> ownedSkills;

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
		Reference<Skill*> skill = new TrialSkill(name);
		ownedSkills.push_back(skill);
		skillList.add(skill, nullptr);
	}
};

class TrialPlayer : public CreatureObject {
	TrialPlayerImplementation* trialImplementation;

public:
	explicit TrialPlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
		trialImplementation = new TrialPlayerImplementation();
		_setImplementation(trialImplementation);
		trialImplementation->attach(this, ghost);
	}

	void addExactSkill(const String& name) { trialImplementation->addExactSkill(name); }
};

class TrialActorImplementation : public AiAgentImplementation {
public:
	TrialActorImplementation() : AiAgentImplementation(DummyConstructorParameter::instance()) {}

	void attach(DistributedObjectStub* stub, const String& templateName) {
		_setStub(stub);
		CreatureTemplate* value = new CreatureTemplate();
		value->setTemplateName(templateName);
		npcTemplate = value;
		for (int attribute = 0; attribute < 9; ++attribute) {
			baseHAM.add(0);
			hamList.add(0);
			maxHamList.add(0);
			wounds.add(0);
		}
	}

};

class TrialActor : public AiAgent {
	TrialActorImplementation* trialImplementation;

public:
	explicit TrialActor(const String& templateName) : AiAgent(DummyConstructorParameter::instance()) {
		trialImplementation = new TrialActorImplementation();
		_setImplementation(trialImplementation);
		trialImplementation->attach(this, templateName);
	}

};

class TrialCombatCommand : public CombatQueueCommand {
public:
	explicit TrialCombatCommand(const String& name) : CombatQueueCommand(name, nullptr) {}
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override {
		return SUCCESS;
	}
	void configure(bool force, int pools, float minimum, float maximum, float multiplier = 1.f) {
		setForceAttack(force);
		setPoolsToDamage(pools);
		setMinDamage(minimum);
		setMaxDamage(maximum);
		setDamageMultiplier(multiplier);
	}
	void addDamageDot() {
		DotEffect effect;
		effect.setDotChance(100);
		effect.setDotDuration(10);
		effect.setDotStrength(10);
		addDotEffect(effect);
	}
};

class TrialForceCommand : public ForcePowersQueueCommand {
public:
	explicit TrialForceCommand(const String& name) : ForcePowersQueueCommand(name, nullptr) {
		setForceAttack(true);
		setPoolsToDamage(CombatManager::RANDOM);
		setMinDamage(100);
		setMaxDamage(200);
	}
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override {
		return SUCCESS;
	}
};

std::vector<Reference<CreatureObject*>>& retainedCreatures() {
	static auto* values = new std::vector<Reference<CreatureObject*>>();
	return *values;
}

std::vector<Reference<AiAgent*>>& retainedActors() {
	static auto* values = new std::vector<Reference<AiAgent*>>();
	return *values;
}

std::vector<Reference<VehicleObject*>>& retainedVehicles() {
	static auto* values = new std::vector<Reference<VehicleObject*>>();
	return *values;
}

std::vector<Reference<PlayerObject*>>& retainedGhosts() {
	static auto* values = new std::vector<Reference<PlayerObject*>>();
	return *values;
}

std::vector<Reference<SceneObject*>>& retainedSceneObjects() {
	static auto* values = new std::vector<Reference<SceneObject*>>();
	return *values;
}

uint64_t nextID();

struct TrialZoneWorld {
	Reference<ZoneServer*> server;
	Reference<ZoneProcessServer*> process;
	Reference<Zone*> zone;

	explicit TrialZoneWorld(const String& name) {
		server = new ZoneServer(ConfigManager::instance());
		process = new ZoneProcessServer(server);
		zone = new Zone(process, name);
		zone->_setObjectID(nextID());
	}
};

TrialZoneWorld& primaryTrialZone() {
	static auto* world = new TrialZoneWorld("personal_jedi_trial_test_zone");
	return *world;
}

TrialZoneWorld& secondaryTrialZone() {
	static auto* world = new TrialZoneWorld("personal_jedi_trial_other_zone");
	return *world;
}

void placeForTest(SceneObject* object, Zone* zone = primaryTrialZone().zone) {
	object->setZone(zone);
}

uint64_t nextID() {
	static std::atomic<uint64_t> value(0x71000000);
	return ++value;
}

Reference<CreatureObject*> makePlayer(bool light = true, bool allBranches = true,
		bool dualAlignment = false, const String& missingSkill = "") {
	Reference<PlayerObject*> ghost = new TrialGhost();
	Reference<CreatureObject*> player = new TrialPlayer(ghost);
	const uint64_t id = nextID();
	player->_setObjectID(id);
	ghost->_setObjectID(id + 0x10000000);
	ghost->initializeContainerObjectsMap();
	player->initializeContainerObjectsMap();
	player->setPosture(CreaturePosture::UPRIGHT, false, false);
	player->setInvisible(false);
	player->setPvpStatusBitmask(CreatureFlag::PLAYER, false);

	auto addSkill = [&](const String& name) {
		if (name != missingSkill)
			static_cast<TrialPlayer*>(player.get())->addExactSkill(name);
	};
	auto addSide = [&](const char* side) {
		addSkill(String("jedi_") + side + "_side_master_master");
		addSkill(String("jedi_") + side + "_side_master_saber_04");
		addSkill(String("jedi_") + side + "_side_master_healing_04");
		addSkill(String("jedi_") + side + "_side_master_force_power_04");
		if (allBranches)
			addSkill(String("jedi_") + side + "_side_master_force_manipulation_04");
	};
	addSkill("force_title_jedi_rank_02");
	addSide(light ? "light" : "dark");
	if (dualAlignment)
		addSide(light ? "dark" : "light");

	retainedGhosts().push_back(ghost);
	retainedCreatures().push_back(player);
	return player;
}

Reference<SceneObject*> makeFinalShrine(float x = 0.f, float y = 0.f) {
	Reference<SceneObject*> shrine = new SceneObject();
	shrine->_setObjectID(nextID());
	shrine->initializeContainerObjectsMap();
	shrine->setServerObjectCRC(
			STRING_HASHCODE("object/tangible/jedi/force_shrine_stone.iff"));
	shrine->setPosition(x, 0.f, y);
	placeForTest(shrine);
	retainedSceneObjects().push_back(shrine);
	return shrine;
}

Reference<AiAgent*> makeActor(const String& templateName) {
	Reference<AiAgent*> actor = new TrialActor(templateName);
	actor->_setObjectID(nextID());
	actor->initializeContainerObjectsMap();
	actor->setPosture(CreaturePosture::UPRIGHT, false, false);
	actor->setInvisible(false);
	retainedActors().push_back(actor);
	return actor;
}

Reference<CreatureObject*> makeVehicleProxy(CreatureObject* owner) {
	Reference<VehicleObject*> vehicle = new VehicleObject();
	vehicle->_setObjectID(nextID());
	vehicle->setCreatureLink(owner, false);
	retainedVehicles().push_back(vehicle);
	return static_cast<CreatureObject*>(vehicle.get());
}

class ScopedTrialMode {
	String prior;

public:
	explicit ScopedTrialMode(const String& value) {
		prior = ConfigManager::instance()->getString(Manager::configKey(), "DISABLED");
		ConfigManager::instance()->setString(Manager::configKey(), value);
	}
	~ScopedTrialMode() { ConfigManager::instance()->setString(Manager::configKey(), prior); }
};

class ScopedStringConfig {
	String key;
	String prior;

public:
	ScopedStringConfig(const String& configKey, const String& value) : key(configKey) {
		prior = ConfigManager::instance()->getString(key, "");
		ConfigManager::instance()->setString(key, value);
	}
	~ScopedStringConfig() { ConfigManager::instance()->setString(key, prior); }
};

ActorSpec actorSpec(const String& templateName, Role role, EventType event,
		uint64_t cohortID = 0) {
	ActorSpec spec;
	spec.team = role == Role::PHASE_TRIGGER || role == Role::WAVE_OBJECTIVE ?
			Team::OBJECTIVE : Team::HOSTILE;
	spec.role = role;
	spec.templateCRC = templateName.hashCode();
	spec.allowedEvents = eventMask(event);
	spec.cohortID = cohortID;
	return spec;
}

Snapshot read(CreatureObject* player) {
	Snapshot snapshot;
	EXPECT_TRUE(Manager::readSnapshot(player, snapshot));
	return snapshot;
}

void start(CreatureObject* player) {
	std::string generation;
	ASSERT_EQ(StartCode::STARTED,
			Manager::instance().startAttempt(player, 987654321, generation));
	ASSERT_FALSE(generation.empty());
}

void startAtTrial(CreatureObject* player, uint8_t completedPrefix) {
	ASSERT_NE(nullptr, player);
	ASSERT_GT(completedPrefix, 0u);
	ASSERT_LT(completedPrefix, 5u);
	Snapshot prepared;
	prepared.ownerID = player->getObjectID();
	prepared.completedPrefix = completedPrefix;
	prepared.currentTrial = static_cast<Trial>(completedPrefix + 1);
	prepared.phase = Phase::NONE;
	prepared.generation = nextID();
	prepared.alignment = Alignment::LIGHT;
	ASSERT_TRUE(validate(prepared));
	PlayerObject* ghost = player->getPlayerObject();
	ASSERT_NE(nullptr, ghost);
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot",
			String(encode(prepared).c_str()));
	start(player);
}

void advanceBladeWave(CreatureObject* owner, const String& templateName,
		EventType event) {
	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 1));
	auto actor = makeActor(templateName);
	ActorSpec spec = actorSpec(templateName, Role::WAVE_OBJECTIVE, event, cohort);
	spec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, actor, spec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	actor->setPosture(CreaturePosture::DEAD, false, false);
	ASSERT_EQ(ApplyCode::ADVANCED,
			Manager::instance().notifyActorDestroyed(actor, owner, true));
}

} // namespace

TEST(PersonalJediTrialManagerTest, DefaultDisabledIsInertAndCorruptLatchFailsClosed) {
	ScopedTrialMode mode("DISABLED");
	auto player = makePlayer();
	std::string generation;
	EXPECT_EQ(StartCode::DISABLED,
			Manager::instance().startAttempt(player, 100, generation));
	PlayerObject* ghost = player->getPlayerObject();
	EXPECT_TRUE(ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot").isEmpty());
	auto dedicated = makeActor("custom_knight_trial_blade_technique");
	EXPECT_EQ(EncounterAccess::DENY,
			Manager::instance().evaluateAttack(dedicated, player));
	EXPECT_EQ(EncounterAccess::DENY,
			Manager::instance().evaluateSupport(dedicated, player));
	auto lostDedicated = makeActor("custom_knight_trial_lost_dialogue");
	auto siegeDedicated = makeActor("custom_knight_trial_siege_walker");
	auto ascensionDedicated = makeActor(
			"custom_knight_trial_ascension_reflection_light");
	EXPECT_EQ(EncounterAccess::DENY,
			Manager::instance().evaluateAttack(lostDedicated, player));
	EXPECT_EQ(EncounterAccess::DENY,
			Manager::instance().evaluateAttack(siegeDedicated, player));
	EXPECT_EQ(EncounterAccess::DENY,
			Manager::instance().evaluateAttack(ascensionDedicated, player));
	auto ordinary = makeActor("ordinary_unregistered_world_actor");
	EXPECT_EQ(EncounterAccess::NOT_REGISTERED,
			Manager::instance().evaluateAttack(ordinary, player));
	TrialForceCommand damage("forceLightningSingle1");
	EXPECT_FALSE(Manager::instance().blocksBladeCommand(player, &damage));

	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", "future;corrupt");
	EXPECT_TRUE(Manager::isEnabledFor(player));
	EXPECT_EQ(StartCode::CORRUPT_STATE,
			Manager::instance().startAttempt(player, 100, generation));
	EXPECT_EQ(String("future;corrupt"),
			ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot"));
}

TEST(PersonalJediTrialManagerTest, AlignmentRecoveryRestartsOnlyUncompletedIdleFirstTrial) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	for (bool light : {false, true}) {
		for (bool attempted : {false, true}) {
			auto player = makePlayer(light);
			Snapshot prior;
			ASSERT_TRUE(initialize(prior, player->getObjectID(), light ? Alignment::DARK : Alignment::LIGHT));
			if (attempted) {
				prior.generation = 3;
				prior.failure = FailureReason::SPAWN_FAILED;
				prior.retry = RetryState::READY;
			}
			ASSERT_TRUE(validate(prior));
			auto ghost = player->getPlayerObject();
			ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(prior).c_str());
			ghost->setScreenPlayData("VluAlignmentTest", "preserved", "unchanged");
			std::string generation;
			// Invalid starts must not persist even the alignment correction.
			EXPECT_EQ(StartCode::CORRUPT_STATE, Manager::instance().startAttempt(player, 0, generation));
			EXPECT_EQ(encode(prior), encode(read(player)));
			ASSERT_EQ(StartCode::STARTED, Manager::instance().startAttempt(player, 987654321, generation));
			const auto after = read(player);
			EXPECT_EQ(light ? Alignment::LIGHT : Alignment::DARK, after.alignment);
			EXPECT_EQ(prior.generation + 1, after.generation);
			EXPECT_EQ(std::to_string(after.generation), generation);
			EXPECT_EQ(0, after.completedPrefix);
			EXPECT_EQ(Trial::BLADE, after.currentTrial);
			EXPECT_EQ(Phase::BLADE_APPROACH, after.phase);
			EXPECT_EQ(String("unchanged"), ghost->getScreenPlayData("VluAlignmentTest", "preserved"));
			EXPECT_EQ(StartCode::ACTIVE_ATTEMPT, Manager::instance().startAttempt(player, 987654321, generation));
			EXPECT_EQ(encode(after), encode(read(player)));
		}
	}
}

TEST(PersonalJediTrialManagerTest, AlignmentRecoveryPreservesCompletedProgressAndCleanupGates) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	for (bool light : {false, true}) {
		for (int completed = 1; completed < 5; ++completed) {
			auto player = makePlayer(light);
			Snapshot prior;
			ASSERT_TRUE(initialize(prior, player->getObjectID(), light ? Alignment::DARK : Alignment::LIGHT));
			prior.completedPrefix = completed;
			prior.currentTrial = static_cast<Trial>(completed + 1);
			prior.generation = 12;
			ASSERT_TRUE(validate(prior));
			player->getPlayerObject()->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(prior).c_str());
			std::string generation;
			EXPECT_EQ(StartCode::ALIGNMENT_CONFLICT, Manager::instance().startAttempt(player, 987654321, generation));
			EXPECT_EQ(encode(prior), encode(read(player)));
		}
		for (auto retry : {RetryState::CLEANUP_PENDING, RetryState::BLOCKED, RetryState::READY}) {
			auto player = makePlayer(light);
			Snapshot prior;
			ASSERT_TRUE(initialize(prior, player->getObjectID(), light ? Alignment::DARK : Alignment::LIGHT));
			prior.generation = 3;
			prior.failure = FailureReason::SPAWN_FAILED;
			prior.retry = retry;
			ASSERT_TRUE(validate(prior));
			auto ghost = player->getPlayerObject();
			ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(prior).c_str());
			if (retry == RetryState::READY)
				ghost->setScreenPlayData(Manager::dataNamespace(), "worldCleanup", "unresolved-marker");
			std::string generation;
			EXPECT_EQ(StartCode::CLEANUP_PENDING, Manager::instance().startAttempt(player, 987654321, generation));
			EXPECT_EQ(encode(prior), encode(read(player)));
		}
	}
}

TEST(PersonalJediTrialManagerTest, AlignmentRecoveryDoesNotBypassMasterOrOwnerChecks) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	for (bool light : {false, true}) {
		const String side = light ? "light" : "dark";
		const std::vector<String> required = {"force_title_jedi_rank_02",
			String("jedi_") + side + "_side_master_master",
			String("jedi_") + side + "_side_master_saber_04",
			String("jedi_") + side + "_side_master_healing_04",
			String("jedi_") + side + "_side_master_force_power_04",
			String("jedi_") + side + "_side_master_force_manipulation_04"};
		for (const auto& missing : required) {
			auto player = makePlayer(light, true, false, missing);
			Snapshot prior;
			ASSERT_TRUE(initialize(prior, player->getObjectID(), light ? Alignment::DARK : Alignment::LIGHT));
			player->getPlayerObject()->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(prior).c_str());
			std::string generation;
			EXPECT_EQ(StartCode::INELIGIBLE, Manager::instance().startAttempt(player, 987654321, generation));
			EXPECT_EQ(encode(prior), encode(read(player)));
		}
		auto player = makePlayer(light);
		Snapshot foreign;
		ASSERT_TRUE(initialize(foreign, player->getObjectID() + 99, light ? Alignment::DARK : Alignment::LIGHT));
		auto ghost = player->getPlayerObject();
		ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(foreign).c_str());
		std::string generation;
		EXPECT_EQ(StartCode::CORRUPT_STATE, Manager::instance().startAttempt(player, 987654321, generation));
		EXPECT_EQ(String(encode(foreign).c_str()), ghost->getScreenPlayData(Manager::dataNamespace(), "snapshot"));
		for (int scenario = 0; scenario < 4; ++scenario) {
			auto guarded = makePlayer(light, true, scenario == 0);
			if (scenario == 1)
				static_cast<TrialPlayer*>(guarded.get())->addExactSkill("force_title_jedi_rank_03");
			Snapshot prior;
			ASSERT_TRUE(initialize(prior, guarded->getObjectID(), light ? Alignment::DARK : Alignment::LIGHT));
			if (scenario == 2) {
				prior.generation = 3;
				prior.phase = Phase::BLADE_APPROACH;
				prior.deadline = 987654321;
			} else if (scenario == 3) {
				prior.generation = UINT64_MAX;
			}
			ASSERT_TRUE(validate(prior));
			guarded->getPlayerObject()->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(prior).c_str());
			const StartCode expected = scenario < 2 ? StartCode::INELIGIBLE :
					(scenario == 2 ? StartCode::ACTIVE_ATTEMPT : StartCode::CORRUPT_STATE);
			EXPECT_EQ(expected, Manager::instance().startAttempt(guarded, 987654321, generation));
			EXPECT_EQ(encode(prior), encode(read(guarded)));
		}
	}
}

TEST(PersonalJediTrialManagerTest, EligibilityRequiresPadawanCapstoneAndAllFourSameSideBranches) {
	Alignment alignment = Alignment::NONE;
	EXPECT_TRUE(Manager::eligibleAlignment(makePlayer(true), alignment));
	EXPECT_EQ(Alignment::LIGHT, alignment);
	EXPECT_TRUE(Manager::eligibleAlignment(makePlayer(false), alignment));
	EXPECT_EQ(Alignment::DARK, alignment);
	EXPECT_FALSE(Manager::eligibleAlignment(makePlayer(true, false), alignment));
	EXPECT_FALSE(Manager::eligibleAlignment(makePlayer(true, true, true), alignment));
	auto recognizedKnight = makePlayer();
	static_cast<TrialPlayer*>(recognizedKnight.get())->addExactSkill(
			"force_title_jedi_rank_03");
	EXPECT_FALSE(Manager::eligibleAlignment(recognizedKnight, alignment));
	// A former-Knight reset record is not permission to skip Master training.
	for (bool light : {true, false}) {
		const String prefix = light ? "jedi_light_side_master_" : "jedi_dark_side_master_";
		for (const char* suffix : {"padawan", "master", "saber_04", "healing_04",
				"force_power_04", "force_manipulation_04"}) {
			const String missing = String(suffix) == "padawan" ?
					String("force_title_jedi_rank_02") : prefix + suffix;
			auto formerKnight = makePlayer(light, true, false, missing);
			auto ghost = formerKnight->getPlayerObject();
			ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), "vluKnightResetVersion", "1");
			ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), "vluKnightResetNotice", "P");
			ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), "snapshot",
					light ? "2;C;1;8;1234;N;0;-1;0;E;0;0" : "2;C;2;8;1234;N;0;-1;0;E;0;0");
			EXPECT_FALSE(Manager::eligibleAlignment(formerKnight, alignment)) << missing.toCharArray();
			EXPECT_EQ(Alignment::NONE, alignment);
		}
	}
}

TEST(PersonalJediTrialManagerTest, ShrineConfirmationIsPersistentExactAndOneUse) {
	ScopedTrialMode trialMode("NATIVE_PERSONAL_TRIALS");
	ScopedStringConfig earnedMode(EarnedFrsState::configKey(), "LEGACY_COMPETITIVE");
	auto player = makePlayer(true);
	placeForTest(player);
	player->setPosition(0.f, 0.f, 0.f);
	player->setPosture(CreaturePosture::CROUCHED, false, false);
	auto shrine = makeFinalShrine();
	auto wrongShrine = makeFinalShrine(1.f, 0.f);
	Snapshot awaiting;
	awaiting.ownerID = player->getObjectID();
	awaiting.completedPrefix = 5;
	awaiting.currentTrial = Trial::ASCENSION;
	awaiting.phase = Phase::NONE;
	awaiting.generation = nextID();
	awaiting.alignment = Alignment::LIGHT;
	awaiting.finalState = FinalState::AWAITING_SHRINE;
	ASSERT_TRUE(validate(awaiting));
	player->getPlayerObject()->setScreenPlayData(Manager::dataNamespace(), "snapshot",
			encode(awaiting).c_str());
	std::string first;
	ASSERT_EQ(FinalTransitionCode::READY,
			Manager::instance().prepareFinalTransition(player, shrine, first));
	ASSERT_FALSE(first.empty());
	std::string replay;
	EXPECT_EQ(FinalTransitionCode::READY,
			Manager::instance().prepareFinalTransition(player, shrine, replay));
	EXPECT_EQ(first, replay);
	EXPECT_EQ(FinalTransitionCode::STALE_CONFIRMATION,
			Manager::instance().confirmFinalTransition(player, wrongShrine, first));
	EXPECT_EQ(FinalState::AWAITING_SHRINE, read(player).finalState);
	EXPECT_EQ(FinalTransitionCode::PROJECTION_PENDING,
			Manager::instance().confirmFinalTransition(player, shrine, first));
	EXPECT_EQ(FinalState::BEGUN, read(player).finalState);
	EXPECT_EQ(FinalTransitionCode::STALE_CONFIRMATION,
			Manager::instance().confirmFinalTransition(player, shrine, first));
}

TEST(PersonalJediTrialManagerTest, LoginRecoversBegunAdmissionBeforeUnlockingEarnedProgression) {
	ScopedTrialMode trialMode("NATIVE_PERSONAL_TRIALS");
	ScopedStringConfig earnedMode(EarnedFrsState::configKey(), "EARNED_RANKS");
	ScopedStringConfig pvpMode(KnightPvpPolicy::configKey(), "FORCED_OVERT_PVP");
	auto player = makePlayer(true);
	PlayerObject* ghost = player->getPlayerObject();
	ghost->getFrsData()->setCouncilType(0);
	ghost->getFrsData()->setRank(-1);
	// This lightweight fixture exercises admission recovery AFTER the durable
	// reset. Real persistence/reset checkpoints are covered by VluKnightReset*
	// and the isolated saved-character login test, not these unmanaged mocks.
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), "vluKnightResetVersion", "1");
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), "snapshot",
			"2;C;0;-1;0;N;0;-1;0;E;0;0");
	ASSERT_TRUE(EarnedFrsState::ensureMigrated(player, false));
	static_cast<TrialPlayer*>(player.get())->addExactSkill("force_title_jedi_rank_03");
	static_cast<TrialPlayer*>(player.get())->addExactSkill("force_rank_light_novice");
	Snapshot begun;
	begun.ownerID = player->getObjectID();
	begun.completedPrefix = 5;
	begun.currentTrial = Trial::ASCENSION;
	begun.phase = Phase::NONE;
	begun.generation = nextID();
	begun.alignment = Alignment::LIGHT;
	begun.finalState = FinalState::BEGUN;
	ASSERT_TRUE(validate(begun));
	ghost->setScreenPlayData(Manager::dataNamespace(), "snapshot", encode(begun).c_str());
	ASSERT_EQ(EarnedFrsState::CustomAdmissionCode::COMPLETE,
			EarnedFrsState::admitCustomKnight(
					player, begun.generation, 1, false).code);
	EXPECT_EQ(-1, EarnedFrsState::authoritativeRank(player));
	EXPECT_EQ(LifecycleCode::UNCHANGED, Manager::instance().playerLoggedIn(player));
	EXPECT_EQ(FinalState::DONE, read(player).finalState);
	EXPECT_EQ(0, EarnedFrsState::authoritativeRank(player));
	EXPECT_EQ(LifecycleCode::UNCHANGED, Manager::instance().playerLoggedIn(player));
}

TEST(PersonalJediTrialManagerTest, BattlemasterThresholdsApplyOnceInOrder) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	start(owner);
	auto trigger = makeActor("trial_blade_threshold_trigger");
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
			actorSpec("trial_blade_threshold_trigger", Role::PHASE_TRIGGER,
					EventType::BLADE_APPROACH_REACHED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, trigger, EventType::BLADE_APPROACH_REACHED));
	advanceBladeWave(owner, "trial_blade_threshold_technique",
			EventType::BLADE_TECHNIQUE_OBJECTIVE);
	advanceBladeWave(owner, "trial_blade_threshold_control",
			EventType::BLADE_CONTROL_OBJECTIVE);
	advanceBladeWave(owner, "trial_blade_threshold_endurance",
			EventType::BLADE_ENDURANCE_OBJECTIVE);
	ASSERT_EQ(Phase::BLADE_BATTLEMASTER, read(owner).phase);

	const String bossTemplate("custom_knight_trial_blade_battlemaster");
	auto boss = makeActor(bossTemplate);
	ActorSpec bossSpec = actorSpec(bossTemplate, Role::BLADE_BATTLEMASTER,
			EventType::BLADE_BOSS_DIED);
	bossSpec.team = Team::HOSTILE;
	bossSpec.allowedEvents |= eventMask(EventType::BLADE_HALF_HEALTH) |
			eventMask(EventType::BLADE_QUARTER_HEALTH);
	ASSERT_TRUE(Manager::instance().registerActor(owner, boss, bossSpec));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	boss->addSkillMod(SkillModManager::TEMPLATE,
			"private_pve_direct_damage_percent", 60, false);
	for (int attribute = 0; attribute < 9; ++attribute) {
		boss->setBaseHAM(attribute, 1000, false);
		boss->setHAM(attribute, 1000, false);
		boss->setMaxHAM(attribute, 1000, false);
	}
	boss->setHAM(CreatureAttribute::HEALTH, 500, false);
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorHealthThreshold(boss));
	EXPECT_EQ(1u, read(owner).bossActionMask);
	EXPECT_EQ(80, boss->getSkillMod("private_pve_direct_damage_percent"));
	EXPECT_EQ(ApplyCode::DUPLICATE_EVENT,
			Manager::instance().notifyActorHealthThreshold(boss));
	EXPECT_EQ(80, boss->getSkillMod("private_pve_direct_damage_percent"));

	boss->setHAM(CreatureAttribute::HEALTH, 250, false);
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorHealthThreshold(boss));
	EXPECT_EQ(3u, read(owner).bossActionMask);
	EXPECT_EQ(100, boss->getSkillMod("private_pve_direct_damage_percent"));
	EXPECT_EQ(ApplyCode::DUPLICATE_EVENT,
			Manager::instance().notifyActorHealthThreshold(boss));
	EXPECT_EQ(100, boss->getSkillMod("private_pve_direct_damage_percent"));
}

TEST(PersonalJediTrialManagerTest, RegisteredInteractionAdvancesOnlyExactOwnerActorAndTemplate) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	auto other = makePlayer();
	// Staff level alone is diagnostic metadata, not an active intervention.
	owner->getPlayerObject()->setAdminLevel(1);
	start(owner);
	const String templateName("trial_blade_approach");
	auto actor = makeActor(templateName);
	ASSERT_TRUE(Manager::instance().registerActor(owner, actor,
			actorSpec(templateName, Role::PHASE_TRIGGER, EventType::BLADE_APPROACH_REACHED)));

	EXPECT_EQ(ApplyCode::WRONG_OBJECTIVE,
			Manager::instance().notifyRegisteredInteraction(other, actor,
					EventType::BLADE_APPROACH_REACHED));
	EXPECT_EQ(ApplyCode::UNKNOWN_ACTOR,
			Manager::instance().notifyRegisteredInteraction(owner, actor,
					EventType::BLADE_TECHNIQUE_OBJECTIVE));
	EXPECT_EQ(Phase::BLADE_APPROACH, read(owner).phase);
	EXPECT_EQ(ApplyCode::ADVANCED,
			Manager::instance().notifyRegisteredInteraction(owner, actor,
					EventType::BLADE_APPROACH_REACHED));
	EXPECT_EQ(Phase::BLADE_TECHNIQUE, read(owner).phase);
	EXPECT_EQ(ApplyCode::WRONG_OBJECTIVE,
			Manager::instance().notifyRegisteredInteraction(owner, actor,
					EventType::BLADE_APPROACH_REACHED));
}

TEST(PersonalJediTrialManagerTest, ActiveAdminAbilityTransitionStickyPoisonsWithoutFinalHit) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	start(owner);
	owner->setPvpStatusBitmask(0, false);
	EXPECT_TRUE(Manager::instance().notifyAdminModeActivated(owner));
	const Snapshot poisoned = read(owner);
	EXPECT_EQ(Phase::NONE, poisoned.phase);
	EXPECT_EQ(RetryState::CLEANUP_PENDING, poisoned.retry);
	EXPECT_EQ(FailureReason::ADMIN_INTERVENTION, poisoned.failure);
	EXPECT_TRUE(poisoned.adminIntervened);
}

TEST(PersonalJediTrialManagerTest, RegisteredActorCombatAndSupportAreOwnerOnlyAndPhaseBound) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	auto stranger = makePlayer();
	auto ownerVehicle = makeVehicleProxy(owner);
	start(owner);
	const String hostileName("custom_knight_trial_blade_technique");
	auto trigger = makeActor("trial_blade_approach_trigger");
	placeForTest(owner);
	placeForTest(stranger);
	placeForTest(trigger);
	ActorSpec triggerSpec = actorSpec("trial_blade_approach_trigger", Role::PHASE_TRIGGER,
			EventType::BLADE_APPROACH_REACHED);
	triggerSpec.team = Team::OBJECTIVE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger, triggerSpec));
	EXPECT_FALSE(trigger->isAttackableBy(owner));
	EXPECT_FALSE(owner->isAttackableBy(trigger));
	EXPECT_EQ(EncounterAccess::NOT_REGISTERED,
			Manager::instance().evaluateSupport(owner, stranger));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, trigger, EventType::BLADE_APPROACH_REACHED));

	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 3));
	auto hostile = makeActor(hostileName);
	auto friendly = makeActor("trial_blade_friendly");
	auto wrongZone = makeActor("trial_blade_wrong_zone");
	placeForTest(hostile);
	placeForTest(friendly);
	placeForTest(wrongZone, secondaryTrialZone().zone);
	ActorSpec hostileSpec = actorSpec(hostileName, Role::WAVE_OBJECTIVE,
			EventType::BLADE_TECHNIQUE_OBJECTIVE, cohort);
	hostileSpec.team = Team::HOSTILE;
	ActorSpec friendlySpec = actorSpec("trial_blade_friendly", Role::WAVE_OBJECTIVE,
			EventType::BLADE_TECHNIQUE_OBJECTIVE, cohort);
	friendlySpec.team = Team::FRIENDLY;
	ActorSpec wrongZoneSpec = actorSpec("trial_blade_wrong_zone", Role::WAVE_OBJECTIVE,
			EventType::BLADE_TECHNIQUE_OBJECTIVE, cohort);
	ASSERT_TRUE(Manager::instance().registerActor(owner, hostile, hostileSpec));
	ASSERT_TRUE(Manager::instance().registerActor(owner, friendly, friendlySpec));
	ASSERT_TRUE(Manager::instance().registerActor(owner, wrongZone, wrongZoneSpec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	EXPECT_FALSE(hostile->isAttackableBy(owner));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));

	EXPECT_TRUE(hostile->isAttackableBy(owner));
	// Vlu keeps normal player/bounty combat permissions during a trial.
	EXPECT_EQ(EncounterAccess::NOT_REGISTERED,
			Manager::instance().evaluateAttack(owner, stranger));
	EXPECT_EQ(EncounterAccess::NOT_REGISTERED,
			Manager::instance().evaluateAttack(stranger, owner));
	EXPECT_TRUE(owner->isAttackableBy(hostile));
	EXPECT_FALSE(hostile->isAttackableBy(stranger));
	EXPECT_FALSE(stranger->isAttackableBy(hostile));
	EXPECT_FALSE(hostile->isAttackableBy(ownerVehicle));
	EXPECT_FALSE(ownerVehicle->isAttackableBy(hostile));
	EXPECT_TRUE(hostile->isAttackableBy(friendly));
	EXPECT_FALSE(hostile->isHealableBy(owner));
	EXPECT_FALSE(friendly->isDead());
	EXPECT_FALSE(friendly->isIncapacitated());
	EXPECT_FALSE(owner->isDead());
	EXPECT_FALSE(owner->isIncapacitated());
	EXPECT_EQ(friendly->getZoneUnsafe(), owner->getZoneUnsafe());
	EXPECT_EQ(EncounterAccess::ALLOW,
			Manager::instance().evaluateSupport(friendly, owner));
	EXPECT_TRUE(friendly->isHealableBy(owner));
	EXPECT_FALSE(friendly->isHealableBy(stranger));
	EXPECT_TRUE(owner->isHealableBy(owner));
	EXPECT_FALSE(owner->isHealableBy(stranger));
	EXPECT_FALSE(stranger->isHealableBy(owner));
	EXPECT_FALSE(stranger->isAttackableBy(owner));
	EXPECT_FALSE(owner->isAttackableBy(stranger));

	EXPECT_FALSE(wrongZone->isAttackableBy(owner));
	EXPECT_FALSE(wrongZone->isHealableBy(owner));

	auto unregisteredDedicated = makeActor("custom_knight_trial_blade_control");
	placeForTest(unregisteredDedicated);
	EXPECT_FALSE(unregisteredDedicated->isAttackableBy(owner));
	EXPECT_FALSE(owner->isAttackableBy(unregisteredDedicated));
}

TEST(PersonalJediTrialManagerTest, BladeClassifierRejectsDamageAndDotsButPreservesControlAndWeapons) {
	TrialCombatCommand direct("forceKnockdown2");
	direct.configure(true, CombatManager::RANDOM, 1500, 2500);
	EXPECT_TRUE(Manager::isOffensiveForceDamageCommand(&direct));

	TrialCombatCommand control("forceKnockdown3");
	control.configure(true, CombatManager::NONE, 0, 0, 0);
	EXPECT_FALSE(Manager::isOffensiveForceDamageCommand(&control));

	TrialCombatCommand drain("drainForce");
	drain.configure(true, CombatManager::NONE, 150, 250);
	EXPECT_FALSE(Manager::isOffensiveForceDamageCommand(&drain));

	TrialCombatCommand choke("forceChoke");
	choke.configure(true, CombatManager::NONE, 0, 0, 0);
	choke.addDamageDot();
	EXPECT_TRUE(Manager::isOffensiveForceDamageCommand(&choke));

	TrialCombatCommand saberThrow("saberThrow2");
	saberThrow.configure(false, CombatManager::RANDOM, 100, 200);
	EXPECT_FALSE(Manager::isOffensiveForceDamageCommand(&saberThrow));
}

TEST(PersonalJediTrialManagerTest, LoadedBladeCommandInventoryMatchesDamageSemantics) {
	if (std::getenv("BOSSMAN_PERSONAL_TRIAL_LOADED_COMMAND_TEST") == nullptr)
		GTEST_SKIP() << "requires the disposable loaded-content runtime";
	CommandConfigManager commandManager(nullptr);
	CommandList commands;
	CommandConfigManager::slashCommands = &commands;
	ASSERT_TRUE(commandManager.runString(
			"function StateEffect(t, et, dm, jm, c, s, l) "
			"return {effectType=t, defenderExclusionTimers=et, defenderStateDefenseModifiers=dm, "
			"defenderJediStateDefenseModifiers=jm, stateChance=c, stateStrength=s, stateLength=l} end "
			"function DotEffect(t, dm, pl, h, p, c, s, d, pp, sp) "
			"return {dotType=t, defenderStateDefenseModifers=dm, dotPool=pl, dotDamageofHit=h, "
			"dotPotency=p, dotChance=c, dotStrength=s, dotDuration=d, primaryPercent=pp or 100, "
			"secondaryPercent=sp or 100} end"));
	struct CommandSource { const char* name; const char* file; };
	const CommandSource allCommands[] = {
			{"defaultdroidattack", "defaultDroidAttack.lua"},
			{"forcechoke", "forceChoke.lua"}, {"forceknockdown1", "forceKnockdown1.lua"},
			{"forceknockdown2", "forceKnockdown2.lua"}, {"forceknockdown3", "forceKnockdown3.lua"},
			{"forcelightningsingle1", "forceLightningSingle1.lua"},
			{"forcelightningsingle2", "forceLightningSingle2.lua"},
			{"forcelightningcone1", "forceLightningCone1.lua"},
			{"forcelightningcone2", "forceLightningCone2.lua"},
			{"forcethrow1", "forceThrow1.lua"}, {"forcethrow2", "forceThrow2.lua"},
			{"mindblast1", "mindBlast1.lua"}, {"mindblast2", "mindBlast2.lua"},
			{"forceweaken1", "forceWeaken1.lua"}, {"forceweaken2", "forceWeaken2.lua"},
			{"forceintimidate1", "forceIntimidate1.lua"},
			{"forceintimidate2", "forceIntimidate2.lua"}, {"drainforce", "drainForce.lua"},
			{"saberthrow1", "saberThrow1.lua"}, {"saberthrow2", "saberThrow2.lua"}};
	for (const auto& source : allCommands) {
		ASSERT_NE(commandManager.createCommand(source.name), nullptr) << source.name;
		ASSERT_TRUE(commandManager.runFile(String("scripts/commands/") + source.file)) << source.file;
	}
	struct WeaponCommandSource { const char* name; const char* file; uint32_t weaponType; };
	const uint32_t generalWeapon = SharedWeaponObjectTemplate::RANGEDWEAPON +
			SharedWeaponObjectTemplate::MELEEWEAPON;
	const WeaponCommandSource npcCommands[] = {
		{"melee1hhit3", "melee1hHit3.lua", SharedWeaponObjectTemplate::ONEHANDMELEEWEAPON},
		{"polearmhit3", "polearmHit3.lua", SharedWeaponObjectTemplate::POLEARMWEAPON},
		{"actionshot2", "actionShot2.lua", SharedWeaponObjectTemplate::CARBINEWEAPON},
		{"headshot3", "headShot3.lua", SharedWeaponObjectTemplate::RIFLEWEAPON},
		{"healthshot2", "healthShot2.lua", SharedWeaponObjectTemplate::PISTOLWEAPON},
		{"flamecone1", "flameCone1.lua", SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON},
		{"flamecone2", "flameCone2.lua", SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON},
		{"flamesingle1", "flameSingle1.lua", SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON},
		{"flamesingle2", "flameSingle2.lua", SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON},
		{"firelightningsingle1", "fireLightningSingle1.lua", generalWeapon},
		{"bleedingshot", "bleedingShot.lua", generalWeapon},
		{"eyeshot", "eyeShot.lua", generalWeapon},
		{"knockdownfire", "knockdownFire.lua", generalWeapon},
		{"torsoshot", "torsoShot.lua", generalWeapon},
		{"confusionshot", "confusionShot.lua", generalWeapon}
	};
	for (const auto& source : npcCommands) {
		ASSERT_NE(commandManager.createCommand(source.name), nullptr) << source.name;
		ASSERT_TRUE(commandManager.runFile(String("scripts/commands/") + source.file)) << source.file;
		const QueueCommand* loaded = commands.getSlashCommand(source.name);
		ASSERT_NE(loaded, nullptr) << source.name;
		const auto* combat = dynamic_cast<const CombatQueueCommand*>(loaded);
		ASSERT_NE(combat, nullptr) << source.name;
		EXPECT_EQ(source.weaponType, combat->getWeaponType()) << source.name;
	}
	ASSERT_EQ(CommandConfigManager::ERROR_CODE, 0);
	for (const char* name : {"forcechoke", "forceknockdown2", "forcelightningsingle1",
			"forcelightningsingle2", "forcelightningcone1", "forcelightningcone2",
			"forcethrow1", "forcethrow2", "mindblast1", "mindblast2"}) {
		const QueueCommand* command = commands.getSlashCommand(name);
		ASSERT_NE(command, nullptr) << name;
		EXPECT_TRUE(Manager::isOffensiveForceDamageCommand(command)) << name;
	}
	for (const char* name : {"forceknockdown1", "forceknockdown3", "forceweaken1",
			"forceweaken2", "forceintimidate1", "forceintimidate2", "drainforce",
			"saberthrow1", "saberthrow2"}) {
		const QueueCommand* command = commands.getSlashCommand(name);
		ASSERT_NE(command, nullptr) << name;
		EXPECT_FALSE(Manager::isOffensiveForceDamageCommand(command)) << name;
	}

	struct WeaponAssetSource { const char* file; const char* expected; };
	const WeaponAssetSource weaponAssets[] = {
		{"scripts/object/weapon/melee/sword/sword_blade_ryyk.lua",
			"combat_meleespecialize_onehand"},
		{"scripts/object/weapon/melee/polearm/polearm_vibro_axe.lua",
			"combat_meleespecialize_polearm"},
		{"scripts/object/weapon/melee/axe/axe_heavy_duty.lua",
			"combat_meleespecialize_twohand"},
		{"scripts/object/weapon/ranged/carbine/carbine_e11.lua",
			"combat_rangedspecialize_carbine"},
		{"scripts/object/weapon/ranged/rifle/rifle_t21.lua",
			"combat_rangedspecialize_rifle"},
		{"scripts/object/weapon/ranged/pistol/pistol_dx2.lua",
			"combat_rangedspecialize_pistol"},
		{"scripts/object/weapon/ranged/rifle/rifle_flame_thrower.lua",
			"combat_rangedspecialize_heavy"},
		{"scripts/object/weapon/ranged/vehicle/vehicle_atst_ranged.lua",
			"combat_general"}
	};
	for (const auto& source : weaponAssets) {
		std::ifstream file(source.file);
		ASSERT_TRUE(file.good()) << source.file;
		std::ostringstream text;
		text << file.rdbuf();
		EXPECT_NE(std::string::npos, text.str().find(source.expected)) << source.file;
	}
}

TEST(PersonalJediTrialManagerTest, BladeRestrictionIsActiveOnlyAndLowerForceSeamFailsBeforeServerUse) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	TrialForceCommand damage("forceLightningSingle1");
	EXPECT_FALSE(Manager::instance().blocksBladeCommand(owner, &damage));
	start(owner);
	EXPECT_FALSE(Manager::instance().blocksBladeCommand(owner, &damage));
	const String triggerName("trial_blade_command_trigger");
	auto trigger = makeActor(triggerName);
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
			actorSpec(triggerName, Role::PHASE_TRIGGER, EventType::BLADE_APPROACH_REACHED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, trigger, EventType::BLADE_APPROACH_REACHED));
	EXPECT_TRUE(Manager::instance().blocksBladeCommand(owner, &damage));
	EXPECT_TRUE(damage.doCombatAction(owner, 0) == QueueCommand::GENERALERROR);
	EXPECT_TRUE(Manager::instance().notifyOwnerDefeated(owner, FailureReason::INCAPACITATED));
	EXPECT_FALSE(Manager::instance().blocksBladeCommand(owner, &damage));
	EXPECT_FALSE(Manager::instance().notifyOwnerDefeated(owner, FailureReason::PLAYER_DIED));
	EXPECT_EQ(FailureReason::INCAPACITATED, read(owner).failure);
}

TEST(PersonalJediTrialManagerTest, OffensiveForceRestrictionDoesNotLeakToLaterTrials) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	TrialForceCommand damage("forceLightningSingle1");
	for (uint8_t prefix : {1, 3, 4}) {
		auto owner = makePlayer();
		startAtTrial(owner, prefix);
		const EventType event = prefix == 1 ? EventType::HUNTER_APPROACH_REACHED :
				prefix == 3 ? EventType::SIEGE_DEPLOYED : EventType::ASCENSION_APPROACH_REACHED;
		const String name("trial_later_force_trigger");
		auto trigger = makeActor(name);
		ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
				actorSpec(name, Role::PHASE_TRIGGER, event)));
		ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(owner, trigger, event));
		const Snapshot current = read(owner);
		ASSERT_TRUE(Manager::isEncounterActivePhase(current.currentTrial, current.phase));
		EXPECT_FALSE(Manager::instance().blocksBladeCommand(owner, &damage));
		EXPECT_EQ(prefix, current.completedPrefix);
	}
}

TEST(PersonalJediTrialManagerTest, ReplayedCreditedDeathCannotInvalidateNextPhase) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	start(owner);
	const String triggerName("trial_replay_trigger");
	auto trigger = makeActor(triggerName);
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
			actorSpec(triggerName, Role::PHASE_TRIGGER, EventType::BLADE_APPROACH_REACHED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, trigger, EventType::BLADE_APPROACH_REACHED));
	const uint64_t cohort = nextID();
	const String name("trial_replay_wave_actor");
	auto actor = makeActor(name);
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 1));
	ActorSpec spec = actorSpec(name, Role::WAVE_OBJECTIVE, EventType::BLADE_TECHNIQUE_OBJECTIVE, cohort);
	spec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, actor, spec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	actor->setPosture(CreaturePosture::DEAD, false, false);
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyActorDestroyed(actor, owner, true));
	ASSERT_EQ(Phase::BLADE_CONTROL, read(owner).phase);
	const std::string before = encode(read(owner));
	for (unsigned replay = 0; replay < 4; ++replay) {
		EXPECT_EQ(ApplyCode::DUPLICATE_EVENT, Manager::instance().notifyActorDestroyed(actor, owner, true));
		EXPECT_EQ(before, encode(read(owner)));
	}
}

TEST(PersonalJediTrialManagerTest, RegisteredDeathsRequireDirectOwnerAndInvalidProxyFailsCohort) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	start(owner);
	const String triggerName("trial_blade_trigger");
	auto trigger = makeActor(triggerName);
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
			actorSpec(triggerName, Role::PHASE_TRIGGER, EventType::BLADE_APPROACH_REACHED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(owner,
			trigger, EventType::BLADE_APPROACH_REACHED));

	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 2));
	const String waveName("trial_blade_technique");
	auto first = makeActor(waveName);
	auto second = makeActor(waveName);
	const ActorSpec spec = actorSpec(waveName, Role::WAVE_OBJECTIVE,
			EventType::BLADE_TECHNIQUE_OBJECTIVE, cohort);
	ASSERT_TRUE(Manager::instance().registerActor(owner, first, spec));
	ASSERT_TRUE(Manager::instance().registerActor(owner, second, spec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	first->setPosture(CreaturePosture::DEAD, false, false);
	second->setPosture(CreaturePosture::DEAD, false, false);

	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorDestroyed(first, owner, true));
	EXPECT_EQ(Phase::BLADE_TECHNIQUE, read(owner).phase);
	auto pet = makeVehicleProxy(owner);
	EXPECT_EQ(ApplyCode::ATTEMPT_FAILED,
			Manager::instance().notifyActorDestroyed(second, pet, true));
	EXPECT_EQ(Phase::NONE, read(owner).phase);
	EXPECT_EQ(FailureReason::INVALID_EVENT, read(owner).failure);
}

TEST(PersonalJediTrialManagerTest, RegisteredDotDeathRequiresCurrentExactOwnerAuthority) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	placeForTest(owner);
	start(owner);
	auto trigger = makeActor("trial_blade_dot_trigger");
	placeForTest(trigger);
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
			actorSpec("trial_blade_dot_trigger", Role::PHASE_TRIGGER,
					EventType::BLADE_APPROACH_REACHED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, trigger, EventType::BLADE_APPROACH_REACHED));

	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 1));
	auto wave = makeActor("trial_blade_dot_wave");
	placeForTest(wave);
	ActorSpec waveSpec = actorSpec("trial_blade_dot_wave", Role::WAVE_OBJECTIVE,
			EventType::BLADE_TECHNIQUE_OBJECTIVE, cohort);
	waveSpec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, wave, waveSpec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	const RegisteredDamageOverTimeOrigin origin =
			Manager::instance().captureRegisteredDamageOverTimeOrigin(wave, owner);
	ASSERT_TRUE(origin.captured);
	EXPECT_EQ(owner->getObjectID(), origin.ownerID);
	EXPECT_EQ(wave->getObjectID(), origin.actorID);
	{
		ScopedRegisteredDamageOverTime authority(wave, owner, origin);
		ASSERT_TRUE(authority.mayApply());
		wave->setPosture(CreaturePosture::DEAD, false, false);
		EXPECT_EQ(ApplyCode::ADVANCED,
				Manager::instance().notifyActorDestroyed(wave, owner, false));
	}
	EXPECT_EQ(Phase::BLADE_CONTROL, read(owner).phase);

	// The queued old-generation tick is rejected after the phase transition,
	// and an unregistered ordinary-world tick remains outside this policy.
	ScopedRegisteredDamageOverTime stale(wave, owner, origin);
	EXPECT_FALSE(stale.mayApply());
	ScopedRegisteredDamageOverTime missingSource(wave, nullptr, origin);
	EXPECT_FALSE(missingSource.mayApply());
	auto ordinary = makeActor("ordinary_world_dot_target");
	placeForTest(ordinary);
	auto ordinaryAttacker = makePlayer();
	placeForTest(ordinaryAttacker);
	ScopedRegisteredDamageOverTime unrelated(ordinary, ordinaryAttacker);
	EXPECT_TRUE(unrelated.mayApply());
	auto unregisteredDedicated = makeActor("custom_knight_trial_blade_technique");
	ScopedRegisteredDamageOverTime missingDedicatedSource(
			unregisteredDedicated, nullptr);
	EXPECT_FALSE(missingDedicatedSource.mayApply());
}

TEST(PersonalJediTrialManagerTest, BystanderCannotAdvanceAndAdministrativeKillPoisonsBeforeDeath) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	auto bystander = makePlayer();
	start(owner);
	const String actorName("trial_blade_approach");
	auto actor = makeActor(actorName);
	ASSERT_TRUE(Manager::instance().registerActor(owner, actor,
			actorSpec(actorName, Role::PHASE_TRIGGER, EventType::BLADE_APPROACH_REACHED)));
	actor->setPosture(CreaturePosture::DEAD, false, false);
	EXPECT_EQ(ApplyCode::ATTEMPT_FAILED,
			Manager::instance().notifyActorDestroyed(actor, bystander, true));
	EXPECT_EQ(Phase::NONE, read(owner).phase);
	EXPECT_EQ(FailureReason::SPAWN_FAILED, read(owner).failure);

	auto adminOwner = makePlayer();
	start(adminOwner);
	auto adminActor = makeActor("trial_blade_admin_target");
	ASSERT_TRUE(Manager::instance().registerActor(adminOwner, adminActor,
			actorSpec("trial_blade_admin_target", Role::PHASE_TRIGGER,
					EventType::BLADE_APPROACH_REACHED)));
	EXPECT_EQ(ApplyCode::ADMIN_INVALIDATED,
			Manager::instance().notifyAdministrativeActorIntervention(adminActor));
	const Snapshot poisoned = read(adminOwner);
	EXPECT_EQ(Phase::NONE, poisoned.phase);
	EXPECT_EQ(RetryState::CLEANUP_PENDING, poisoned.retry);
	EXPECT_EQ(FailureReason::ADMIN_INTERVENTION, poisoned.failure);
}

TEST(PersonalJediTrialManagerTest, LoginAndLogoutPersistFailClosedRecoveryWithoutRewritingIdleState) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto loginPlayer = makePlayer();
	start(loginPlayer);
	EXPECT_EQ(LifecycleCode::RECOVERY_PENDING,
			Manager::instance().playerLoggedIn(loginPlayer));
	EXPECT_EQ(FailureReason::SERVER_RESTART, read(loginPlayer).failure);
	EXPECT_EQ(RetryState::CLEANUP_PENDING, read(loginPlayer).retry);

	auto logoutPlayer = makePlayer(false);
	start(logoutPlayer);
	EXPECT_EQ(LifecycleCode::RECOVERY_PENDING,
			Manager::instance().playerLoggedOut(logoutPlayer));
	EXPECT_EQ(FailureReason::LOGOUT, read(logoutPlayer).failure);
	EXPECT_EQ(RetryState::CLEANUP_PENDING, read(logoutPlayer).retry);
}

TEST(PersonalJediTrialManagerTest, ProductionWavePlanSealsBeforeBoundedExposure) {
	PhaseWavePlan plan;
	ASSERT_TRUE(plan.configure(Phase::BLADE_TECHNIQUE, 9, 3));
	for (uint64_t id = 101; id <= 108; ++id)
		ASSERT_TRUE(plan.addActor(id));
	EXPECT_FALSE(plan.sealed());
	EXPECT_TRUE(plan.beginNextWave().empty());
	ASSERT_TRUE(plan.addActor(109));
	ASSERT_TRUE(plan.sealed());
	EXPECT_FALSE(plan.addActor(110));

	for (uint64_t first : {101ULL, 104ULL, 107ULL}) {
		const auto wave = plan.beginNextWave();
		ASSERT_EQ(3u, wave.size());
		EXPECT_EQ(first, wave.front());
		EXPECT_TRUE(plan.beginNextWave().empty());
		for (uint64_t actorID : wave) {
			EXPECT_TRUE(plan.resolveActive(actorID));
			EXPECT_FALSE(plan.resolveActive(actorID));
		}
		EXPECT_TRUE(plan.waveCleared());
	}
	EXPECT_FALSE(plan.hasPendingWave());
	EXPECT_TRUE(plan.beginNextWave().empty());
}

TEST(PersonalJediTrialManagerTest, WavePublicationContentionRetriesAreBoundedAndResettable) {
	WavePublicationRetryBudget retry;
	for (uint32_t attempt = 0; attempt < WavePublicationRetryBudget::MAX_ATTEMPTS; ++attempt) {
		EXPECT_TRUE(retry.consume());
		EXPECT_EQ(attempt + 1, retry.used());
	}
	EXPECT_FALSE(retry.consume());
	EXPECT_EQ(WavePublicationRetryBudget::MAX_ATTEMPTS, retry.used());
	retry.reset();
	EXPECT_EQ(0u, retry.used());
	EXPECT_TRUE(retry.consume());
}

TEST(PersonalJediTrialManagerTest, SiegeSupportAndDeploymentHoldAreOwnerGenerationBound) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	auto stranger = makePlayer();
	startAtTrial(owner, 3);
	auto trigger = makeActor("siege_deploy_test");
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
			actorSpec("siege_deploy_test", Role::PHASE_TRIGGER, EventType::SIEGE_DEPLOYED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(owner, trigger, EventType::SIEGE_DEPLOYED));
	auto objective = makeActor("custom_knight_trial_siege_position");
	auto hostile = makeActor("custom_knight_trial_siege_assault");
	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 1));
	auto friendlySpec = actorSpec("custom_knight_trial_siege_position", Role::SIEGE_POSITION_1, EventType::SIEGE_POSITION_LOST);
	friendlySpec.team = Team::FRIENDLY;
	ASSERT_TRUE(Manager::instance().registerActor(owner, objective, friendlySpec));
	auto hostileSpec = actorSpec("custom_knight_trial_siege_assault", Role::WAVE_OBJECTIVE, EventType::SIEGE_ASSAULT_OBJECTIVE, cohort);
	hostileSpec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, hostile, hostileSpec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	for (auto creature : {owner.get(), stranger.get(), static_cast<CreatureObject*>(objective.get()), static_cast<CreatureObject*>(hostile.get())})
		placeForTest(creature);
	EXPECT_FALSE(Manager::instance().permitsSiegeForceSupport(objective, owner));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	EXPECT_TRUE(Manager::instance().permitsSiegeForceSupport(objective, owner));
	EXPECT_FALSE(Manager::instance().permitsSiegeForceSupport(objective, stranger));
	EXPECT_FALSE(Manager::instance().permitsSiegeForceSupport(hostile, owner));
	const auto current = read(owner);
	EXPECT_EQ(EncounterAccess::ALLOW, Manager::instance().evaluateAttack(objective, hostile));
	Manager::instance().holdSiegeDeployment(owner->getObjectID(), current.generation + 1, Time().getMiliTime() + 4000);
	EXPECT_EQ(EncounterAccess::ALLOW, Manager::instance().evaluateAttack(objective, hostile));
	Manager::instance().holdSiegeDeployment(owner->getObjectID(), current.generation, Time().getMiliTime() + 4000);
	EXPECT_EQ(EncounterAccess::DENY, Manager::instance().evaluateAttack(objective, hostile));
	EXPECT_EQ(EncounterAccess::ALLOW, Manager::instance().evaluateAttack(owner, hostile));
	EXPECT_TRUE(Manager::instance().permitsSiegeForceSupport(objective, owner));
	{
		ScopedRegisteredDamageOverTime dot(objective, hostile);
		EXPECT_FALSE(dot.mayApply());
	}
	Manager::instance().holdSiegeDeployment(owner->getObjectID(), current.generation, 0);
	EXPECT_EQ(EncounterAccess::ALLOW, Manager::instance().evaluateAttack(objective, hostile));
	objective->setPosture(CreaturePosture::DEAD, false, false);
	EXPECT_FALSE(Manager::instance().permitsSiegeForceSupport(objective, owner));
	Manager::instance().notifyWorldFailure(owner, current.generation, FailureReason::SPAWN_FAILED);
	EXPECT_FALSE(Manager::instance().permitsSiegeForceSupport(objective, owner));
}

TEST(PersonalJediTrialManagerTest, HunterIsolationStartsAfterApproachAndIncludesPause) {
	EXPECT_TRUE(WorldService::isTrialZoneAllowed(Trial::BLADE, "tatooine"));
	EXPECT_TRUE(WorldService::isTrialZoneAllowed(Trial::LOST_JEDI, "dathomir"));
	EXPECT_FALSE(WorldService::isTrialZoneAllowed(Trial::LOST_JEDI, "tatooine"));
	EXPECT_FALSE(Manager::isEncounterActivePhase(Trial::HUNTER, Phase::HUNTER_APPROACH));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::HUNTER, Phase::HUNTER_WARNING));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::HUNTER, Phase::HUNTER_MIXED));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::HUNTER, Phase::HUNTER_DROIDS));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::HUNTER, Phase::HUNTER_HEAVY));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::HUNTER, Phase::HUNTER_PAUSE));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::HUNTER, Phase::HUNTER_ELITE));
	EXPECT_FALSE(Manager::isEncounterActivePhase(Trial::LOST_JEDI, Phase::LOST_SEARCH));
	EXPECT_FALSE(Manager::isEncounterActivePhase(Trial::LOST_JEDI, Phase::LOST_CAMP));
	EXPECT_FALSE(Manager::isEncounterActivePhase(Trial::LOST_JEDI, Phase::LOST_RUIN));
	EXPECT_FALSE(Manager::isEncounterActivePhase(Trial::LOST_JEDI, Phase::LOST_DIALOGUE));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::LOST_JEDI, Phase::LOST_BRANCH));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::LOST_JEDI, Phase::LOST_GUARDIAN));
	EXPECT_FALSE(Manager::isEncounterActivePhase(Trial::SIEGE, Phase::SIEGE_DEPLOYMENT));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::SIEGE, Phase::SIEGE_ASSAULT));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::SIEGE, Phase::SIEGE_HEAVY));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::SIEGE, Phase::SIEGE_BREACH));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::SIEGE, Phase::SIEGE_COMMANDER));
	EXPECT_FALSE(Manager::isEncounterActivePhase(Trial::ASCENSION,
			Phase::ASCENSION_APPROACH));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::ASCENSION,
			Phase::ASCENSION_GUARDIANS));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::ASCENSION,
			Phase::ASCENSION_CHAMBER));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::ASCENSION,
			Phase::ASCENSION_ARTIFACT));
	EXPECT_TRUE(Manager::isEncounterActivePhase(Trial::ASCENSION,
			Phase::ASCENSION_REFLECTION));
}

TEST(PersonalJediTrialManagerTest, ProductionPhasePlansAreBoundedMixedAndProfileStable) {
	Snapshot snapshot;
	snapshot.currentTrial = Trial::BLADE;
	snapshot.phase = Phase::BLADE_TECHNIQUE;
	CombatPhasePlan plan;
	ASSERT_TRUE(buildCombatPhasePlan(snapshot, plan));
	EXPECT_EQ(9u, plan.totalActors);
	EXPECT_EQ(3u, plan.activeLimit);
	EXPECT_EQ(6, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_blade_technique_duelist"));
	EXPECT_EQ(3, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_blade_technique_striker"));

	snapshot.currentTrial = Trial::HUNTER;
	snapshot.phase = Phase::HUNTER_MIXED;
	ASSERT_TRUE(buildCombatPhasePlan(snapshot, plan));
	EXPECT_EQ(9u, plan.totalActors);
	EXPECT_EQ(3u, plan.activeLimit);
	EXPECT_EQ(3, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_hunter_melee"));
	EXPECT_EQ(6, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_hunter_ranged"));

	snapshot.phase = Phase::HUNTER_DROIDS;
	ASSERT_TRUE(buildCombatPhasePlan(snapshot, plan));
	EXPECT_EQ(3, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_hunter_tracker"));
	EXPECT_EQ(6, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_hunter_control_droid"));

	snapshot.phase = Phase::HUNTER_ELITE;
	for (uint8_t profile = 1; profile <= 3; ++profile) {
		snapshot.hunterProfile = profile;
		ASSERT_TRUE(buildCombatPhasePlan(snapshot, plan));
		ASSERT_EQ(1u, plan.actorTemplates.size());
		const char* expected = profile == 1 ? "custom_knight_trial_hunter_elite_saber" :
				profile == 2 ? "custom_knight_trial_hunter_elite_force" :
				"custom_knight_trial_hunter_elite_defense";
		EXPECT_EQ(expected, plan.actorTemplates.front());
	}
	snapshot.hunterProfile = 0;
	EXPECT_FALSE(buildCombatPhasePlan(snapshot, plan));

	snapshot.currentTrial = Trial::LOST_JEDI;
	snapshot.phase = Phase::LOST_BRANCH;
	for (uint8_t branch = 1; branch <= 3; ++branch) {
		snapshot.lostBranch = branch;
		ASSERT_TRUE(buildCombatPhasePlan(snapshot, plan));
		EXPECT_EQ(9u, plan.totalActors);
		EXPECT_EQ(3u, plan.activeLimit);
		if (branch == 1) {
			EXPECT_EQ(1, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
					"custom_knight_trial_lost_story_jedi"));
			EXPECT_EQ(2, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
					"custom_knight_trial_lost_aggressor"));
		}
	}
	snapshot.lostBranch = 0;
	EXPECT_FALSE(buildCombatPhasePlan(snapshot, plan));

	snapshot.currentTrial = Trial::SIEGE;
	snapshot.phase = Phase::SIEGE_HEAVY;
	ASSERT_TRUE(buildCombatPhasePlan(snapshot, plan));
	EXPECT_EQ(4, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_siege_walker"));
	EXPECT_EQ(8, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_siege_heavy"));
	snapshot.phase = Phase::SIEGE_BREACH;
	ASSERT_TRUE(buildCombatPhasePlan(snapshot, plan));
	EXPECT_EQ(2, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_siege_commander_guard"));
	EXPECT_EQ(6, std::count(plan.actorTemplates.begin(), plan.actorTemplates.end(),
			"custom_knight_trial_siege_breacher"));

	Snapshot excessive;
	excessive.currentTrial = Trial::BLADE;
	excessive.phase = Phase::BLADE_TECHNIQUE;
	ScopedStringConfig total("Core3.Jedi.PersonalTrials.BladeTechniqueActors", "64");
	ScopedStringConfig active("Core3.Jedi.PersonalTrials.BladeTechniqueActive", "1");
	EXPECT_FALSE(buildCombatPhasePlan(excessive, plan));
}

TEST(PersonalJediTrialManagerTest, ProductionManagerStartsHunterAfterVerifiedBladeCompletion) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	start(owner);
	auto trigger = makeActor("trial_blade_to_hunter_trigger");
	ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
			actorSpec("trial_blade_to_hunter_trigger", Role::PHASE_TRIGGER,
					EventType::BLADE_APPROACH_REACHED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, trigger, EventType::BLADE_APPROACH_REACHED));
	advanceBladeWave(owner, "trial_blade_to_hunter_technique",
			EventType::BLADE_TECHNIQUE_OBJECTIVE);
	advanceBladeWave(owner, "trial_blade_to_hunter_control",
			EventType::BLADE_CONTROL_OBJECTIVE);
	advanceBladeWave(owner, "trial_blade_to_hunter_endurance",
			EventType::BLADE_ENDURANCE_OBJECTIVE);

	const String bossName("custom_knight_trial_blade_battlemaster");
	auto boss = makeActor(bossName);
	ActorSpec spec = actorSpec(bossName, Role::BLADE_BATTLEMASTER,
			EventType::BLADE_BOSS_DIED);
	spec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, boss, spec));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	boss->setPosture(CreaturePosture::DEAD, false, false);
	ASSERT_EQ(ApplyCode::TRIAL_COMPLETED,
			Manager::instance().notifyActorDestroyed(boss, owner, true));
	const Snapshot completed = read(owner);
	EXPECT_EQ(1u, completed.completedPrefix);
	EXPECT_EQ(Trial::HUNTER, completed.currentTrial);
	EXPECT_EQ(Phase::NONE, completed.phase);
	Manager::instance().registry().invalidateOwner(owner->getObjectID(), completed.generation);

	std::string generation;
	ASSERT_EQ(StartCode::STARTED,
			Manager::instance().startAttempt(owner, 900000, generation));
	const Snapshot hunter = read(owner);
	EXPECT_EQ(Trial::HUNTER, hunter.currentTrial);
	EXPECT_EQ(Phase::HUNTER_APPROACH, hunter.phase);
	EXPECT_GE(hunter.hunterProfile, 1u);
	EXPECT_LE(hunter.hunterProfile, 3u);
	const uint8_t selectedProfile = hunter.hunterProfile;

	auto hunterTrigger = makeActor("trial_hunter_profile_trigger");
	ASSERT_TRUE(Manager::instance().registerActor(owner, hunterTrigger,
			actorSpec("trial_hunter_profile_trigger", Role::PHASE_TRIGGER,
					EventType::HUNTER_APPROACH_REACHED)));
	EXPECT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, hunterTrigger, EventType::HUNTER_APPROACH_REACHED));
	EXPECT_EQ(selectedProfile, read(owner).hunterProfile);
}

TEST(PersonalJediTrialManagerTest, SiegeCarryForwardRequiresExactPositionsAndSixDefenders) {
	ActorRegistry registry;
	Snapshot snapshot;
	snapshot.ownerID = 7001;
	snapshot.completedPrefix = 3;
	snapshot.currentTrial = Trial::SIEGE;
	snapshot.phase = Phase::SIEGE_ASSAULT;
	snapshot.generation = 91;
	snapshot.alignment = Alignment::LIGHT;
	snapshot.siegePositionMask = 7;
	snapshot.deadline = 900000;
	ASSERT_TRUE(validate(snapshot));

	auto record = [&](uint64_t actorID, Role role, uint64_t allowedEvents) {
		ActorRecord value;
		value.actorID = actorID;
		value.ownerID = snapshot.ownerID;
		value.generation = snapshot.generation;
		value.trial = snapshot.currentTrial;
		value.phase = snapshot.phase;
		value.team = Team::FRIENDLY;
		value.role = role;
		value.templateCRC = static_cast<uint32_t>(actorID);
		value.allowedEvents = allowedEvents;
		return value;
	};
	ASSERT_TRUE(registry.registerActor(record(7101, Role::SIEGE_POSITION_1,
			eventMask(EventType::SIEGE_POSITION_LOST))));
	ASSERT_TRUE(registry.registerActor(record(7102, Role::SIEGE_POSITION_2,
			eventMask(EventType::SIEGE_POSITION_LOST))));
	ASSERT_TRUE(registry.registerActor(record(7103, Role::SIEGE_POSITION_3,
			eventMask(EventType::SIEGE_POSITION_LOST))));
	for (uint64_t index = 0; index < 6; ++index)
		ASSERT_TRUE(registry.registerActor(record(7201 + index, Role::SIEGE_ALLY,
				eventMask(EventType::SIEGE_ASSAULT_OBJECTIVE))));

	EXPECT_FALSE(registry.advanceSiegePositions(snapshot.ownerID, snapshot.generation,
			Phase::SIEGE_ASSAULT, Phase::SIEGE_HEAVY, 6));
	Event lost{EventType::SIEGE_POSITION_LOST, 7101, snapshot.ownerID,
			snapshot.generation, 0};
	ASSERT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry, lost));
	ASSERT_EQ(6u, snapshot.siegePositionMask);
	ASSERT_TRUE(registry.advanceSiegePositions(snapshot.ownerID, snapshot.generation,
			Phase::SIEGE_ASSAULT, Phase::SIEGE_HEAVY, snapshot.siegePositionMask));

	ActorRecord carried;
	ASSERT_TRUE(registry.lookup(7102, carried));
	EXPECT_EQ(Phase::SIEGE_HEAVY, carried.phase);
	ASSERT_TRUE(registry.lookup(7206, carried));
	EXPECT_EQ(Phase::SIEGE_HEAVY, carried.phase);
	EXPECT_EQ(eventMask(EventType::SIEGE_HEAVY_OBJECTIVE), carried.allowedEvents);
	ASSERT_TRUE(registry.lookup(7101, carried));
	EXPECT_EQ(Phase::SIEGE_ASSAULT, carried.phase);
}

TEST(PersonalJediTrialManagerTest, ObservedSiegeCasualtiesDrainAcrossOnePhaseBoundary) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	startAtTrial(owner, 3);
	auto deployment = makeActor("siege_boundary_deployment");
	ASSERT_TRUE(Manager::instance().registerActor(owner, deployment,
			actorSpec("siege_boundary_deployment", Role::PHASE_TRIGGER,
					EventType::SIEGE_DEPLOYED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, deployment, EventType::SIEGE_DEPLOYED));
	ASSERT_EQ(Phase::SIEGE_ASSAULT, read(owner).phase);

	std::vector<Reference<AiAgent*>> positions;
	for (uint8_t index = 0; index < 3; ++index) {
		auto position = makeActor("custom_knight_trial_siege_position");
		ActorSpec spec = actorSpec("custom_knight_trial_siege_position",
				static_cast<Role>(static_cast<uint8_t>(Role::SIEGE_POSITION_1) + index),
				EventType::SIEGE_POSITION_LOST);
		spec.team = Team::FRIENDLY;
		ASSERT_TRUE(Manager::instance().registerActor(owner, position, spec));
		positions.push_back(position);
	}
	std::vector<Reference<AiAgent*>> allies;
	for (uint8_t index = 0; index < 6; ++index) {
		auto ally = makeActor("custom_knight_trial_siege_ally");
		ActorSpec spec = actorSpec("custom_knight_trial_siege_ally",
				Role::SIEGE_ALLY, EventType::SIEGE_ASSAULT_OBJECTIVE);
		spec.team = Team::FRIENDLY;
		ASSERT_TRUE(Manager::instance().registerActor(owner, ally, spec));
		allies.push_back(ally);
	}
	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 1));
	auto hostile = makeActor("custom_knight_trial_siege_assault");
	ActorSpec hostileSpec = actorSpec("custom_knight_trial_siege_assault",
			Role::WAVE_OBJECTIVE, EventType::SIEGE_ASSAULT_OBJECTIVE, cohort);
	hostileSpec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, hostile, hostileSpec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));

	// These deaths become visible while the final hostile callback is waiting
	// to advance the phase under the same owner serialization.
	ASSERT_TRUE(Manager::instance().observeActorDeathIntent(positions[0]));
	ASSERT_TRUE(Manager::instance().observeActorDeathIntent(allies[0]));
	positions[0]->setPosture(CreaturePosture::DEAD, false, false);
	allies[0]->setPosture(CreaturePosture::DEAD, false, false);
	hostile->setPosture(CreaturePosture::DEAD, false, false);
	ASSERT_EQ(ApplyCode::ADVANCED,
			Manager::instance().notifyActorDestroyed(hostile, owner, true));
	ASSERT_EQ(Phase::SIEGE_HEAVY, read(owner).phase);
	ASSERT_TRUE(Manager::instance().advanceSiegePositions(owner, Phase::SIEGE_ASSAULT));

	ActorRecord pendingPosition;
	ActorRecord pendingAlly;
	ASSERT_TRUE(Manager::instance().registry().lookup(
			positions[0]->getObjectID(), pendingPosition));
	ASSERT_TRUE(Manager::instance().registry().lookup(
			allies[0]->getObjectID(), pendingAlly));
	EXPECT_EQ(Phase::SIEGE_ASSAULT, pendingPosition.phase);
	EXPECT_EQ(Phase::SIEGE_ASSAULT, pendingAlly.phase);
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorDestroyed(allies[0], hostile, true));
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorDestroyed(positions[0], hostile, true));
	const Snapshot after = read(owner);
	EXPECT_EQ(Phase::SIEGE_HEAVY, after.phase);
	EXPECT_EQ(6u, after.siegePositionMask);
	ActorRecord survivor;
	ASSERT_TRUE(Manager::instance().registry().lookup(
			positions[1]->getObjectID(), survivor));
	EXPECT_EQ(Phase::SIEGE_HEAVY, survivor.phase);

	auto clearCurrentWave = [&](const char* templateName, EventType event,
			Phase expectedNextPhase) {
		const uint64_t nextCohort = nextID();
		ASSERT_TRUE(Manager::instance().beginCohort(owner, nextCohort, 1));
		auto nextHostile = makeActor(templateName);
		ActorSpec nextSpec = actorSpec(templateName, Role::WAVE_OBJECTIVE,
				event, nextCohort);
		nextSpec.team = Team::HOSTILE;
		ASSERT_TRUE(Manager::instance().registerActor(owner, nextHostile, nextSpec));
		ASSERT_TRUE(Manager::instance().sealCohort(owner, nextCohort));
		ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
		nextHostile->setPosture(CreaturePosture::DEAD, false, false);
		ASSERT_EQ(ApplyCode::ADVANCED,
				Manager::instance().notifyActorDestroyed(nextHostile, owner, true));
		ASSERT_EQ(expectedNextPhase, read(owner).phase);
	};

	// The dead Assault defender remains as an exact cleanup record. It must not
	// block either later carry, and it must never be re-armed or rephased.
	clearCurrentWave("custom_knight_trial_siege_heavy",
			EventType::SIEGE_HEAVY_OBJECTIVE, Phase::SIEGE_BREACH);
	ASSERT_TRUE(Manager::instance().advanceSiegePositions(owner, Phase::SIEGE_HEAVY));
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorDestroyed(allies[0], hostile, true));
	EXPECT_EQ(Phase::SIEGE_BREACH, read(owner).phase);
	EXPECT_EQ(FailureReason::NONE, read(owner).failure);
	clearCurrentWave("custom_knight_trial_siege_breach",
			EventType::SIEGE_BREACH_OBJECTIVE, Phase::SIEGE_COMMANDER);
	ASSERT_TRUE(Manager::instance().advanceSiegePositions(owner, Phase::SIEGE_BREACH));
	ActorRecord historicalCasualty;
	ASSERT_TRUE(Manager::instance().registry().lookup(
			allies[0]->getObjectID(), historicalCasualty));
	EXPECT_EQ(Phase::SIEGE_ASSAULT, historicalCasualty.phase);
	EXPECT_TRUE(historicalCasualty.deathObserved);
	EXPECT_TRUE(historicalCasualty.deathAuthorized);
	EXPECT_EQ(0u, historicalCasualty.consumedEvents);
	ASSERT_TRUE(Manager::instance().registry().lookup(
			allies[1]->getObjectID(), survivor));
	EXPECT_EQ(Phase::SIEGE_COMMANDER, survivor.phase);
}

TEST(PersonalJediTrialManagerTest, SiegeCommanderWaitsForObservedPositionDeathCallback) {
	ActorRegistry registry;
	Snapshot snapshot;
	snapshot.ownerID = 7301;
	snapshot.completedPrefix = 3;
	snapshot.currentTrial = Trial::SIEGE;
	snapshot.phase = Phase::SIEGE_COMMANDER;
	snapshot.generation = 92;
	snapshot.alignment = Alignment::LIGHT;
	snapshot.siegePositionMask = 7;
	snapshot.deadline = 900000;
	ASSERT_TRUE(validate(snapshot));

	auto record = [&](uint64_t actorID, Role role, Team team, EventType event) {
		ActorRecord value;
		value.actorID = actorID;
		value.ownerID = snapshot.ownerID;
		value.generation = snapshot.generation;
		value.trial = snapshot.currentTrial;
		value.phase = snapshot.phase;
		value.team = team;
		value.role = role;
		value.templateCRC = static_cast<uint32_t>(actorID);
		value.allowedEvents = eventMask(event);
		return value;
	};
	ASSERT_TRUE(registry.registerActor(record(7311, Role::SIEGE_POSITION_1,
			Team::FRIENDLY, EventType::SIEGE_POSITION_LOST)));
	ASSERT_TRUE(registry.registerActor(record(7312, Role::SIEGE_POSITION_2,
			Team::FRIENDLY, EventType::SIEGE_POSITION_LOST)));
	ASSERT_TRUE(registry.registerActor(record(7313, Role::SIEGE_POSITION_3,
			Team::FRIENDLY, EventType::SIEGE_POSITION_LOST)));
	ASSERT_TRUE(registry.registerActor(record(7399, Role::SIEGE_COMMANDER,
			Team::HOSTILE, EventType::SIEGE_COMMANDER_DIED)));

	ASSERT_TRUE(registry.observeDeath(7311, snapshot.ownerID, snapshot.generation));
	ASSERT_TRUE(registry.observeDeath(7399, snapshot.ownerID, snapshot.generation));
	ASSERT_TRUE(registry.authorizeObservedDeath(7399,
			snapshot.ownerID, snapshot.generation));
	const Event commander{EventType::SIEGE_COMMANDER_DIED, 7399,
			snapshot.ownerID, snapshot.generation, 0};
	EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry, commander));
	EXPECT_EQ(Phase::SIEGE_COMMANDER, snapshot.phase);
	EXPECT_EQ(3u, snapshot.completedPrefix);
	ActorRecord pendingCommander;
	ASSERT_TRUE(registry.lookup(7399, pendingCommander));
	EXPECT_EQ(0u, pendingCommander.consumedEvents);

	const Event position{EventType::SIEGE_POSITION_LOST, 7311,
			snapshot.ownerID, snapshot.generation, 0};
	EXPECT_EQ(ApplyCode::TRIAL_COMPLETED,
			applyRegisteredEvent(snapshot, registry, position));
	EXPECT_EQ(4u, snapshot.completedPrefix);
	EXPECT_EQ(Trial::ASCENSION, snapshot.currentTrial);
	EXPECT_EQ(Phase::NONE, snapshot.phase);
	ASSERT_TRUE(registry.lookup(7399, pendingCommander));
	EXPECT_NE(0u, pendingCommander.consumedEvents &
			eventMask(EventType::SIEGE_COMMANDER_DIED));
}

TEST(PersonalJediTrialManagerTest, ObservedLostAllyDeathDrainsAcrossGuardianBoundary) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	startAtTrial(owner, 2);
	auto advanceInteractive = [&](const char* name, EventType event, uint8_t choice = 0) {
		auto trigger = makeActor(name);
		ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
				actorSpec(name, Role::PHASE_TRIGGER, event)));
		ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
				owner, trigger, event, choice));
	};
	advanceInteractive("lost_boundary_search", EventType::LOST_SEARCH_CLUE);
	advanceInteractive("lost_boundary_camp", EventType::LOST_CAMP_CLUE);
	advanceInteractive("lost_boundary_ruin", EventType::LOST_RUIN_CLUE);
	advanceInteractive("lost_boundary_dialogue", EventType::LOST_DIALOGUE_CHOICE, 2);
	ASSERT_EQ(Phase::LOST_BRANCH, read(owner).phase);

	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 1));
	auto hostile = makeActor("custom_knight_trial_lost_corruption");
	ActorSpec hostileSpec = actorSpec("custom_knight_trial_lost_corruption",
			Role::WAVE_OBJECTIVE, EventType::LOST_BRANCH_RESOLVED, cohort);
	hostileSpec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, hostile, hostileSpec));
	auto ally = makeActor("custom_knight_trial_lost_ally");
	ActorSpec allySpec = actorSpec("custom_knight_trial_lost_ally", Role::LOST_ALLY,
			EventType::LOST_BRANCH_RESOLVED);
	allySpec.team = Team::FRIENDLY;
	ASSERT_TRUE(Manager::instance().registerActor(owner, ally, allySpec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));

	// DEAD becomes visible before the branch's final hostile callback advances
	// the snapshot. The later owner-serialized ally callback must be accepted as
	// that exact old-phase casualty without re-authorizing it in Guardian.
	ASSERT_TRUE(Manager::instance().observeActorDeathIntent(ally));
	ally->setPosture(CreaturePosture::DEAD, false, false);
	hostile->setPosture(CreaturePosture::DEAD, false, false);
	ASSERT_EQ(ApplyCode::ADVANCED,
			Manager::instance().notifyActorDestroyed(hostile, owner, true));
	ASSERT_EQ(Phase::LOST_GUARDIAN, read(owner).phase);
	ASSERT_TRUE(Manager::instance().advanceLostAlly(owner));
	ASSERT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorDestroyed(ally, hostile, true));
	EXPECT_EQ(Phase::LOST_GUARDIAN, read(owner).phase);
	ActorRecord drainedAlly;
	ASSERT_TRUE(Manager::instance().registry().lookup(ally->getObjectID(), drainedAlly));
	EXPECT_EQ(Phase::LOST_BRANCH, drainedAlly.phase);
	EXPECT_TRUE(drainedAlly.deathObserved);
	EXPECT_TRUE(drainedAlly.deathAuthorized);
}

TEST(PersonalJediTrialManagerTest, ProductionDeathIntentObservesOnlyExactRegisteredActorBeforeDead) {
	const String templateName("custom_knight_trial_siege_position");
	auto actor = makeActor(templateName);
	ActorRecord record;
	record.actorID = actor->getObjectID();
	record.ownerID = nextID();
	record.generation = 95;
	record.trial = Trial::SIEGE;
	record.phase = Phase::SIEGE_COMMANDER;
	record.team = Team::FRIENDLY;
	record.role = Role::SIEGE_POSITION_1;
	record.templateCRC = STRING_HASHCODE("custom_knight_trial_siege_position");
	record.allowedEvents = eventMask(EventType::SIEGE_POSITION_LOST);
	ASSERT_TRUE(Manager::instance().registry().registerActor(record));
	EXPECT_FALSE(actor->isDead());
	EXPECT_TRUE(Manager::instance().observeActorDeathIntent(actor));
	ActorRecord observed;
	ASSERT_TRUE(Manager::instance().registry().lookup(actor->getObjectID(), observed));
	EXPECT_TRUE(observed.deathObserved);
	EXPECT_FALSE(observed.deathAuthorized);

	auto unregistered = makeActor(templateName);
	EXPECT_FALSE(Manager::instance().observeActorDeathIntent(unregistered));
	Manager::instance().registry().invalidateOwner(record.ownerID, record.generation);
}

TEST(PersonalJediTrialManagerTest, SiegeCommanderDrainsEveryObservedPositionDeathBeforeCompletion) {
	auto runOrdering = [](bool thirdPositionSurvives) {
		ActorRegistry registry;
		Snapshot snapshot;
		snapshot.ownerID = thirdPositionSurvives ? 7401 : 7501;
		snapshot.completedPrefix = 3;
		snapshot.currentTrial = Trial::SIEGE;
		snapshot.phase = Phase::SIEGE_COMMANDER;
		snapshot.generation = thirdPositionSurvives ? 93 : 94;
		snapshot.alignment = Alignment::LIGHT;
		snapshot.siegePositionMask = 7;
		snapshot.deadline = 900000;
		ASSERT_TRUE(validate(snapshot));

		auto record = [&](uint64_t actorID, Role role, Team team, EventType event) {
			ActorRecord value;
			value.actorID = actorID;
			value.ownerID = snapshot.ownerID;
			value.generation = snapshot.generation;
			value.trial = Trial::SIEGE;
			value.phase = Phase::SIEGE_COMMANDER;
			value.team = team;
			value.role = role;
			value.templateCRC = static_cast<uint32_t>(actorID);
			value.allowedEvents = eventMask(event);
			return value;
		};
		const uint64_t firstID = snapshot.ownerID + 10;
		const uint64_t secondID = snapshot.ownerID + 11;
		const uint64_t thirdID = snapshot.ownerID + 12;
		const uint64_t commanderID = snapshot.ownerID + 99;
		ASSERT_TRUE(registry.registerActor(record(firstID, Role::SIEGE_POSITION_1,
				Team::FRIENDLY, EventType::SIEGE_POSITION_LOST)));
		ASSERT_TRUE(registry.registerActor(record(secondID, Role::SIEGE_POSITION_2,
				Team::FRIENDLY, EventType::SIEGE_POSITION_LOST)));
		ASSERT_TRUE(registry.registerActor(record(thirdID, Role::SIEGE_POSITION_3,
				Team::FRIENDLY, EventType::SIEGE_POSITION_LOST)));
		ASSERT_TRUE(registry.registerActor(record(commanderID, Role::SIEGE_COMMANDER,
				Team::HOSTILE, EventType::SIEGE_COMMANDER_DIED)));

		if (!thirdPositionSurvives) {
			const Event earlierLoss{EventType::SIEGE_POSITION_LOST, thirdID,
					snapshot.ownerID, snapshot.generation, 0};
			ASSERT_EQ(ApplyCode::UPDATED,
					applyRegisteredEvent(snapshot, registry, earlierLoss));
			ASSERT_EQ(3u, snapshot.siegePositionMask);
		}
		ASSERT_TRUE(registry.observeDeath(firstID, snapshot.ownerID, snapshot.generation));
		ASSERT_TRUE(registry.observeDeath(secondID, snapshot.ownerID, snapshot.generation));
		ASSERT_TRUE(registry.observeDeath(commanderID, snapshot.ownerID, snapshot.generation));
		ASSERT_TRUE(registry.authorizeObservedDeath(commanderID,
				snapshot.ownerID, snapshot.generation));
		const Event commander{EventType::SIEGE_COMMANDER_DIED, commanderID,
				snapshot.ownerID, snapshot.generation, 0};
		ASSERT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry, commander));

		const Event firstLoss{EventType::SIEGE_POSITION_LOST, firstID,
				snapshot.ownerID, snapshot.generation, 0};
		ASSERT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry, firstLoss));
		EXPECT_EQ(3u, snapshot.completedPrefix);
		EXPECT_EQ(Phase::SIEGE_COMMANDER, snapshot.phase);

		const Event secondLoss{EventType::SIEGE_POSITION_LOST, secondID,
				snapshot.ownerID, snapshot.generation, 0};
		const ApplyCode finalResult = applyRegisteredEvent(snapshot, registry, secondLoss);
		if (thirdPositionSurvives) {
			EXPECT_EQ(ApplyCode::TRIAL_COMPLETED, finalResult);
			EXPECT_EQ(4u, snapshot.completedPrefix);
			EXPECT_EQ(Trial::ASCENSION, snapshot.currentTrial);
		} else {
			EXPECT_EQ(ApplyCode::ATTEMPT_FAILED, finalResult);
			EXPECT_EQ(3u, snapshot.completedPrefix);
			EXPECT_EQ(FailureReason::ALL_POSITIONS_LOST, snapshot.failure);
		}
	};
	runOrdering(true);
	runOrdering(false);
}

TEST(PersonalJediTrialManagerTest, LostFriendlyWaveCreditUsesPhaseParticipationButGuardianIsStrict) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	startAtTrial(owner, 2);

	auto advanceInteractive = [&](const char* name, EventType event, uint8_t choice = 0) {
		auto trigger = makeActor(name);
		ASSERT_TRUE(Manager::instance().registerActor(owner, trigger,
				actorSpec(name, Role::PHASE_TRIGGER, event)));
		ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
				owner, trigger, event, choice));
	};
	advanceInteractive("lost_search_fixture", EventType::LOST_SEARCH_CLUE);
	advanceInteractive("lost_camp_fixture", EventType::LOST_CAMP_CLUE);
	advanceInteractive("lost_ruin_fixture", EventType::LOST_RUIN_CLUE);
	advanceInteractive("lost_dialogue_fixture", EventType::LOST_DIALOGUE_CHOICE, 2);
	ASSERT_EQ(Phase::LOST_BRANCH, read(owner).phase);
	ASSERT_EQ(2u, read(owner).lostBranch);
	TrialForceCommand damage("forceLightningSingle1");
	EXPECT_FALSE(Manager::instance().blocksBladeCommand(owner, &damage));

	const uint64_t cohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(owner, cohort, 2));
	const String hostileName("custom_knight_trial_lost_corruption");
	auto hostile = makeActor(hostileName);
	auto untouchedHostile = makeActor(hostileName);
	ActorSpec hostileSpec = actorSpec(hostileName, Role::WAVE_OBJECTIVE,
			EventType::LOST_BRANCH_RESOLVED, cohort);
	hostileSpec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, hostile, hostileSpec));
	ASSERT_TRUE(Manager::instance().registerActor(owner, untouchedHostile, hostileSpec));
	const String allyName("custom_knight_trial_lost_ally");
	auto ally = makeActor(allyName);
	ActorSpec allySpec = actorSpec(allyName, Role::LOST_ALLY,
			EventType::LOST_BRANCH_RESOLVED);
	allySpec.team = Team::FRIENDLY;
	ASSERT_TRUE(Manager::instance().registerActor(owner, ally, allySpec));
	ASSERT_TRUE(Manager::instance().sealCohort(owner, cohort));
	placeForTest(owner);
	placeForTest(hostile);
	placeForTest(untouchedHostile);
	placeForTest(ally);
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	ASSERT_EQ(EncounterAccess::ALLOW,
			Manager::instance().evaluateAttack(hostile, owner));
	hostile->setMaxHAM(CreatureAttribute::HEALTH, 100, false);
	hostile->setHAM(CreatureAttribute::HEALTH, 100, false);
	hostile->inflictDamage(owner, CreatureAttribute::HEALTH, 1.f,
			false, false, true);
	EXPECT_EQ(99, hostile->getHAM(CreatureAttribute::HEALTH));
	untouchedHostile->setPosture(CreaturePosture::DEAD, false, false);
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorDestroyed(untouchedHostile, ally, true));
	hostile->setPosture(CreaturePosture::DEAD, false, false);
	EXPECT_EQ(ApplyCode::ADVANCED,
			Manager::instance().notifyActorDestroyed(hostile, owner, true));
	EXPECT_EQ(Phase::LOST_GUARDIAN, read(owner).phase);
	ASSERT_TRUE(Manager::instance().advanceLostAlly(owner));
	ActorRecord carriedAlly;
	ASSERT_TRUE(Manager::instance().registry().lookup(ally->getObjectID(), carriedAlly));
	EXPECT_EQ(Phase::LOST_GUARDIAN, carriedAlly.phase);

	const String guardianName("custom_knight_trial_lost_guardian");
	auto guardian = makeActor(guardianName);
	placeForTest(guardian);
	ActorSpec guardianSpec = actorSpec(guardianName, Role::LOST_GUARDIAN,
			EventType::LOST_GUARDIAN_DIED);
	guardianSpec.team = Team::HOSTILE;
	ASSERT_TRUE(Manager::instance().registerActor(owner, guardian, guardianSpec));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	ASSERT_EQ(EncounterAccess::ALLOW,
			Manager::instance().evaluateAttack(guardian, owner));
	guardian->setPosture(CreaturePosture::DEAD, false, false);
	EXPECT_EQ(ApplyCode::ATTEMPT_FAILED,
			Manager::instance().notifyActorDestroyed(guardian, ally, true));
	EXPECT_EQ(FailureReason::INVALID_EVENT, read(owner).failure);

	auto rejectedOwner = makePlayer();
	startAtTrial(rejectedOwner, 2);
	auto rejectedAdvance = [&](const char* name, EventType event, uint8_t choice = 0) {
		auto trigger = makeActor(name);
		ASSERT_TRUE(Manager::instance().registerActor(rejectedOwner, trigger,
				actorSpec(name, Role::PHASE_TRIGGER, event)));
		ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
				rejectedOwner, trigger, event, choice));
	};
	rejectedAdvance("lost_search_rejected", EventType::LOST_SEARCH_CLUE);
	rejectedAdvance("lost_camp_rejected", EventType::LOST_CAMP_CLUE);
	rejectedAdvance("lost_ruin_rejected", EventType::LOST_RUIN_CLUE);
	rejectedAdvance("lost_dialogue_rejected", EventType::LOST_DIALOGUE_CHOICE, 2);
	const uint64_t rejectedCohort = nextID();
	ASSERT_TRUE(Manager::instance().beginCohort(rejectedOwner, rejectedCohort, 1));
	auto rejectedHostile = makeActor(hostileName);
	hostileSpec.cohortID = rejectedCohort;
	ASSERT_TRUE(Manager::instance().registerActor(rejectedOwner, rejectedHostile, hostileSpec));
	auto rejectedAlly = makeActor(allyName);
	ASSERT_TRUE(Manager::instance().registerActor(rejectedOwner, rejectedAlly, allySpec));
	ASSERT_TRUE(Manager::instance().sealCohort(rejectedOwner, rejectedCohort));
	placeForTest(rejectedOwner);
	placeForTest(rejectedHostile);
	placeForTest(rejectedAlly);
	ASSERT_TRUE(Manager::instance().armCurrentPhase(rejectedOwner));
	// Permission/UI evaluation alone is not participation evidence.
	ASSERT_EQ(EncounterAccess::ALLOW,
			Manager::instance().evaluateAttack(rejectedHostile, rejectedOwner));
	rejectedHostile->setPosture(CreaturePosture::DEAD, false, false);
	EXPECT_EQ(ApplyCode::ATTEMPT_FAILED,
			Manager::instance().notifyActorDestroyed(rejectedHostile, rejectedAlly, true));
	EXPECT_EQ(FailureReason::INVALID_EVENT, read(rejectedOwner).failure);
}

TEST(PersonalJediTrialManagerTest, AscensionGuardiansAllowEveryOrderBeforeChamberAndReflection) {
	const uint8_t orders[6][3] = {
		{0, 1, 2}, {0, 2, 1}, {1, 0, 2},
		{1, 2, 0}, {2, 0, 1}, {2, 1, 0}
	};
	for (const auto& order : orders) {
		ActorRegistry registry;
		Snapshot snapshot;
		snapshot.ownerID = nextID();
		snapshot.completedPrefix = 4;
		snapshot.currentTrial = Trial::ASCENSION;
		snapshot.phase = Phase::ASCENSION_GUARDIANS;
		snapshot.generation = nextID();
		snapshot.alignment = Alignment::LIGHT;
		snapshot.deadline = 900000;
		ASSERT_TRUE(validate(snapshot));
		uint64_t guardianIDs[3] = {nextID(), nextID(), nextID()};
		const Role roles[3] = {Role::ASCENSION_GUARDIAN_1,
				Role::ASCENSION_GUARDIAN_2, Role::ASCENSION_GUARDIAN_3};
		for (size_t index = 0; index < 3; ++index) {
			ActorRecord guardian;
			guardian.actorID = guardianIDs[index];
			guardian.ownerID = snapshot.ownerID;
			guardian.generation = snapshot.generation;
			guardian.trial = Trial::ASCENSION;
			guardian.phase = Phase::ASCENSION_GUARDIANS;
			guardian.team = Team::HOSTILE;
			guardian.role = roles[index];
			guardian.templateCRC = static_cast<uint32_t>(guardian.actorID);
			guardian.allowedEvents = eventMask(EventType::ASCENSION_GUARDIAN_DIED);
			if (guardian.role == Role::ASCENSION_GUARDIAN_3)
				guardian.allowedEvents |=
						eventMask(EventType::ASCENSION_RESOLVE_LOW_HEALTH);
			ASSERT_TRUE(registry.registerActor(guardian));
		}
		EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_RESOLVE_LOW_HEALTH, guardianIDs[2],
					snapshot.ownerID, snapshot.generation, 0}));
		EXPECT_EQ(ApplyCode::DUPLICATE_EVENT, applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_RESOLVE_LOW_HEALTH, guardianIDs[2],
					snapshot.ownerID, snapshot.generation, 0}));
		EXPECT_EQ(Phase::ASCENSION_GUARDIANS, snapshot.phase);
		for (size_t step = 0; step < 3; ++step) {
			const uint8_t index = order[step];
			const ApplyCode result = applyRegisteredEvent(snapshot, registry,
					Event{EventType::ASCENSION_GUARDIAN_DIED, guardianIDs[index],
						snapshot.ownerID, snapshot.generation, 0});
			EXPECT_EQ(step == 2 ? ApplyCode::ADVANCED : ApplyCode::UPDATED, result);
			EXPECT_EQ(step == 2 ? Phase::ASCENSION_CHAMBER :
					Phase::ASCENSION_GUARDIANS, snapshot.phase);
			if (step == 0) {
				EXPECT_EQ(ApplyCode::DUPLICATE_EVENT,
						applyRegisteredEvent(snapshot, registry,
								Event{EventType::ASCENSION_GUARDIAN_DIED,
									guardianIDs[index], snapshot.ownerID,
									snapshot.generation, 0}));
			}
		}
		EXPECT_EQ(7u, snapshot.guardianMask);

		auto registerObjective = [&](uint64_t actorID, Phase phase, Role role,
				EventType event) {
			ActorRecord record;
			record.actorID = actorID;
			record.ownerID = snapshot.ownerID;
			record.generation = snapshot.generation;
			record.trial = Trial::ASCENSION;
			record.phase = phase;
			record.team = role == Role::ASCENSION_REFLECTION ? Team::HOSTILE :
					Team::OBJECTIVE;
			record.role = role;
			record.templateCRC = static_cast<uint32_t>(actorID);
			record.allowedEvents = eventMask(event);
			if (role == Role::ASCENSION_REFLECTION)
				record.allowedEvents |= eventMask(EventType::ASCENSION_REFLECTION_HEAL);
			ASSERT_TRUE(registry.registerActor(record));
		};
		const uint64_t chamberID = nextID();
		registerObjective(chamberID, Phase::ASCENSION_CHAMBER,
				Role::PHASE_TRIGGER, EventType::ASCENSION_CHAMBER_ENTERED);
		ASSERT_EQ(ApplyCode::ADVANCED, applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_CHAMBER_ENTERED, chamberID,
					snapshot.ownerID, snapshot.generation, 0}));
		const uint64_t artifactID = nextID();
		registerObjective(artifactID, Phase::ASCENSION_ARTIFACT,
				Role::ASCENSION_ARTIFACT, EventType::ASCENSION_ARTIFACT_USED);
		ASSERT_EQ(ApplyCode::ADVANCED, applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_ARTIFACT_USED, artifactID,
					snapshot.ownerID, snapshot.generation, 0}));
		const uint64_t reflectionID = nextID();
		registerObjective(reflectionID, Phase::ASCENSION_REFLECTION,
				Role::ASCENSION_REFLECTION, EventType::ASCENSION_REFLECTION_DIED);
		EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_REFLECTION_HEAL, reflectionID,
					snapshot.ownerID, snapshot.generation, 0}));
		EXPECT_EQ(ApplyCode::DUPLICATE_EVENT, applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_REFLECTION_HEAL, reflectionID,
					snapshot.ownerID, snapshot.generation, 0}));
		EXPECT_EQ(ApplyCode::AWAITING_SHRINE, applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_REFLECTION_DIED, reflectionID,
					snapshot.ownerID, snapshot.generation, 0}));
		EXPECT_EQ(5u, snapshot.completedPrefix);
		EXPECT_EQ(Phase::NONE, snapshot.phase);
		EXPECT_EQ(FinalState::AWAITING_SHRINE, snapshot.finalState);
	}
}

TEST(PersonalJediTrialManagerTest, AscensionManagerRequiresThreeExactGuardiansAndFinalReflection) {
	ScopedTrialMode mode("NATIVE_PERSONAL_TRIALS");
	auto owner = makePlayer();
	startAtTrial(owner, 4);
	ASSERT_EQ(Phase::ASCENSION_APPROACH, read(owner).phase);
	auto approach = makeActor("ascension_approach_fixture");
	ASSERT_TRUE(Manager::instance().registerActor(owner, approach,
			actorSpec("ascension_approach_fixture", Role::PHASE_TRIGGER,
					EventType::ASCENSION_APPROACH_REACHED)));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, approach, EventType::ASCENSION_APPROACH_REACHED));

	const char* names[3] = {
		"custom_knight_trial_ascension_guardian_technique",
		"custom_knight_trial_ascension_guardian_control",
		"custom_knight_trial_ascension_guardian_endurance"
	};
	const Role roles[3] = {Role::ASCENSION_GUARDIAN_1,
			Role::ASCENSION_GUARDIAN_2, Role::ASCENSION_GUARDIAN_3};
	Reference<AiAgent*> guardians[3];
	for (size_t index = 0; index < 3; ++index) {
		guardians[index] = makeActor(names[index]);
		ActorSpec spec = actorSpec(names[index], roles[index],
				EventType::ASCENSION_GUARDIAN_DIED);
		spec.team = Team::HOSTILE;
		if (roles[index] == Role::ASCENSION_GUARDIAN_3)
			spec.allowedEvents |= eventMask(EventType::ASCENSION_RESOLVE_LOW_HEALTH);
		ASSERT_TRUE(Manager::instance().registerActor(owner, guardians[index], spec));
		placeForTest(guardians[index]);
	}
	placeForTest(owner);
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	for (int attribute = 0; attribute < 9; ++attribute) {
		guardians[2]->setBaseHAM(attribute, 1000, false);
		guardians[2]->setHAM(attribute, 1000, false);
		guardians[2]->setMaxHAM(attribute, 1000, false);
	}
	guardians[2]->setHAM(CreatureAttribute::HEALTH, 333, false);
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorHealthThreshold(guardians[2]));
	EXPECT_EQ(30, guardians[2]->getSkillMod("private_pve_direct_damage_percent"));
	EXPECT_EQ(ApplyCode::DUPLICATE_EVENT,
			Manager::instance().notifyActorHealthThreshold(guardians[2]));
	EXPECT_EQ(30, guardians[2]->getSkillMod("private_pve_direct_damage_percent"));
	EXPECT_FALSE(Manager::instance().usesTerminalDeathPresentation(guardians[2]));
	const uint8_t order[3] = {2, 0, 1};
	for (size_t step = 0; step < 3; ++step) {
		auto guardian = guardians[order[step]];
		ASSERT_EQ(EncounterAccess::ALLOW,
				Manager::instance().evaluateAttack(guardian, owner));
		guardian->setPosture(CreaturePosture::DEAD, false, false);
		EXPECT_EQ(step == 2 ? ApplyCode::ADVANCED : ApplyCode::UPDATED,
				Manager::instance().notifyActorDestroyed(guardian, owner, true));
	}
	ASSERT_EQ(Phase::ASCENSION_CHAMBER, read(owner).phase);
	ASSERT_EQ(7u, read(owner).guardianMask);

	auto chamber = makeActor("ascension_chamber_fixture");
	ASSERT_TRUE(Manager::instance().registerActor(owner, chamber,
			actorSpec("ascension_chamber_fixture", Role::PHASE_TRIGGER,
					EventType::ASCENSION_CHAMBER_ENTERED)));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, chamber, EventType::ASCENSION_CHAMBER_ENTERED));
	ASSERT_EQ(Phase::ASCENSION_ARTIFACT, read(owner).phase);

	auto artifact = makeActor("ascension_artifact_fixture");
	ASSERT_TRUE(Manager::instance().registerActor(owner, artifact,
			actorSpec("ascension_artifact_fixture", Role::ASCENSION_ARTIFACT,
					EventType::ASCENSION_ARTIFACT_USED)));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	ASSERT_EQ(ApplyCode::ADVANCED, Manager::instance().notifyRegisteredInteraction(
			owner, artifact, EventType::ASCENSION_ARTIFACT_USED));
	ASSERT_EQ(Phase::ASCENSION_REFLECTION, read(owner).phase);

	const String reflectionName("custom_knight_trial_ascension_reflection_dark");
	auto reflection = makeActor(reflectionName);
	ActorSpec reflectionSpec = actorSpec(reflectionName, Role::ASCENSION_REFLECTION,
			EventType::ASCENSION_REFLECTION_DIED);
	reflectionSpec.team = Team::HOSTILE;
	reflectionSpec.allowedEvents |= eventMask(EventType::ASCENSION_REFLECTION_HEAL);
	ASSERT_TRUE(Manager::instance().registerActor(owner, reflection, reflectionSpec));
	ASSERT_TRUE(Manager::instance().armCurrentPhase(owner));
	placeForTest(reflection);
	for (int attribute = 0; attribute < 9; ++attribute) {
		reflection->setBaseHAM(attribute, 1000, false);
		reflection->setHAM(attribute, 1000, false);
		reflection->setMaxHAM(attribute, 1000, false);
	}
	reflection->setHAM(CreatureAttribute::HEALTH, 500, false);
	reflection->setPosture(CreaturePosture::INCAPACITATED, false, false);
	EXPECT_EQ(ApplyCode::UNKNOWN_ACTOR,
			Manager::instance().notifyActorHealthThreshold(reflection));
	EXPECT_EQ(500, reflection->getHAM(CreatureAttribute::HEALTH));
	reflection->setPosture(CreaturePosture::UPRIGHT, false, false);
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorHealthThreshold(reflection));
	EXPECT_EQ(700, reflection->getHAM(CreatureAttribute::HEALTH));
	reflection->setHAM(CreatureAttribute::HEALTH, 400, false);
	EXPECT_EQ(ApplyCode::DUPLICATE_EVENT,
			Manager::instance().notifyActorHealthThreshold(reflection));
	EXPECT_EQ(400, reflection->getHAM(CreatureAttribute::HEALTH));
	reflection->setHAM(CreatureAttribute::HEALTH, 0, false);
	EXPECT_EQ(ApplyCode::UPDATED,
			Manager::instance().notifyActorHealthThreshold(reflection));
	EXPECT_EQ(0, reflection->getHAM(CreatureAttribute::HEALTH));
	EXPECT_FALSE(Manager::instance().usesTerminalDeathPresentation(reflection));
	ASSERT_TRUE(Manager::instance().observeActorDeathIntent(reflection));
	EXPECT_TRUE(Manager::instance().shouldSuppressTerminalPosturePublication(reflection));
	reflection->setPosture(CreaturePosture::DEAD, false, false);
	EXPECT_EQ(ApplyCode::AWAITING_SHRINE,
			Manager::instance().notifyActorDestroyed(reflection, owner, true));
	EXPECT_EQ(5u, read(owner).completedPrefix);
	EXPECT_EQ(FinalState::AWAITING_SHRINE, read(owner).finalState);
	ASSERT_TRUE(Manager::instance().usesTerminalDeathPresentation(reflection));
	EXPECT_EQ(CreaturePosture::DEAD, reflection->getPosture());
	EXPECT_EQ(CreaturePosture::UPRIGHT,
			PersonalJediTrials::combatPresentationPosture(reflection));
	std::atomic<int> postureNotifications(0);
	std::atomic<uint64_t> observedPosture(0);
	Reference<LambdaObserver*> postureObserver = new LambdaObserver(
			new LambdaObserverFunction(
					[&postureNotifications, &observedPosture](uint32 eventType,
							Observable*, ManagedObject*, uint64 arg2) -> int {
						if (eventType == ObserverEventType::POSTURECHANGED) {
							observedPosture.store(arg2);
							postureNotifications.fetch_add(1);
						}
						return 0;
					}, "AscensionTerminalPostureObserver"));
	reflection->registerObserver(ObserverEventType::POSTURECHANGED,
			postureObserver);
	reflection->setCurrentSpeed(4.f);
	reflection->updatePostures(false);
	EXPECT_FLOAT_EQ(0.f, reflection->getCurrentSpeed());
	EXPECT_EQ(1, postureNotifications.load());
	EXPECT_EQ(static_cast<uint64_t>(CreaturePosture::DEAD),
			observedPosture.load());
	EXPECT_EQ(CreaturePosture::DEAD, reflection->getPosture());
	EXPECT_NE(reflection->getPosture(),
			PersonalJediTrials::combatPresentationPosture(reflection));

	CombatAction defenderPacket(owner, reflection, 0x01020304, 1, 0, 0);
	ASSERT_GT(defenderPacket.size(), 59);
	EXPECT_EQ(CreaturePosture::UPRIGHT,
			static_cast<uint8_t>(defenderPacket.getBuffer()[59]));
	CombatAction actorPacket(reflection, 0x01020304);
	ASSERT_GT(actorPacket.size(), 46);
	EXPECT_EQ(CreaturePosture::UPRIGHT,
			static_cast<uint8_t>(actorPacket.getBuffer()[46]));
	auto ordinary = makeActor("rancor");
	ordinary->setPosture(CreaturePosture::DEAD, false, false);
	CombatAction ordinaryPacket(owner, ordinary, 0x01020304, 1, 0, 0);
	ASSERT_GT(ordinaryPacket.size(), 59);
	EXPECT_EQ(CreaturePosture::DEAD,
			static_cast<uint8_t>(ordinaryPacket.getBuffer()[59]));
	ordinaryPacket.addDefender(reflection, 1);
	ASSERT_GT(ordinaryPacket.size(), 70);
	EXPECT_EQ(CreaturePosture::UPRIGHT,
			static_cast<uint8_t>(ordinaryPacket.getBuffer()[70]));

	const uint64_t completedGeneration = read(owner).generation;
	Manager::instance().registry().invalidateOwner(owner->getObjectID(), completedGeneration);
	EXPECT_FALSE(Manager::instance().usesTerminalDeathPresentation(reflection));
	EXPECT_EQ(CreaturePosture::DEAD,
			PersonalJediTrials::combatPresentationPosture(reflection));
}
