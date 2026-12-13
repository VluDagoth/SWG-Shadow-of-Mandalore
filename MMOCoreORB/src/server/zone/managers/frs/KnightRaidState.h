#pragma once

#include <cstdint>
#include <string>


namespace KnightRaids {

enum class Phase : uint8_t {
	BETWEEN = 0,
	WARNING = 1,
	ACTIVE = 2,
	CLEANUP = 3
};

enum class Kind : uint8_t {
	NORMAL = 1,
	SIGNATURE = 2
};

enum class Termination : uint8_t {
	NONE = 0,
	VICTORY = 1,
	OWNER_DEFEATED = 2,
	ABANDONED = 3,
	ACTIVE_LOGOUT = 4,
	UNSAFE_WARNING = 5,
	SERVER_CANCEL = 6
};

enum class ApplyCode : uint8_t {
	UPDATED,
	DUPLICATE,
	STALE,
	INVALID
};

struct Snapshot {
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	Phase phase = Phase::BETWEEN;
	Kind kind = Kind::NORMAL;
	uint8_t normalWins = 0;
	uint64_t nextAppointment = 0;
	uint64_t warningDeadline = 0;
	uint64_t warningExpiry = 0;
	uint64_t activeDeadline = 0;
	Termination pendingTermination = Termination::NONE;
	// Victory budget is frozen with the durable CLEANUP decision, before any
	// physical actor destruction. Restart reconciliation must reuse this value.
	uint32_t frozenRewardBudget = 0;
	uint64_t lastResolvedGeneration = 0;
	// A victory survives physical cleanup/restart until the FRS delivery bridge ACKs it.
	uint64_t pendingRewardGeneration = 0;
	Kind pendingRewardKind = Kind::NORMAL;
	uint32_t pendingRewardBudget = 0;
	std::string pendingRewardKey;
};

std::string rewardKey(uint64_t ownerID, uint64_t generation, Kind kind);

bool validate(const Snapshot& snapshot);
std::string encode(const Snapshot& snapshot);
bool decode(const std::string& encoded, Snapshot& snapshot);

ApplyCode beginWarning(Snapshot& snapshot, uint64_t ownerID, uint64_t now,
		uint64_t warningLead, uint64_t warningWindow);
ApplyCode armRaid(Snapshot& snapshot, uint64_t ownerID, uint64_t generation,
		uint64_t now, uint64_t activeDuration);
ApplyCode beginCleanup(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, Termination termination, uint32_t victoryBudget);
ApplyCode completeCleanup(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, uint64_t now, uint64_t fullCooldown,
		uint64_t safeRetryDelay);
ApplyCode recoverAfterRestart(Snapshot& snapshot, uint64_t ownerID,
		uint64_t now, uint64_t fullCooldown);

} // namespace KnightRaids
