#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "engine/engine.h"
#include "server/zone/managers/encounter/EncounterSiteLease.h"
#include "server/zone/managers/jedi/PersonalJediTrialState.h"
#include "server/zone/managers/jedi/PersonalJediTrialNotice.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/waypoint/WaypointObject.h"

namespace PersonalJediTrials {

enum class FinalTransitionCode;

enum class ShrinePresentationCode {
	FAILED = 0,
	FIRST_PRESENTATION,
	GUIDANCE_RECOVERED,
	ALREADY_PRESENT
};

struct ShrinePresentationResult {
	ShrinePresentationCode code = ShrinePresentationCode::FAILED;
	int council = 0;
};

struct ShrinePresentationMarker {
	uint64_t ownerID = 0;
	int council = 0;
	uint64_t waypointID = 0;
};

std::string encodeShrinePresentationMarker(const ShrinePresentationMarker& marker);
bool decodeShrinePresentationMarker(const std::string& encoded,
		ShrinePresentationMarker& marker);

// Server-owned delivery plan used by the real world coordinator. All actors in
// a phase are registered in one sealed authoritative cohort before any member
// is exposed; this plan only bounds how many of those registered actors are
// physically active at once.
class PhaseWavePlan {
	PersonalJediTrialState::Phase phase = PersonalJediTrialState::Phase::NONE;
	uint32_t expectedActors = 0;
	uint32_t activeLimit = 0;
	uint32_t wavesStarted = 0;
	size_t nextActor = 0;
	std::vector<uint64_t> actorIDs;
	std::unordered_set<uint64_t> activeActors;

public:
	bool configure(PersonalJediTrialState::Phase plannedPhase,
			uint32_t expected, uint32_t active);
	bool addActor(uint64_t actorID);
	bool sealed() const;
	std::vector<uint64_t> beginNextWave();
	bool resolveActive(uint64_t actorID);
	bool waveCleared() const { return activeActors.empty(); }
	bool hasPendingWave() const { return nextActor < actorIDs.size(); }
	uint32_t waveNumber() const { return wavesStarted; }
	PersonalJediTrialState::Phase plannedPhase() const { return phase; }
	void reset();
};

// Bounded retry state consumed by the real deferred wave publisher. Keeping the
// decision here makes contention deterministic and prevents a dropped callback
// or an unbounded reschedule loop from silently stalling a phase.
class WavePublicationRetryBudget {
	uint32_t attempts = 0;

public:
	enum : uint32_t { MAX_ATTEMPTS = 8 };
	bool consume() {
		if (attempts >= MAX_ATTEMPTS)
			return false;
		++attempts;
		return true;
	}
	void reset() { attempts = 0; }
	uint32_t used() const { return attempts; }
};

struct CombatPhasePlan {
	PersonalJediTrialState::Phase phase = PersonalJediTrialState::Phase::NONE;
	uint32_t totalActors = 0;
	uint32_t activeLimit = 0;
	PersonalJediTrialState::Role role = PersonalJediTrialState::Role::NONE;
	PersonalJediTrialState::EventType event =
			PersonalJediTrialState::EventType::BLADE_APPROACH_REACHED;
	float radius = 0;
	std::vector<std::string> actorTemplates;
};

// Builds the exact declarative phase plan consumed by WorldService. Exposed for
// targeted native verification; it does not create, register or authorize an
// actor and is not a Lua/gameplay entry point.
bool buildCombatPhasePlan(const PersonalJediTrialState::Snapshot& snapshot,
		CombatPhasePlan& plan);

// Pure decision used by the installed container component after WorldService
// has resolved one exact live session. Object identity remains native input;
// this helper is not an admission registry or Lua-facing authority.
struct AscensionContainerAccess {
	uint64_t ownerID = 0;
	uint64_t requesterID = 0;
	uint64_t sessionGeneration = 0;
	uint64_t snapshotOwnerID = 0;
	uint64_t snapshotGeneration = 0;
	uint64_t buildingID = 0;
	uint64_t containerID = 0;
	uint64_t containerParentID = 0;
	uint64_t chamberCellID = 0;
	PersonalJediTrialState::Trial snapshotTrial =
			PersonalJediTrialState::Trial::NONE;
	PersonalJediTrialState::Phase sessionPhase =
			PersonalJediTrialState::Phase::NONE;
	PersonalJediTrialState::Phase snapshotPhase =
			PersonalJediTrialState::Phase::NONE;
	uint8_t sessionGuardianMask = 0;
	uint8_t snapshotGuardianMask = 0;
	bool cancelRequested = false;
};

bool allowsAscensionContainer(const AscensionContainerAccess& access);
float personalTrialSiteExtent(PersonalJediTrialState::Trial trial);
const char* ascensionReflectionTemplate(
		PersonalJediTrialState::Alignment ownerAlignment);

enum class WorldCode : uint8_t {
	STARTED,
	ADVANCED,
	DISABLED,
	INVALID_PLAYER,
	INVALID_SHRINE,
	INELIGIBLE,
	ACTIVE_ATTEMPT,
	CLEANUP_PENDING,
	NO_SAFE_SITE,
	SPAWN_FAILED,
	STALE_INTERACTION,
	CORRUPT_STATE,
	WRONG_PLANET,
	RESTART_CONFIRMATION,
	ALIGNMENT_CONFLICT
};

// Physical owner for personal trial objects. Achievement authority remains in
// PersonalJediTrialState/Manager; this service owns only placement, activation,
// phase delivery, and generation-bound physical cleanup.
class WorldService {
	struct Session {
		uint64_t ownerID = 0;
		uint64_t generation = 0;
		uint64_t deadline = 0;
		std::string zoneName;
		float x = 0;
		float z = 0;
		float y = 0;
		float exitX = 0;
		float exitZ = 0;
		float exitY = 0;
		float extent = 0;
		bool publishing = false;
		bool cancelRequested = false;
		bool cleanupAuthorized = false;
		bool cleanupTaskQueued = false;
		bool successful = false;
		bool failureAnnounced = false;
		bool cancelledByOwner = false;
		uint32_t cleanupAttempts = 0;
		ManagedWeakReference<CreatureObject*> owner;
		ManagedReference<SceneObject*> beacon;
		ManagedReference<WaypointObject*> waypoint;
		ManagedReference<BuildingObject*> ascensionBuilding;
		uint64_t ascensionChamberCellID = 0;
		uint8_t ascensionGuardianActiveMask = 0;
		uint8_t ascensionGuardianDefeatedMask = 0;
		PersonalJediTrialState::Phase ascensionPhase =
				PersonalJediTrialState::Phase::NONE;
		std::vector<ManagedReference<SceneObject*>> objects;
		std::vector<ManagedReference<AiAgent*>> phaseActors;
		std::vector<ManagedReference<AiAgent*>> supportActors;
		std::vector<ManagedReference<AiAgent*>> siegePositions;
		std::vector<ManagedReference<AiAgent*>> siegeCommanderGuards;
		std::vector<ManagedReference<AiAgent*>> ascensionGuardians;
		PhaseWavePlan wavePlan;
		float phaseRadius = 0;
		bool wavePublicationQueued = false;
		WavePublicationRetryBudget wavePublicationRetries;
		unsigned siegePlacementRetries = 0;
		uint64_t siegeWaveReadyAt = 0;
	};

	class PublicationGuard {
		WorldService* service = nullptr;
		uint64_t ownerID = 0;
		uint64_t generation = 0;
		bool active = false;
		bool committed = false;
		PersonalJediTrialState::Phase committedPhase = PersonalJediTrialState::Phase::NONE;

	public:
		PublicationGuard(WorldService& worldService, uint64_t owner,
				uint64_t attemptGeneration, bool adopt = false);
		~PublicationGuard() noexcept;
		bool acquired() const { return active; }
		void commit(PersonalJediTrialState::Phase phase) {
			committed = true;
			committedPhase = phase;
		}
	};

	mutable std::mutex mutex;
	std::unordered_map<uint64_t, Session> sessions;

	WorldService() = default;
	WorldService(const WorldService&) = delete;
	WorldService& operator=(const WorldService&) = delete;

	bool validShrine(CreatureObject* player, SceneObject* shrine) const;
	bool offerRestart(CreatureObject* player, SceneObject* shrine);
	bool reserveSite(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Trial trial, Session& session);
	bool beginPublication(uint64_t ownerID, uint64_t generation);
	void cancelPublication(uint64_t ownerID, uint64_t generation);
	void endPublication(uint64_t ownerID, uint64_t generation, bool committed,
			PersonalJediTrialState::Phase committedPhase);
	bool updateLostJediWaypoint(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase committedPhase);
	bool publicationCurrent(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase expectedPhase) const;
	bool trackCreatedObject(uint64_t ownerID, uint64_t generation,
			SceneObject* object);
	bool persistCleanupRecord(CreatureObject* player, uint64_t generation,
			uint64_t waypointID);
	bool readCleanupRecord(CreatureObject* player, uint64_t& generation,
			uint64_t& waypointID) const;
	void clearCleanupRecord(CreatureObject* player, uint64_t generation);
	bool removeOwnedWaypoint(CreatureObject* player, uint64_t waypointID);
	bool cleanupRecordPresent(CreatureObject* player) const;
	bool logicalCleanupAcknowledged(CreatureObject* player, uint64_t generation);
	bool createApproachBeacon(CreatureObject* player, uint64_t ownerID,
			uint64_t generation, PersonalJediTrialState::Trial trial);
	bool publishInteractivePhase(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase phase);
	bool publishSiegePositions(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase phase);
	bool publishSiegeCommanderGuards(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase phase);
	bool publishLostAlly(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase phase);
	bool publishAscensionGuardians(CreatureObject* player, uint64_t generation);
	bool publishAscensionChamber(CreatureObject* player, uint64_t generation);
	bool publishAscensionArtifact(CreatureObject* player, uint64_t generation);
	bool publishAscensionReflection(CreatureObject* player, uint64_t generation);
	void handleAscensionCellEntry(CreatureObject* player, CellObject* cell);
	void strengthenAscensionGuardians(uint64_t ownerID, uint64_t generation);
	bool evacuateAscensionBuilding(const Session& session);
	bool publishCurrentPhase(CreatureObject* player, uint64_t generation);
	bool publishTimedPhaseTrigger(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase phase);
	bool exposeNextWave(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase phase);
	bool deferSiegeWave(CreatureObject* player, uint64_t generation,
			PersonalJediTrialState::Phase phase, bool placementRejected);
	void schedulePhasePublication(uint64_t ownerID, uint64_t generation);
	void scheduleWavePublication(uint64_t ownerID, uint64_t generation,
			uint64_t delayMs = 1);
	void scheduleWatchdog(uint64_t ownerID, uint64_t generation,
			uint64_t delayMs = 5000);
	void monitor(uint64_t ownerID, uint64_t generation);
	void scheduleCleanup(uint64_t ownerID, uint64_t generation, bool successful,
			uint64_t delayMs = 1);
	void scheduleCleanupRetry(uint64_t ownerID, uint64_t generation, bool successful);
	void cleanup(uint64_t ownerID, uint64_t generation);

public:
	static WorldService& instance();
	static bool isTrialZoneAllowed(PersonalJediTrialState::Trial trial,
			const String& zoneName);

	bool mayStartTrial(CreatureObject* player, SceneObject* shrine) const;
	bool usesPersonalTrialShrine(CreatureObject* player, SceneObject* shrine) const;
	FinalTransitionCode prepareFinalTransition(CreatureObject* player,
			SceneObject* shrine, std::string& opaqueConfirmation, int* displayCouncil = nullptr);
	FinalTransitionCode confirmFinalTransition(CreatureObject* player,
			SceneObject* shrine, const std::string& opaqueConfirmation);
	ShrinePresentationResult presentFinalTransition(CreatureObject* player,
			SceneObject* shrine);
	int recoverPendingEarnedFrsRobeAtShrine(CreatureObject* player, SceneObject* shrine);
	WorldCode startNextTrial(CreatureObject* player, SceneObject* shrine);
	bool restartAttemptAtShrine(CreatureObject* player, SceneObject* shrine,
			uint64_t generation, PersonalJediTrialState::Trial trial);
	WorldCode activateApproachBeacon(CreatureObject* player, SceneObject* beacon);
	WorldCode activateObjective(CreatureObject* player, SceneObject* objective,
			uint8_t choice = 0);

	// The temporary-building component calls only these narrow native entry points.
	// Admission re-resolves the exact owner/generation/building snapshot; the
	// insertion callback merely queues generation-safe room activation.
	bool allowsAscensionEntry(SceneObject* container, CreatureObject* creature) const;
	void ascensionCellEntered(SceneObject* container, CreatureObject* creature);

	// Compatibility names retained for the inactive Lua donor while the content
	// package migrates to the generic calls.
	bool mayStartBlade(CreatureObject* player, SceneObject* shrine) const {
		return mayStartTrial(player, shrine);
	}
	bool usesBladeShrine(CreatureObject* player, SceneObject* shrine) const {
		return usesPersonalTrialShrine(player, shrine);
	}
	WorldCode startBlade(CreatureObject* player, SceneObject* shrine) {
		return startNextTrial(player, shrine);
	}
	WorldCode activateBladeBeacon(CreatureObject* player, SceneObject* beacon) {
		return activateApproachBeacon(player, beacon);
	}

	// Called after Manager has persisted an event/failure. These functions only
	// enqueue world work; they never delete or place objects inside combat/menu
	// lock stacks.
	void actorEventResolved(SceneObject* actor,
			PersonalJediTrialState::ApplyCode result);
	void ownerAttemptFailed(CreatureObject* player);
	void ownerLoggedOut(CreatureObject* player);
	void recoverOwnerOnLogin(CreatureObject* player);

	void queueTrialNotice(CreatureObject* player,
			const PersonalJediTrialNotice::Notice& notice, uint8_t loadingRetries = 0);
	void queueCurrentTrialNotice(CreatureObject* player, uint8_t loadingRetries = 0);
	void deliverTrialNotice(CreatureObject* player,
			const PersonalJediTrialNotice::Notice& notice, uint8_t loadingRetries);
	void acknowledgeTrialNotice(CreatureObject* player,
			const PersonalJediTrialNotice::Notice& notice, uint32_t eventIndex);

	bool hasPhysicalSession(uint64_t ownerID, uint64_t generation) const;
};

} // namespace PersonalJediTrials
