#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace PersonalJediTrialState {

enum class Alignment : uint8_t { NONE = 0, LIGHT = 1, DARK = 2 };
enum class Trial : uint8_t { NONE = 0, BLADE = 1, HUNTER = 2, LOST_JEDI = 3, SIEGE = 4, ASCENSION = 5 };
enum class Phase : uint8_t {
	NONE = 0,
	BLADE_APPROACH, BLADE_TECHNIQUE, BLADE_CONTROL, BLADE_ENDURANCE, BLADE_BATTLEMASTER,
	HUNTER_APPROACH, HUNTER_WARNING, HUNTER_MIXED, HUNTER_DROIDS, HUNTER_HEAVY,
	HUNTER_PAUSE, HUNTER_ELITE,
	LOST_SEARCH, LOST_CAMP, LOST_RUIN, LOST_DIALOGUE, LOST_BRANCH, LOST_GUARDIAN,
	SIEGE_DEPLOYMENT, SIEGE_ASSAULT, SIEGE_HEAVY, SIEGE_BREACH, SIEGE_COMMANDER,
	ASCENSION_APPROACH, ASCENSION_GUARDIANS, ASCENSION_CHAMBER, ASCENSION_ARTIFACT,
	ASCENSION_REFLECTION
};
enum class FinalState : uint8_t { NONE = 0, AWAITING_SHRINE = 1, BEGUN = 2, DONE = 3 };
enum class RetryState : uint8_t { NONE = 0, READY = 1, CLEANUP_PENDING = 2, BLOCKED = 3 };
enum class FailureReason : uint8_t {
	NONE = 0, SPAWN_FAILED = 1, LOGOUT = 2, ADMIN_INTERVENTION = 3,
	ALL_POSITIONS_LOST = 4, INVALID_EVENT = 5, INCAPACITATED = 6,
	PLAYER_DIED = 7, ABANDONED = 8, SERVER_RESTART = 9
};
enum class Team : uint8_t { OWNER = 1, FRIENDLY = 2, HOSTILE = 3, OBJECTIVE = 4 };
enum class Role : uint8_t {
	NONE = 0, PHASE_TRIGGER, WAVE_OBJECTIVE, BLADE_BATTLEMASTER, HUNTER_ELITE,
	LOST_GUARDIAN, SIEGE_POSITION_1, SIEGE_POSITION_2, SIEGE_POSITION_3,
	SIEGE_COMMANDER, ASCENSION_GUARDIAN_1, ASCENSION_GUARDIAN_2,
	ASCENSION_GUARDIAN_3, ASCENSION_ARTIFACT, ASCENSION_REFLECTION, LOST_ALLY,
	SIEGE_ALLY, SIEGE_COMMANDER_GUARD
};
enum class EventType : uint8_t {
	BLADE_APPROACH_REACHED = 0, BLADE_TECHNIQUE_OBJECTIVE, BLADE_CONTROL_OBJECTIVE,
	BLADE_ENDURANCE_OBJECTIVE, BLADE_HALF_HEALTH, BLADE_QUARTER_HEALTH, BLADE_BOSS_DIED,
	HUNTER_APPROACH_REACHED, HUNTER_WARNING_FINISHED, HUNTER_MIXED_OBJECTIVE,
	HUNTER_DROIDS_OBJECTIVE, HUNTER_HEAVY_OBJECTIVE, HUNTER_PAUSE_FINISHED, HUNTER_ELITE_DIED,
	LOST_SEARCH_CLUE, LOST_CAMP_CLUE, LOST_RUIN_CLUE, LOST_DIALOGUE_CHOICE,
	LOST_BRANCH_RESOLVED, LOST_GUARDIAN_DIED,
	SIEGE_DEPLOYED, SIEGE_ASSAULT_OBJECTIVE, SIEGE_HEAVY_OBJECTIVE, SIEGE_BREACH_OBJECTIVE,
	SIEGE_POSITION_LOST, SIEGE_COMMANDER_DIED,
	ASCENSION_APPROACH_REACHED, ASCENSION_GUARDIAN_DIED, ASCENSION_CHAMBER_ENTERED,
	ASCENSION_ARTIFACT_USED, ASCENSION_REFLECTION_DIED,
	ASCENSION_RESOLVE_LOW_HEALTH, ASCENSION_REFLECTION_HEAL
};

struct Snapshot {
	uint8_t version = 1;
	uint64_t ownerID = 0;
	uint8_t completedPrefix = 0;
	Trial currentTrial = Trial::BLADE;
	Phase phase = Phase::NONE;
	uint64_t generation = 0;
	Alignment alignment = Alignment::NONE;
	uint8_t guardianMask = 0;
	uint8_t siegePositionMask = 0;
	uint8_t hunterProfile = 0;
	uint8_t lostBranch = 0;
	uint8_t bossActionMask = 0;
	FailureReason failure = FailureReason::NONE;
	RetryState retry = RetryState::NONE;
	uint64_t deadline = 0;
	FinalState finalState = FinalState::NONE;
	bool adminIntervened = false;
};

struct ActorRecord {
	uint64_t actorID = 0;
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	Trial trial = Trial::NONE;
	Phase phase = Phase::NONE;
	Team team = Team::HOSTILE;
	Role role = Role::NONE;
	uint32_t templateCRC = 0;
	uint64_t allowedEvents = 0;
	uint64_t consumedEvents = 0;
	uint64_t cohortID = 0;
	bool adminIntervened = false;
	bool deathObserved = false;
	bool deathAuthorized = false;
};

struct Event {
	EventType type;
	uint64_t actorID;
	uint64_t ownerID;
	uint64_t generation;
	uint8_t variant = 0;
};

enum class ApplyCode {
	ADVANCED, UPDATED, TRIAL_COMPLETED, AWAITING_SHRINE, INVALID_STATE,
	STALE_GENERATION, UNKNOWN_ACTOR, WRONG_OBJECTIVE, DUPLICATE_EVENT,
	ADMIN_INVALIDATED, ATTEMPT_FAILED
};

class ActorRegistry {
	struct CohortRecord {
		uint64_t cohortID = 0;
		uint64_t ownerID = 0;
		uint64_t generation = 0;
		Trial trial = Trial::NONE;
		Phase phase = Phase::NONE;
		uint32_t expectedActors = 0;
		bool sealed = false;
		std::unordered_set<uint64_t> actorIDs;
		std::unordered_set<uint64_t> resolvedActorIDs;
	};

	mutable std::mutex mutex;
	std::unordered_map<uint64_t, ActorRecord> actors;
	std::unordered_map<uint64_t, CohortRecord> cohorts;
	std::unordered_map<uint64_t, uint64_t> retiredThroughGeneration;

	friend ApplyCode applyRegisteredEvent(Snapshot&, ActorRegistry&, const Event&);
	friend bool recordAdminIntervention(Snapshot&, ActorRegistry&, uint64_t, uint64_t, uint64_t);
	friend bool markCleanupComplete(Snapshot&, ActorRegistry&, uint64_t, uint64_t);

public:
	bool beginCohort(uint64_t cohortID, uint64_t ownerID, uint64_t generation,
			Trial trial, Phase phase, uint32_t expectedActors);
	bool registerActor(const ActorRecord& record);
	bool sealCohort(uint64_t cohortID, uint64_t ownerID, uint64_t generation);
	bool advanceSiegePositions(uint64_t ownerID, uint64_t generation,
			Phase fromPhase, Phase toPhase, uint8_t survivingMask);
	bool advanceLostAlly(uint64_t ownerID, uint64_t generation);
	bool lostAllySurvived(uint64_t ownerID, uint64_t generation) const;
	bool observeDeath(uint64_t actorID, uint64_t ownerID, uint64_t generation);
	bool authorizeObservedDeath(uint64_t actorID, uint64_t ownerID, uint64_t generation);
	bool lookup(uint64_t actorID, ActorRecord& record) const;
	void invalidateOwner(uint64_t ownerID, uint64_t generation);
};

bool decode(const std::string& encoded, Snapshot& snapshot);
std::string encode(const Snapshot& snapshot);
bool validate(const Snapshot& snapshot);
bool initialize(Snapshot& snapshot, uint64_t ownerID, Alignment alignment);
bool beginAttempt(Snapshot& snapshot, uint64_t ownerID, Alignment alignment,
		uint64_t deadline, uint8_t trustedHunterProfile, std::string& opaqueGeneration);
bool beginFinalTransition(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, Alignment alignment);
bool completeFinalTransition(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, Alignment alignment);
bool invalidateAttempt(Snapshot& snapshot, uint64_t ownerID, uint64_t generation,
		FailureReason reason);
// The lifecycle owner must first verify physical cleanup and call
// ActorRegistry::invalidateOwner. This method only verifies logical registry
// retirement while atomically publishing retry readiness.
bool markCleanupComplete(Snapshot& snapshot, ActorRegistry& registry,
		uint64_t ownerID, uint64_t generation);
bool markCleanupBlocked(Snapshot& snapshot, uint64_t ownerID, uint64_t generation);
bool recordAdminIntervention(Snapshot& snapshot, ActorRegistry& registry,
		uint64_t actorID, uint64_t ownerID, uint64_t generation);
ApplyCode applyRegisteredEvent(Snapshot& snapshot, ActorRegistry& registry,
		const Event& event);
uint64_t eventMask(EventType eventType);

} // namespace PersonalJediTrialState
