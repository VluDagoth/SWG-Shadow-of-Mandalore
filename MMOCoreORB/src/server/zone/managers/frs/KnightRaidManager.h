#pragma once

#include <cstdint>
#include <string>

#include "engine/engine.h"
#include "server/zone/managers/frs/KnightRaidState.h"
#include "server/zone/objects/creature/CreatureObject.h"

namespace KnightRaids {

enum class ManagerCode : uint8_t {
	UPDATED,
	DUPLICATE,
	DISABLED,
	INELIGIBLE,
	NO_RECORD,
	STALE,
	CORRUPT
};

struct PendingRewardIntent {
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	Kind kind = Kind::NORMAL;
	uint32_t budget = 0;
	std::string stableKey;
};

// The native FRS worker supplies this bridge. It must atomically dedupe on
// stableKey and return true only after its own durable XP journal is committed.
class RewardDeliveryBridge {
public:
	virtual ~RewardDeliveryBridge() = default;
	virtual bool deliverRaidReward(CreatureObject* player,
			const PendingRewardIntent& intent) = 0;
};

struct CleanupReceipt {
	ManagerCode code = ManagerCode::STALE;
	Kind kind = Kind::NORMAL;
	Termination termination = Termination::NONE;
	PendingRewardIntent pendingReward;
};

class Manager {
	Manager() = default;
	Manager(const Manager&) = delete;
	Manager& operator=(const Manager&) = delete;

public:
	static Manager& instance();
	static const char* configKey();
	static const char* dataNamespace();
	static bool configuredEnabled();
	static bool initializedKnight(CreatureObject* player);
	static bool eligibleForRaid(CreatureObject* player);
	static bool readSnapshot(CreatureObject* player, Snapshot& snapshot);

	ManagerCode ensureSchedule(CreatureObject* player, uint64_t now,
			uint64_t initialDelay, Snapshot& result);
	ManagerCode beginDueWarning(CreatureObject* player, uint64_t now,
			uint64_t warningLead, uint64_t warningWindow, Snapshot& result);
	ManagerCode arm(CreatureObject* player, uint64_t generation, uint64_t now,
			uint64_t activeDuration, Snapshot& result);
	ManagerCode requestCleanup(CreatureObject* player, uint64_t generation,
			Termination termination, Snapshot& result);
	// The world coordinator may call this only after every owned actor is gone,
	// and an attached mission parent has acknowledged detachment.
	CleanupReceipt acknowledgePhysicalCleanup(CreatureObject* player,
			uint64_t generation, uint64_t now, uint64_t fullCooldown,
			uint64_t safeRetryDelay, Snapshot& result);
	// Called after restart-owned physical records have been verified absent or
	// cleaned. A durable CLEANUP decision is reconciled; WARNING/ACTIVE become a
	// server cancellation. The receipt carries a pending victory budget once.
	bool pendingReward(CreatureObject* player, PendingRewardIntent& intent);
	// Call only after RewardDeliveryBridge reports its durable idempotent ACK.
	ManagerCode acknowledgeReward(CreatureObject* player, uint64_t generation,
			const std::string& stableKey);
	CleanupReceipt recoverAfterPhysicalRestartCleanup(CreatureObject* player,
			uint64_t now, uint64_t fullCooldown, Snapshot& result);
};

} // namespace KnightRaids
