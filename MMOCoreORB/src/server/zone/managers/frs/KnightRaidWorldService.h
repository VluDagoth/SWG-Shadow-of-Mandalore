#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "engine/engine.h"
#include "server/zone/managers/frs/KnightRaidCoordinator.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"

namespace server { namespace zone { namespace objects { namespace building { class BuildingObject; } } } }

namespace KnightRaids {

// Records the exact actor incarnation whose world/database destruction
// completed. A failed attempt must never authorize Coordinator cleanup.
struct ActorDisposalAck {
	uint64_t actorID = 0;
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	bool acknowledged = false;

	bool acknowledge(uint64_t actualActorID, uint64_t actualOwnerID,
			uint64_t actualGeneration, bool destructionCompleted) {
		if (!destructionCompleted || actualActorID != actorID ||
				actualOwnerID != ownerID || actualGeneration != generation)
			return false;
		acknowledged = true;
		return true;
	}

	bool matches(uint64_t actualActorID, uint64_t actualOwnerID,
			uint64_t actualGeneration) const {
		return acknowledged && actualActorID == actorID &&
				actualOwnerID == ownerID && actualGeneration == generation;
	}
};

enum class InteractionAccess : uint8_t { UNHANDLED, ALLOW, DENY };

struct CleanupRetryToken {
	uint64_t generation = 0;
	bool pending = false;
	uint32_t attempts = 0;

	void reset(uint64_t nextGeneration = 0) {
		generation = nextGeneration;
		pending = false;
		attempts = 0;
	}
	bool arm(uint64_t requestedGeneration, uint64_t& delay) {
		if (requestedGeneration == 0 || requestedGeneration != generation || pending)
			return false;
		pending = true;
		if (attempts < 5) ++attempts;
		const uint64_t candidate = 1000ULL << attempts;
		delay = candidate > 30000 ? 30000 : candidate;
		return true;
	}
	bool consume(uint64_t requestedGeneration) {
		if (requestedGeneration != generation || !pending)
			return false;
		pending = false;
		return true;
	}
	bool hasPending(uint64_t requestedGeneration) const {
		return requestedGeneration == generation && pending;
	}
};

class WorldService final : public WorldOperations {
	struct ActorRecord {
		uint64_t ownerID = 0;
		uint64_t generation = 0;
		uint32_t templateCRC = 0;
		ActorDisposalAck disposal;
		bool initializationValid = false;
		KnightRaidParents::SpawnContext context;
		ManagedReference<CreatureObject*> object;
		ManagedReference<AiAgent*> actor;
		bool registered = false;
		bool exposed = false;
	};
	struct OwnerSession {
		uint64_t scheduleEpoch = 0;
		bool taskPending = false;
		uint64_t generation = 0;
		CleanupRetryToken cleanupRetry;
		KnightRaidParents::SpawnContext spawn;
		ManagedWeakReference<CreatureObject*> owner;
	};

	mutable std::mutex mutex;
	mutable std::unordered_map<uint64_t, ActorRecord> actors;
	std::unordered_map<uint64_t, OwnerSession> owners;
	Coordinator coordinator;

	WorldService();
	WorldService(const WorldService&) = delete;
	WorldService& operator=(const WorldService&) = delete;

	static uint64_t now();
	static uint64_t secondsConfig(const char* key, int fallback);
	static bool administrativeOwner(CreatureObject* player);
	bool activeLocationValid(CreatureObject* player,
			const KnightRaidParents::SpawnContext& spawn) const;
	static bool clientCityAt(CreatureObject* player, float x, float y);
	LocationDecision resolveLocation(CreatureObject* player) const;
	void scheduleOwner(uint64_t ownerID, uint64_t delayMs);
	void processOwner(uint64_t ownerID, uint64_t scheduleEpoch);
	void beginArrival(CreatureObject* player, const Snapshot& warning);
	void monitor(uint64_t ownerID, uint64_t generation);
	void terminate(CreatureObject* player, uint64_t generation, Termination reason);
	void finishCleanup(CreatureObject* player, uint64_t generation);
	void deliverPendingReward(CreatureObject* player);

public:
	static WorldService& instance();

	void recoverOwnerOnLogin(CreatureObject* player);
	void ownerLoggedOut(CreatureObject* player);
	void ownerDefeated(CreatureObject* player);
	void administrativeIntervention(CreatureObject* target);
	void recordOwnerCombatDamage(CreatureObject* target, CreatureObject* attacker,
			int64_t actualDamage);
	void actorDestroyed(CreatureObject* target, CreatureObject* attacker,
			bool combatAction);

	InteractionAccess supportAccess(TangibleObject* target,
			TangibleObject* actor) const;
	static bool isDedicatedRaidTemplate(CreatureObject* object);
	bool isRegisteredActor(uint64_t actorID) const;
	InteractionAccess interactionAccess(TangibleObject* target,
			TangibleObject* actor) const;

	bool registerMissionParent(BuildingObject* building,
			const std::vector<uint64_t>& allowedCells,
			float exitX, float exitZ, float exitY);
	bool prepareMissionParentCleanup(BuildingObject* building);
	void completeMissionParentCleanup(uint64_t buildingID, uint64_t generation);

	bool acquireOutdoorSite(uint64_t ownerID, uint64_t generation,
			const KnightRaidParents::SpawnContext& context) override;
	bool releaseOutdoorSite(uint64_t ownerID, uint64_t generation) noexcept override;
	bool attachMission(uint64_t parentID, uint64_t parentGeneration,
			uint64_t ownerID, uint64_t generation) override;
	bool detachMission(uint64_t parentID, uint64_t parentGeneration,
			uint64_t ownerID, uint64_t generation) noexcept override;
	uint64_t createDormantActor(const std::string& templateName,
			uint64_t ownerID, uint64_t generation,
			const KnightRaidParents::SpawnContext& context) override;
	bool registerActor(uint64_t actorID, uint64_t ownerID,
			uint64_t generation, uint32_t templateCRC) override;
	bool exposeActor(uint64_t actorID) override;
	bool destroyActor(uint64_t actorID) noexcept override;
	bool actorRemoved(uint64_t actorID) const noexcept override;
	void scheduleCleanupRetry(uint64_t ownerID, uint64_t generation) noexcept override;
};

} // namespace KnightRaids
