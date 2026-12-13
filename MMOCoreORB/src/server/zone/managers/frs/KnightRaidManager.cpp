#include "KnightRaidManager.h"

#include <climits>

#include "conf/ConfigManager.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/frs/EarnedFrsRewardConfig.h"
#include "server/zone/managers/frs/EarnedFrsRewardPolicy.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialManager.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/player/PlayerObject.h"

namespace KnightRaids {
namespace {

const char* snapshotKey() { return "snapshot"; }

enum class StoredSnapshot { MISSING, VALID, CORRUPT };

StoredSnapshot readStoredLocked(PlayerObject* ghost, Snapshot& snapshot) {
	if (ghost == nullptr) return StoredSnapshot::MISSING;
	const String encoded = ghost->getScreenPlayData(Manager::dataNamespace(), snapshotKey());
	if (encoded.isEmpty()) return StoredSnapshot::MISSING;
	return decode(encoded.toCharArray(), snapshot) ? StoredSnapshot::VALID : StoredSnapshot::CORRUPT;
}

bool readLocked(PlayerObject* ghost, Snapshot& snapshot) {
	return readStoredLocked(ghost, snapshot) == StoredSnapshot::VALID;
}

bool writeLocked(PlayerObject* ghost, const Snapshot& snapshot) {
	const std::string encoded = encode(snapshot);
	if (ghost == nullptr || encoded.empty())
		return false;
	ghost->setScreenPlayData(Manager::dataNamespace(), snapshotKey(), encoded.c_str());
	return ghost->getScreenPlayData(Manager::dataNamespace(), snapshotKey()) == encoded.c_str();
}

ManagerCode mapApply(ApplyCode code) {
	switch (code) {
	case ApplyCode::UPDATED: return ManagerCode::UPDATED;
	case ApplyCode::DUPLICATE: return ManagerCode::DUPLICATE;
	case ApplyCode::STALE: return ManagerCode::STALE;
	default: return ManagerCode::CORRUPT;
	}
}

bool addTime(uint64_t now, uint64_t delay, uint64_t& result) {
	if (now == 0 || delay == 0 || now > ULLONG_MAX - delay)
		return false;
	result = now + delay;
	return true;
}

} // namespace

Manager& Manager::instance() {
	static Manager manager;
	return manager;
}

const char* Manager::configKey() { return "Core3.Jedi.KnightRaidMode"; }
const char* Manager::dataNamespace() { return "KnightRaidsV1"; }

bool Manager::configuredEnabled() {
	return ConfigManager::instance()->getString(configKey(), "DISABLED") ==
			"NATIVE_KNIGHT_RAIDS";
}

bool Manager::initializedKnight(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() ||
			player->getPlayerObject() == nullptr || !EarnedFrsState::isEnabledFor(player))
		return false;
	const int council = EarnedFrsState::authoritativeCouncil(player);
	return EarnedFrsState::authoritativeRank(player) >= 0 &&
			(council == FrsManager::COUNCIL_LIGHT || council == FrsManager::COUNCIL_DARK);
}

bool Manager::eligibleForRaid(CreatureObject* player) {
	if (!initializedKnight(player) ||
			player->isDead() || player->isIncapacitated() || player->getZoneUnsafe() == nullptr ||
			player->getFactionStatus() != FactionStatus::OVERT)
		return false;
	PlayerObject* ghost = player->getPlayerObject();
	const String storedTrial = ghost->getScreenPlayData(
			PersonalJediTrials::Manager::dataNamespace(), "snapshot");
	if (storedTrial.isEmpty())
		return true;
	PersonalJediTrialState::Snapshot trial;
	if (!PersonalJediTrials::Manager::readSnapshot(player, trial) ||
			trial.ownerID != player->getObjectID())
		return false;
	return trial.phase == PersonalJediTrialState::Phase::NONE &&
			trial.retry != PersonalJediTrialState::RetryState::CLEANUP_PENDING &&
			trial.retry != PersonalJediTrialState::RetryState::BLOCKED &&
			trial.finalState != PersonalJediTrialState::FinalState::AWAITING_SHRINE &&
			trial.finalState != PersonalJediTrialState::FinalState::BEGUN && !trial.adminIntervened;
}

bool Manager::readSnapshot(CreatureObject* player, Snapshot& snapshot) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	return readLocked(ghost, snapshot) && snapshot.ownerID == player->getObjectID();
}

ManagerCode Manager::ensureSchedule(CreatureObject* player, uint64_t now,
		uint64_t initialDelay, Snapshot& result) {
	if (player == nullptr || !player->isPlayerCreature() || player->getObjectID() == 0)
		return ManagerCode::INELIGIBLE;
	if (!configuredEnabled())
		return ManagerCode::DISABLED;
	if (!initializedKnight(player))
		return ManagerCode::INELIGIBLE;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return ManagerCode::INELIGIBLE;
	Locker ghostLocker(ghost, player);
	const String stored = ghost->getScreenPlayData(dataNamespace(), snapshotKey());
	if (!stored.isEmpty()) {
		if (!decode(stored.toCharArray(), result) || result.ownerID != player->getObjectID())
			return ManagerCode::CORRUPT;
		return ManagerCode::DUPLICATE;
	}
	uint64_t appointment = 0;
	if (!addTime(now, initialDelay, appointment))
		return ManagerCode::CORRUPT;
	Snapshot created;
	created.ownerID = player->getObjectID();
	created.nextAppointment = appointment;
	if (!writeLocked(ghost, created))
		return ManagerCode::CORRUPT;
	result = created;
	return ManagerCode::UPDATED;
}

ManagerCode Manager::beginDueWarning(CreatureObject* player, uint64_t now,
		uint64_t warningLead, uint64_t warningWindow, Snapshot& result) {
	if (!configuredEnabled())
		return ManagerCode::DISABLED;
	if (!eligibleForRaid(player))
		return ManagerCode::INELIGIBLE;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	const StoredSnapshot stored = readStoredLocked(ghost, snapshot);
	if (stored != StoredSnapshot::VALID)
		return stored == StoredSnapshot::MISSING ? ManagerCode::NO_RECORD : ManagerCode::CORRUPT;
	if (snapshot.ownerID != player->getObjectID())
		return ManagerCode::CORRUPT;
	const ManagerCode code = mapApply(beginWarning(snapshot, snapshot.ownerID, now,
			warningLead, warningWindow));
	if (code == ManagerCode::UPDATED && !writeLocked(ghost, snapshot))
		return ManagerCode::CORRUPT;
	result = snapshot;
	return code;
}

ManagerCode Manager::arm(CreatureObject* player, uint64_t generation, uint64_t now,
		uint64_t activeDuration, Snapshot& result) {
	if (!configuredEnabled())
		return ManagerCode::DISABLED;
	if (!eligibleForRaid(player))
		return ManagerCode::INELIGIBLE;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	const StoredSnapshot stored = readStoredLocked(ghost, snapshot);
	if (stored != StoredSnapshot::VALID)
		return stored == StoredSnapshot::MISSING ? ManagerCode::NO_RECORD : ManagerCode::CORRUPT;
	if (snapshot.ownerID != player->getObjectID())
		return ManagerCode::CORRUPT;
	const ManagerCode code = mapApply(armRaid(snapshot, snapshot.ownerID, generation,
			now, activeDuration));
	if (code == ManagerCode::UPDATED && !writeLocked(ghost, snapshot))
		return ManagerCode::CORRUPT;
	result = snapshot;
	return code;
}

ManagerCode Manager::requestCleanup(CreatureObject* player, uint64_t generation,
		Termination termination, Snapshot& result) {
	if (player == nullptr || !player->isPlayerCreature())
		return ManagerCode::INELIGIBLE;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return ManagerCode::INELIGIBLE;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	const StoredSnapshot stored = readStoredLocked(ghost, snapshot);
	if (stored != StoredSnapshot::VALID)
		return stored == StoredSnapshot::MISSING ? ManagerCode::NO_RECORD : ManagerCode::CORRUPT;
	if (snapshot.ownerID != player->getObjectID())
		return ManagerCode::CORRUPT;
	uint32_t victoryBudget = 0;
	if (termination == Termination::VICTORY) {
		if (snapshot.phase == Phase::CLEANUP) {
			victoryBudget = snapshot.frozenRewardBudget;
		} else {
			EarnedFrsRewardPolicy::Config config;
			if (!EarnedFrsRewardConfig::current(config))
				return ManagerCode::CORRUPT;
			const EarnedFrsRewardPolicy::EventKind rewardKind =
					snapshot.kind == Kind::SIGNATURE ?
					EarnedFrsRewardPolicy::EventKind::RAID_SIGNATURE :
					EarnedFrsRewardPolicy::EventKind::RAID_NORMAL;
			victoryBudget = EarnedFrsRewardPolicy::eventBudget(config, rewardKind);
		}
	}
	const ManagerCode code = mapApply(beginCleanup(snapshot, snapshot.ownerID,
			generation, termination, victoryBudget));
	if (code == ManagerCode::UPDATED && !writeLocked(ghost, snapshot))
		return ManagerCode::CORRUPT;
	result = snapshot;
	return code;
}

CleanupReceipt Manager::acknowledgePhysicalCleanup(CreatureObject* player,
		uint64_t generation, uint64_t now, uint64_t fullCooldown,
		uint64_t safeRetryDelay, Snapshot& result) {
	CleanupReceipt receipt;
	if (player == nullptr || !player->isPlayerCreature()) {
		receipt.code = ManagerCode::INELIGIBLE;
		return receipt;
	}
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr) {
		receipt.code = ManagerCode::INELIGIBLE;
		return receipt;
	}
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	const StoredSnapshot stored = readStoredLocked(ghost, snapshot);
	if (stored != StoredSnapshot::VALID) {
		receipt.code = stored == StoredSnapshot::MISSING ? ManagerCode::NO_RECORD : ManagerCode::CORRUPT;
		return receipt;
	}
	if (snapshot.ownerID != player->getObjectID()) {
		receipt.code = ManagerCode::CORRUPT;
		return receipt;
	}
	receipt.kind = snapshot.kind;
	receipt.termination = snapshot.pendingTermination;
	receipt.code = mapApply(completeCleanup(snapshot, snapshot.ownerID, generation,
			now, fullCooldown, safeRetryDelay));
	if (receipt.code == ManagerCode::UPDATED) {
		if (!writeLocked(ghost, snapshot)) {
			receipt.code = ManagerCode::CORRUPT;
			return receipt;
		}
		if (snapshot.pendingRewardGeneration != 0)
			receipt.pendingReward = {snapshot.ownerID, snapshot.pendingRewardGeneration,
				snapshot.pendingRewardKind, snapshot.pendingRewardBudget,
				snapshot.pendingRewardKey};
	}
	result = snapshot;
	return receipt;
}

CleanupReceipt Manager::recoverAfterPhysicalRestartCleanup(CreatureObject* player,
		uint64_t now, uint64_t fullCooldown, Snapshot& result) {
	CleanupReceipt receipt;
	if (player == nullptr || !player->isPlayerCreature()) {
		receipt.code = ManagerCode::INELIGIBLE;
		return receipt;
	}
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr) {
		receipt.code = ManagerCode::INELIGIBLE;
		return receipt;
	}
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	const StoredSnapshot stored = readStoredLocked(ghost, snapshot);
	if (stored != StoredSnapshot::VALID) {
		receipt.code = stored == StoredSnapshot::MISSING ? ManagerCode::NO_RECORD : ManagerCode::CORRUPT;
		return receipt;
	}
	if (snapshot.ownerID != player->getObjectID()) {
		receipt.code = ManagerCode::CORRUPT;
		return receipt;
	}
	receipt.kind = snapshot.kind;
	receipt.termination = snapshot.phase == Phase::CLEANUP ?
			snapshot.pendingTermination : Termination::SERVER_CANCEL;
	receipt.code = mapApply(recoverAfterRestart(snapshot, snapshot.ownerID,
			now, fullCooldown));
	if (receipt.code == ManagerCode::UPDATED && !writeLocked(ghost, snapshot)) {
		receipt.code = ManagerCode::CORRUPT;
		return receipt;
	}
	if (receipt.code == ManagerCode::UPDATED && snapshot.pendingRewardGeneration != 0)
		receipt.pendingReward = {snapshot.ownerID, snapshot.pendingRewardGeneration,
			snapshot.pendingRewardKind, snapshot.pendingRewardBudget,
			snapshot.pendingRewardKey};
	result = snapshot;
	return receipt;
}


bool Manager::pendingReward(CreatureObject* player, PendingRewardIntent& intent) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.pendingRewardGeneration == 0)
		return false;
	intent = {snapshot.ownerID, snapshot.pendingRewardGeneration, snapshot.pendingRewardKind,
			snapshot.pendingRewardBudget, snapshot.pendingRewardKey};
	return true;
}

ManagerCode Manager::acknowledgeReward(CreatureObject* player, uint64_t generation,
		const std::string& stableKey) {
	if (player == nullptr || !player->isPlayerCreature() || generation == 0 || stableKey.empty())
		return ManagerCode::INELIGIBLE;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return ManagerCode::INELIGIBLE;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	const StoredSnapshot stored = readStoredLocked(ghost, snapshot);
	if (stored != StoredSnapshot::VALID)
		return stored == StoredSnapshot::MISSING ? ManagerCode::NO_RECORD : ManagerCode::CORRUPT;
	if (snapshot.ownerID != player->getObjectID())
		return ManagerCode::CORRUPT;
	if (snapshot.pendingRewardGeneration == 0)
		return generation == snapshot.lastResolvedGeneration ? ManagerCode::DUPLICATE : ManagerCode::STALE;
	if (snapshot.pendingRewardGeneration != generation || snapshot.pendingRewardKey != stableKey)
		return ManagerCode::STALE;
	snapshot.pendingRewardGeneration = 0;
	snapshot.pendingRewardBudget = 0;
	snapshot.pendingRewardKey.clear();
	if (!writeLocked(ghost, snapshot))
		return ManagerCode::CORRUPT;
	return ManagerCode::UPDATED;
}

} // namespace KnightRaids
