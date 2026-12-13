#include "gtest/gtest.h"

#include <atomic>
#include <climits>
#include <string>
#include <thread>
#include <vector>

#include "server/zone/managers/jedi/PersonalJediTrialState.h"

using namespace PersonalJediTrialState;

namespace {

constexpr uint64_t OWNER = 0x1001;
constexpr uint32_t TEMPLATE = 0xabc123;

uint64_t nextID() {
	static std::atomic<uint64_t> id(0x2000);
	return ++id;
}

Role roleFor(EventType type, uint8_t variant = 0) {
	switch (type) {
	case EventType::BLADE_HALF_HEALTH:
	case EventType::BLADE_QUARTER_HEALTH:
	case EventType::BLADE_BOSS_DIED: return Role::BLADE_BATTLEMASTER;
	case EventType::HUNTER_ELITE_DIED: return Role::HUNTER_ELITE;
	case EventType::LOST_GUARDIAN_DIED: return Role::LOST_GUARDIAN;
	case EventType::SIEGE_POSITION_LOST: return static_cast<Role>(static_cast<uint8_t>(Role::SIEGE_POSITION_1) + variant);
	case EventType::SIEGE_COMMANDER_DIED: return Role::SIEGE_COMMANDER;
	case EventType::ASCENSION_GUARDIAN_DIED: return static_cast<Role>(static_cast<uint8_t>(Role::ASCENSION_GUARDIAN_1) + variant);
	case EventType::ASCENSION_ARTIFACT_USED: return Role::ASCENSION_ARTIFACT;
	case EventType::ASCENSION_REFLECTION_DIED: return Role::ASCENSION_REFLECTION;
	case EventType::BLADE_TECHNIQUE_OBJECTIVE:
	case EventType::BLADE_CONTROL_OBJECTIVE:
	case EventType::BLADE_ENDURANCE_OBJECTIVE:
	case EventType::HUNTER_MIXED_OBJECTIVE:
	case EventType::HUNTER_DROIDS_OBJECTIVE:
	case EventType::HUNTER_HEAVY_OBJECTIVE:
	case EventType::LOST_BRANCH_RESOLVED:
	case EventType::SIEGE_ASSAULT_OBJECTIVE:
	case EventType::SIEGE_HEAVY_OBJECTIVE:
	case EventType::SIEGE_BREACH_OBJECTIVE: return Role::WAVE_OBJECTIVE;
	default: return Role::PHASE_TRIGGER;
	}
}

ActorRecord makeActor(const Snapshot& snapshot, EventType type, Role role, uint64_t actorID,
		uint64_t cohortID = 0) {
	ActorRecord actor;
	actor.actorID = actorID;
	actor.ownerID = snapshot.ownerID;
	actor.generation = snapshot.generation;
	actor.trial = snapshot.currentTrial;
	actor.phase = snapshot.phase;
	actor.team = role == Role::PHASE_TRIGGER || role == Role::WAVE_OBJECTIVE ? Team::OBJECTIVE : Team::HOSTILE;
	actor.role = role;
	actor.templateCRC = TEMPLATE;
	actor.allowedEvents = eventMask(type);
	actor.cohortID = cohortID;
	return actor;
}

void expectRoundTrip(const Snapshot& snapshot) {
	const std::string persisted = encode(snapshot);
	ASSERT_FALSE(persisted.empty());
	Snapshot restored;
	ASSERT_TRUE(decode(persisted, restored));
	EXPECT_EQ(persisted, encode(restored));
}

ApplyCode applySingle(Snapshot& snapshot, ActorRegistry& registry, EventType type,
		uint8_t variant = 0, uint64_t actorID = 0) {
	if (actorID == 0)
		actorID = nextID();
	const Role role = roleFor(type, variant);
	EXPECT_TRUE(registry.registerActor(makeActor(snapshot, type, role, actorID)));
	Event event{type, actorID, snapshot.ownerID, snapshot.generation, variant};
	const ApplyCode result = applyRegisteredEvent(snapshot, registry, event);
	expectRoundTrip(snapshot);
	return result;
}

ApplyCode applyCohort(Snapshot& snapshot, ActorRegistry& registry, EventType type,
		uint32_t count = 2) {
	const uint64_t cohortID = nextID();
	EXPECT_TRUE(registry.beginCohort(cohortID, snapshot.ownerID, snapshot.generation,
			snapshot.currentTrial, snapshot.phase, count));
	std::vector<uint64_t> actors;
	for (uint32_t index = 0; index < count; ++index) {
		const uint64_t actorID = nextID();
		actors.push_back(actorID);
		EXPECT_TRUE(registry.registerActor(makeActor(snapshot, type, Role::WAVE_OBJECTIVE, actorID, cohortID)));
	}
	EXPECT_TRUE(registry.sealCohort(cohortID, snapshot.ownerID, snapshot.generation));
	for (uint32_t index = 0; index + 1 < count; ++index) {
		const Phase before = snapshot.phase;
		EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry,
				Event{type, actors[index], snapshot.ownerID, snapshot.generation, 0}));
		EXPECT_EQ(before, snapshot.phase);
	}
	const ApplyCode result = applyRegisteredEvent(snapshot, registry,
			Event{type, actors.back(), snapshot.ownerID, snapshot.generation, 0});
	expectRoundTrip(snapshot);
	return result;
}

void begin(Snapshot& snapshot, uint8_t hunterProfile = 0) {
	std::string generation;
	ASSERT_TRUE(beginAttempt(snapshot, snapshot.ownerID, snapshot.alignment, 123456,
			hunterProfile, generation));
	EXPECT_EQ(std::to_string(snapshot.generation), generation);
	expectRoundTrip(snapshot);
}

void completeAllTrials(Alignment alignment) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER + static_cast<uint8_t>(alignment), alignment));
	ActorRegistry registry;

	begin(snapshot);
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::BLADE_APPROACH_REACHED));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::BLADE_TECHNIQUE_OBJECTIVE));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::BLADE_CONTROL_OBJECTIVE));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::BLADE_ENDURANCE_OBJECTIVE));
	const uint64_t battlemaster = nextID();
	ActorRecord boss = makeActor(snapshot, EventType::BLADE_BOSS_DIED, Role::BLADE_BATTLEMASTER, battlemaster);
	boss.allowedEvents |= eventMask(EventType::BLADE_HALF_HEALTH) | eventMask(EventType::BLADE_QUARTER_HEALTH);
	ASSERT_TRUE(registry.registerActor(boss));
	EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry, Event{EventType::BLADE_HALF_HEALTH, battlemaster, snapshot.ownerID, snapshot.generation, 0}));
	EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry, Event{EventType::BLADE_QUARTER_HEALTH, battlemaster, snapshot.ownerID, snapshot.generation, 0}));
	EXPECT_EQ(ApplyCode::TRIAL_COMPLETED, applyRegisteredEvent(snapshot, registry, Event{EventType::BLADE_BOSS_DIED, battlemaster, snapshot.ownerID, snapshot.generation, 0}));
	expectRoundTrip(snapshot);

	begin(snapshot, 3);
	EXPECT_EQ(3, snapshot.hunterProfile);
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::HUNTER_APPROACH_REACHED));
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::HUNTER_WARNING_FINISHED));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::HUNTER_MIXED_OBJECTIVE));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::HUNTER_DROIDS_OBJECTIVE));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::HUNTER_HEAVY_OBJECTIVE));
	EXPECT_EQ(3, snapshot.hunterProfile);
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::HUNTER_PAUSE_FINISHED));
	EXPECT_EQ(ApplyCode::TRIAL_COMPLETED, applySingle(snapshot, registry, EventType::HUNTER_ELITE_DIED));

	begin(snapshot);
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::LOST_SEARCH_CLUE));
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::LOST_CAMP_CLUE));
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::LOST_RUIN_CLUE));
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::LOST_DIALOGUE_CHOICE,
			alignment == Alignment::LIGHT ? 1 : 3));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::LOST_BRANCH_RESOLVED));
	EXPECT_EQ(ApplyCode::TRIAL_COMPLETED, applySingle(snapshot, registry, EventType::LOST_GUARDIAN_DIED));

	begin(snapshot);
	for (uint8_t position = 0; position < 3; ++position)
		ASSERT_TRUE(registry.registerActor(makeActor(snapshot, EventType::SIEGE_POSITION_LOST,
				roleFor(EventType::SIEGE_POSITION_LOST, position), nextID())));
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::SIEGE_DEPLOYED));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::SIEGE_ASSAULT_OBJECTIVE));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::SIEGE_HEAVY_OBJECTIVE));
	EXPECT_EQ(ApplyCode::ADVANCED, applyCohort(snapshot, registry, EventType::SIEGE_BREACH_OBJECTIVE));
	EXPECT_EQ(ApplyCode::TRIAL_COMPLETED, applySingle(snapshot, registry, EventType::SIEGE_COMMANDER_DIED));

	begin(snapshot);
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::ASCENSION_APPROACH_REACHED));
	uint64_t guardians[3] = {nextID(), nextID(), nextID()};
	for (uint8_t guardian = 0; guardian < 3; ++guardian)
		ASSERT_TRUE(registry.registerActor(makeActor(snapshot, EventType::ASCENSION_GUARDIAN_DIED,
				roleFor(EventType::ASCENSION_GUARDIAN_DIED, guardian), guardians[guardian])));
	for (uint8_t guardian : {uint8_t(1), uint8_t(0), uint8_t(2)})
		EXPECT_TRUE(applyRegisteredEvent(snapshot, registry, Event{EventType::ASCENSION_GUARDIAN_DIED,
				guardians[guardian], snapshot.ownerID, snapshot.generation, 0}) == ApplyCode::UPDATED || snapshot.phase == Phase::ASCENSION_CHAMBER);
	EXPECT_EQ(Phase::ASCENSION_CHAMBER, snapshot.phase);
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::ASCENSION_CHAMBER_ENTERED));
	EXPECT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::ASCENSION_ARTIFACT_USED));
	EXPECT_EQ(ApplyCode::AWAITING_SHRINE, applySingle(snapshot, registry, EventType::ASCENSION_REFLECTION_DIED));
	EXPECT_EQ(5, snapshot.completedPrefix);
	EXPECT_EQ(FinalState::AWAITING_SHRINE, snapshot.finalState);
	expectRoundTrip(snapshot);
}

} // namespace

TEST(PersonalJediTrialStateTest, StrictCodecBindsOwnerAndRejectsCorruptOrFutureRecords) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	const std::string encoded = encode(snapshot);
	Snapshot restored;
	EXPECT_TRUE(decode(encoded, restored));
	EXPECT_EQ(OWNER, restored.ownerID);
	EXPECT_FALSE(decode(encoded + ";", restored));
	EXPECT_FALSE(decode("01" + encoded.substr(1), restored));
	EXPECT_FALSE(decode("2" + encoded.substr(1), restored));
	EXPECT_FALSE(decode("1;0" + encoded.substr(encoded.find(';', 2)), restored));
	EXPECT_FALSE(decode("1;18446744073709551616;0;1;0;0;1;0;0;0;0;0;0;0;0;0;0", restored));

	Snapshot hole = snapshot;
	hole.completedPrefix = 2;
	hole.currentTrial = Trial::SIEGE;
	EXPECT_FALSE(validate(hole));
	Snapshot forgedFinal = snapshot;
	forgedFinal.completedPrefix = 5;
	forgedFinal.currentTrial = Trial::ASCENSION;
	forgedFinal.finalState = FinalState::DONE;
	EXPECT_FALSE(validate(forgedFinal));
}

TEST(PersonalJediTrialStateTest, EveryTrialGraphCompletesForBothAlignments) {
	completeAllTrials(Alignment::LIGHT);
	completeAllTrials(Alignment::DARK);
}

TEST(PersonalJediTrialStateTest, FinalTransitionIsExactGenerationBoundAndRecoverable) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	snapshot.completedPrefix = 5;
	snapshot.currentTrial = Trial::ASCENSION;
	snapshot.generation = 77;
	snapshot.finalState = FinalState::AWAITING_SHRINE;
	ASSERT_TRUE(validate(snapshot));
	EXPECT_FALSE(completeFinalTransition(snapshot, OWNER, 77, Alignment::LIGHT));
	EXPECT_FALSE(beginFinalTransition(snapshot, OWNER + 1, 77, Alignment::LIGHT));
	EXPECT_FALSE(beginFinalTransition(snapshot, OWNER, 76, Alignment::LIGHT));
	EXPECT_FALSE(beginFinalTransition(snapshot, OWNER, 77, Alignment::DARK));
	ASSERT_TRUE(beginFinalTransition(snapshot, OWNER, 77, Alignment::LIGHT));
	EXPECT_EQ(FinalState::BEGUN, snapshot.finalState);
	expectRoundTrip(snapshot);
	EXPECT_TRUE(beginFinalTransition(snapshot, OWNER, 77, Alignment::LIGHT));
	EXPECT_FALSE(completeFinalTransition(snapshot, OWNER, 76, Alignment::LIGHT));
	ASSERT_TRUE(completeFinalTransition(snapshot, OWNER, 77, Alignment::LIGHT));
	EXPECT_EQ(FinalState::DONE, snapshot.finalState);
	expectRoundTrip(snapshot);
	EXPECT_TRUE(completeFinalTransition(snapshot, OWNER, 77, Alignment::LIGHT));
	EXPECT_FALSE(beginFinalTransition(snapshot, OWNER, 77, Alignment::LIGHT));
}

TEST(PersonalJediTrialStateTest, EveryPrefixBeginsOnlyItsExpectedTrial) {
	for (Alignment alignment : {Alignment::LIGHT, Alignment::DARK}) {
		for (uint8_t prefix = 0; prefix < 5; ++prefix) {
			Snapshot snapshot;
			ASSERT_TRUE(initialize(snapshot, OWNER + prefix + static_cast<uint8_t>(alignment) * 10, alignment));
			snapshot.completedPrefix = prefix;
			snapshot.currentTrial = static_cast<Trial>(prefix + 1);
			snapshot.generation = prefix;
			ASSERT_TRUE(validate(snapshot));
			begin(snapshot, prefix == 1 ? 2 : 0);
			EXPECT_EQ(static_cast<Trial>(prefix + 1), snapshot.currentTrial);
		}
	}
}

TEST(PersonalJediTrialStateTest, InvalidRegistrationAndOutOfOrderEventDoNotConsumeToken) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	begin(snapshot);
	ActorRegistry registry;
	ActorRecord invalid = makeActor(snapshot, EventType::BLADE_ENDURANCE_OBJECTIVE, Role::WAVE_OBJECTIVE, nextID(), 99);
	EXPECT_FALSE(registry.registerActor(invalid));
	invalid = makeActor(snapshot, EventType::BLADE_APPROACH_REACHED, Role::PHASE_TRIGGER, nextID());
	invalid.team = static_cast<Team>(99);
	EXPECT_FALSE(registry.registerActor(invalid));
	invalid.team = Team::OBJECTIVE;
	invalid.role = static_cast<Role>(99);
	EXPECT_FALSE(registry.registerActor(invalid));
	invalid.role = Role::PHASE_TRIGGER;
	invalid.allowedEvents = uint64_t(1) << 63;
	EXPECT_FALSE(registry.registerActor(invalid));
	invalid = makeActor(snapshot, EventType::BLADE_APPROACH_REACHED, Role::PHASE_TRIGGER, nextID());
	invalid.trial = static_cast<Trial>(99);
	EXPECT_FALSE(registry.registerActor(invalid));
	invalid.trial = Trial::BLADE;
	invalid.phase = static_cast<Phase>(99);
	EXPECT_FALSE(registry.registerActor(invalid));

	const uint64_t actorID = nextID();
	ASSERT_TRUE(registry.registerActor(makeActor(snapshot, EventType::BLADE_APPROACH_REACHED,
			Role::PHASE_TRIGGER, actorID)));
	EXPECT_EQ(ApplyCode::WRONG_OBJECTIVE, applyRegisteredEvent(snapshot, registry,
			Event{EventType::BLADE_BOSS_DIED, actorID, snapshot.ownerID, snapshot.generation, 0}));
	EXPECT_EQ(ApplyCode::WRONG_OBJECTIVE, applyRegisteredEvent(snapshot, registry,
			Event{static_cast<EventType>(63), actorID, snapshot.ownerID, snapshot.generation, 0}));
	ActorRecord retained;
	ASSERT_TRUE(registry.lookup(actorID, retained));
	EXPECT_EQ(0, retained.consumedEvents);
	EXPECT_EQ(Phase::BLADE_APPROACH, snapshot.phase);
}

TEST(PersonalJediTrialStateTest, WaveCohortMustBeCompleteAndSealedBeforeItCanAdvance) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	begin(snapshot);
	ActorRegistry registry;
	ASSERT_EQ(ApplyCode::ADVANCED, applySingle(snapshot, registry, EventType::BLADE_APPROACH_REACHED));
	const uint64_t cohort = nextID();
	const uint64_t actor = nextID();
	ASSERT_TRUE(registry.beginCohort(cohort, OWNER, snapshot.generation, snapshot.currentTrial, snapshot.phase, 2));
	ASSERT_TRUE(registry.registerActor(makeActor(snapshot, EventType::BLADE_TECHNIQUE_OBJECTIVE,
			Role::WAVE_OBJECTIVE, actor, cohort)));
	EXPECT_FALSE(registry.sealCohort(cohort, OWNER, snapshot.generation));
	EXPECT_EQ(ApplyCode::WRONG_OBJECTIVE, applyRegisteredEvent(snapshot, registry,
			Event{EventType::BLADE_TECHNIQUE_OBJECTIVE, actor, OWNER, snapshot.generation, 0}));
	ActorRecord retained;
	ASSERT_TRUE(registry.lookup(actor, retained));
	EXPECT_EQ(0, retained.consumedEvents);
}

TEST(PersonalJediTrialStateTest, OwnerGenerationDuplicateAndUnknownActorsFailClosed) {
	Snapshot first;
	Snapshot second;
	ASSERT_TRUE(initialize(first, OWNER, Alignment::LIGHT));
	ASSERT_TRUE(initialize(second, OWNER + 1, Alignment::LIGHT));
	begin(first);
	begin(second);
	ActorRegistry registry;
	const uint64_t actor = nextID();
	ASSERT_TRUE(registry.registerActor(makeActor(second, EventType::BLADE_APPROACH_REACHED,
			Role::PHASE_TRIGGER, actor)));
	EXPECT_EQ(ApplyCode::WRONG_OBJECTIVE, applyRegisteredEvent(first, registry,
			Event{EventType::BLADE_APPROACH_REACHED, actor, second.ownerID, first.generation, 0}));
	EXPECT_EQ(ApplyCode::UNKNOWN_ACTOR, applyRegisteredEvent(first, registry,
			Event{EventType::BLADE_APPROACH_REACHED, nextID(), first.ownerID, first.generation, 0}));
	EXPECT_EQ(ApplyCode::STALE_GENERATION, applyRegisteredEvent(second, registry,
			Event{EventType::BLADE_APPROACH_REACHED, actor, second.ownerID, second.generation + 1, 0}));
	EXPECT_EQ(ApplyCode::ADVANCED, applyRegisteredEvent(second, registry,
			Event{EventType::BLADE_APPROACH_REACHED, actor, second.ownerID, second.generation, 0}));
}

TEST(PersonalJediTrialStateTest, DuplicateBossDeathCannotCompleteTwice) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	begin(snapshot);
	snapshot.phase = Phase::BLADE_BATTLEMASTER;
	ActorRegistry registry;
	const uint64_t boss = nextID();
	ASSERT_TRUE(registry.registerActor(makeActor(snapshot, EventType::BLADE_BOSS_DIED,
			Role::BLADE_BATTLEMASTER, boss)));
	const Event death{EventType::BLADE_BOSS_DIED, boss, OWNER, snapshot.generation, 0};
	EXPECT_EQ(ApplyCode::TRIAL_COMPLETED, applyRegisteredEvent(snapshot, registry, death));
	EXPECT_EQ(1, snapshot.completedPrefix);
	EXPECT_EQ(ApplyCode::INVALID_STATE, applyRegisteredEvent(snapshot, registry, death));
	EXPECT_EQ(1, snapshot.completedPrefix);
}

TEST(PersonalJediTrialStateTest, HunterProfileIsTrustedBoundedInputSelectedOncePerAttempt) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::DARK));
	snapshot.completedPrefix = 1;
	snapshot.currentTrial = Trial::HUNTER;
	snapshot.generation = 1;
	std::string generation;
	EXPECT_FALSE(beginAttempt(snapshot, OWNER, Alignment::DARK, 1, 0, generation));
	EXPECT_FALSE(beginAttempt(snapshot, OWNER, Alignment::DARK, 1, 4, generation));
	ASSERT_TRUE(beginAttempt(snapshot, OWNER, Alignment::DARK, 1, 2, generation));
	EXPECT_EQ(2, snapshot.hunterProfile);
}

TEST(PersonalJediTrialStateTest, AdminInterventionIsStickyAndInvalidatesBeforeBossCredit) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	begin(snapshot);
	snapshot.phase = Phase::BLADE_BATTLEMASTER;
	ActorRegistry registry;
	const uint64_t bossID = nextID();
	ActorRecord boss = makeActor(snapshot, EventType::BLADE_BOSS_DIED, Role::BLADE_BATTLEMASTER, bossID);
	boss.allowedEvents |= eventMask(EventType::BLADE_HALF_HEALTH);
	ASSERT_TRUE(registry.registerActor(boss));
	EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(snapshot, registry,
			Event{EventType::BLADE_HALF_HEALTH, bossID, OWNER, snapshot.generation, 0}));
	ASSERT_TRUE(recordAdminIntervention(snapshot, registry, bossID, OWNER, snapshot.generation));
	expectRoundTrip(snapshot);
	EXPECT_EQ(ApplyCode::ADMIN_INVALIDATED, applyRegisteredEvent(snapshot, registry,
			Event{EventType::BLADE_BOSS_DIED, bossID, OWNER, snapshot.generation, 0}));
	EXPECT_EQ(0, snapshot.completedPrefix);
	EXPECT_EQ(FailureReason::ADMIN_INTERVENTION, snapshot.failure);
	EXPECT_EQ(RetryState::CLEANUP_PENDING, snapshot.retry);
}

TEST(PersonalJediTrialStateTest, SpawnFailureRequiresVerifiedCleanupBeforeNewGeneration) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::DARK));
	begin(snapshot);
	ActorRegistry registry;
	const uint64_t oldActorID = nextID();
	ActorRecord staleActor = makeActor(snapshot, EventType::BLADE_APPROACH_REACHED,
			Role::PHASE_TRIGGER, oldActorID);
	ASSERT_TRUE(registry.registerActor(staleActor));
	ASSERT_EQ(ApplyCode::ADVANCED, applyRegisteredEvent(snapshot, registry,
			Event{EventType::BLADE_APPROACH_REACHED, oldActorID, OWNER, snapshot.generation, 0}));
	const uint64_t failedGeneration = snapshot.generation;
	ASSERT_TRUE(invalidateAttempt(snapshot, OWNER, failedGeneration, FailureReason::SPAWN_FAILED));
	EXPECT_EQ(0, snapshot.completedPrefix);
	std::string ignored;
	EXPECT_FALSE(beginAttempt(snapshot, OWNER, Alignment::DARK, 99, 0, ignored));
	EXPECT_FALSE(markCleanupComplete(snapshot, registry, OWNER + 1, failedGeneration));
	EXPECT_FALSE(markCleanupComplete(snapshot, registry, OWNER, failedGeneration));
	EXPECT_EQ(RetryState::CLEANUP_PENDING, snapshot.retry);
	EXPECT_FALSE(beginAttempt(snapshot, OWNER, Alignment::DARK, 99, 0, ignored));
	registry.invalidateOwner(OWNER, failedGeneration);
	EXPECT_TRUE(markCleanupComplete(snapshot, registry, OWNER, failedGeneration));
	ActorRecord retired;
	EXPECT_FALSE(registry.lookup(oldActorID, retired));
	staleActor.actorID = nextID();
	staleActor.consumedEvents = 0;
	EXPECT_FALSE(registry.registerActor(staleActor));
	EXPECT_TRUE(beginAttempt(snapshot, OWNER, Alignment::DARK, 99, 0, ignored));
	EXPECT_EQ(failedGeneration + 1, snapshot.generation);
}

TEST(PersonalJediTrialStateTest, OpaqueGenerationDoesNotRoundThroughLuaPrecisionAndNeverWraps) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	snapshot.generation = 9007199254740992ULL;
	std::string generation;
	ASSERT_TRUE(beginAttempt(snapshot, OWNER, Alignment::LIGHT, 1, 0, generation));
	EXPECT_EQ("9007199254740993", generation);
	ASSERT_TRUE(invalidateAttempt(snapshot, OWNER, snapshot.generation, FailureReason::LOGOUT));
	ActorRegistry registry;
	registry.invalidateOwner(OWNER, snapshot.generation);
	ASSERT_TRUE(markCleanupComplete(snapshot, registry, OWNER, snapshot.generation));
	snapshot.generation = ULLONG_MAX;
	const Snapshot before = snapshot;
	EXPECT_FALSE(beginAttempt(snapshot, OWNER, Alignment::LIGHT, 1, 0, generation));
	EXPECT_EQ(encode(before), encode(snapshot));
}

TEST(PersonalJediTrialStateTest, AllGuardianMasksAndAllSiegePositionLossesAreExplicit) {
	for (uint8_t mask = 0; mask < 7; ++mask) {
		Snapshot snapshot;
		ASSERT_TRUE(initialize(snapshot, OWNER + mask, Alignment::LIGHT));
		snapshot.completedPrefix = 4;
		snapshot.currentTrial = Trial::ASCENSION;
		snapshot.phase = Phase::ASCENSION_GUARDIANS;
		snapshot.generation = 1;
		snapshot.deadline = 1;
		snapshot.guardianMask = mask;
		ASSERT_TRUE(validate(snapshot));
		uint8_t missing = 0;
		while ((mask & (1 << missing)) != 0)
			++missing;
		ActorRegistry registry;
		const uint64_t actor = nextID();
		ASSERT_TRUE(registry.registerActor(makeActor(snapshot, EventType::ASCENSION_GUARDIAN_DIED,
				roleFor(EventType::ASCENSION_GUARDIAN_DIED, missing), actor)));
		const ApplyCode code = applyRegisteredEvent(snapshot, registry,
				Event{EventType::ASCENSION_GUARDIAN_DIED, actor, snapshot.ownerID, 1, 0});
		EXPECT_EQ((mask | (1 << missing)) == 7 ? ApplyCode::ADVANCED : ApplyCode::UPDATED, code);
	}
	Snapshot impossible;
	ASSERT_TRUE(initialize(impossible, OWNER, Alignment::LIGHT));
	impossible.completedPrefix = 4; impossible.currentTrial = Trial::ASCENSION;
	impossible.phase = Phase::ASCENSION_GUARDIANS; impossible.generation = 1;
	impossible.deadline = 1; impossible.guardianMask = 7;
	EXPECT_FALSE(validate(impossible));

	Snapshot siege;
	ASSERT_TRUE(initialize(siege, OWNER, Alignment::DARK));
	siege.completedPrefix = 3; siege.currentTrial = Trial::SIEGE;
	siege.generation = 1;
	begin(siege);
	ActorRegistry registry;
	uint64_t positions[3];
	for (uint8_t index = 0; index < 3; ++index) {
		positions[index] = nextID();
		ASSERT_TRUE(registry.registerActor(makeActor(siege, EventType::SIEGE_POSITION_LOST,
				roleFor(EventType::SIEGE_POSITION_LOST, index), positions[index])));
	}
	for (uint8_t index = 0; index < 2; ++index)
		EXPECT_EQ(ApplyCode::UPDATED, applyRegisteredEvent(siege, registry,
				Event{EventType::SIEGE_POSITION_LOST, positions[index], OWNER, siege.generation, 0}));
	EXPECT_EQ(ApplyCode::ATTEMPT_FAILED, applyRegisteredEvent(siege, registry,
			Event{EventType::SIEGE_POSITION_LOST, positions[2], OWNER, siege.generation, 0}));
	EXPECT_EQ(FailureReason::ALL_POSITIONS_LOST, siege.failure);
	EXPECT_EQ(RetryState::CLEANUP_PENDING, siege.retry);
}

TEST(PersonalJediTrialStateTest, SimultaneousBossEventAdvancesExactlyOnce) {
	Snapshot snapshot;
	ASSERT_TRUE(initialize(snapshot, OWNER, Alignment::LIGHT));
	begin(snapshot);
	snapshot.phase = Phase::BLADE_BATTLEMASTER;
	ActorRegistry registry;
	const uint64_t boss = nextID();
	ASSERT_TRUE(registry.registerActor(makeActor(snapshot, EventType::BLADE_HALF_HEALTH,
			Role::BLADE_BATTLEMASTER, boss)));
	std::atomic<int> updated(0);
	std::atomic<int> duplicate(0);
	auto invoke = [&]() {
		const ApplyCode result = applyRegisteredEvent(snapshot, registry,
				Event{EventType::BLADE_HALF_HEALTH, boss, OWNER, snapshot.generation, 0});
		if (result == ApplyCode::UPDATED) ++updated;
		if (result == ApplyCode::DUPLICATE_EVENT) ++duplicate;
	};
	std::thread first(invoke);
	std::thread second(invoke);
	first.join();
	second.join();
	EXPECT_EQ(1, updated.load());
	EXPECT_EQ(1, duplicate.load());
	EXPECT_EQ(1, snapshot.bossActionMask);
}
