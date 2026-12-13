#pragma once

#include <cstdint>
#include <mutex>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "server/zone/managers/frs/KnightRaidLocationPolicy.h"
#include "server/zone/managers/frs/KnightRaidState.h"

namespace KnightRaids {

enum class Alignment : uint8_t { LIGHT = 1, DARK = 2 };
enum class CoordinatorCode : uint8_t {
	STARTED,
	VICTORY,
	UPDATED,
	DUPLICATE,
	STALE,
	INVALID,
	WORLD_FAILURE
};

struct RaidPlan {
	Kind kind = Kind::NORMAL;
	Alignment ownerAlignment = Alignment::LIGHT;
	std::vector<std::string> actorTemplates;
};

bool buildRaidPlan(Kind kind, Alignment ownerAlignment, RaidPlan& plan,
		int authoritativeRank = 0);

class WorldOperations {
public:
	virtual ~WorldOperations() = default;
	virtual bool acquireOutdoorSite(uint64_t ownerID, uint64_t generation,
			const KnightRaidParents::SpawnContext& context) = 0;
	// A lease/parent may be released only after every actor has been proved gone.
	virtual bool releaseOutdoorSite(uint64_t ownerID, uint64_t generation) noexcept = 0;
	virtual bool attachMission(uint64_t parentID, uint64_t parentGeneration,
			uint64_t ownerID, uint64_t generation) = 0;
	virtual bool detachMission(uint64_t parentID, uint64_t parentGeneration,
			uint64_t ownerID, uint64_t generation) noexcept = 0;
	// This receives an already-resolved position; registration occurs before exposure.
	virtual uint64_t createDormantActor(const std::string& templateName,
			uint64_t ownerID, uint64_t generation,
			const KnightRaidParents::SpawnContext& context) = 0;
	virtual bool registerActor(uint64_t actorID, uint64_t ownerID,
			uint64_t generation, uint32_t templateCRC) = 0;
	virtual bool exposeActor(uint64_t actorID) = 0;
	virtual bool destroyActor(uint64_t actorID) noexcept = 0;
	virtual bool actorRemoved(uint64_t actorID) const noexcept = 0;
	// The adapter owns the generation-safe deferred callback. The coordinator
	// retains its session and attachment when physical cleanup is incomplete.
	virtual void scheduleCleanupRetry(uint64_t ownerID, uint64_t generation) noexcept = 0;
};

class Coordinator {
	struct Actor {
		uint64_t id = 0;
		uint32_t templateCRC = 0;
		bool alive = true;
	};
	struct Session {
		uint64_t ownerID = 0;
		uint64_t generation = 0;
		SiteKind siteKind = SiteKind::NONE;
		uint64_t parentID = 0;
		uint64_t parentGeneration = 0;
		bool ownerParticipated = false;
		bool failed = false;
		bool publishing = true;
		bool cancelRequested = false;
		bool siteHeld = false;
		bool cleanupInProgress = false;
		uint32_t cleanupAttempts = 0;
		std::vector<Actor> actors;
	};

	WorldOperations& world;
	mutable std::mutex mutex;
	std::unordered_map<uint64_t, std::shared_ptr<Session>> sessions;
	std::unordered_map<uint64_t, uint64_t> actorOwners;

public:
	explicit Coordinator(WorldOperations& operations) : world(operations) {}
	CoordinatorCode publish(uint64_t ownerID, uint64_t generation,
			const LocationDecision& location, const RaidPlan& plan);
	CoordinatorCode recordOwnerDamage(uint64_t actorID, uint64_t attackerOwnerID,
			int64_t actualDamage, bool administrative);
	CoordinatorCode actorDied(uint64_t actorID, uint64_t attackerOwnerID,
			bool administrative);
	CoordinatorCode cleanup(uint64_t ownerID, uint64_t generation);
	bool contains(uint64_t ownerID, uint64_t generation) const;
};

} // namespace KnightRaids
