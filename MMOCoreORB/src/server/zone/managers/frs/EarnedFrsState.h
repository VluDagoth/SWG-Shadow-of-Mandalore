#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace server {
namespace zone {
namespace managers {
namespace frs {
class FrsManager;
}
}
namespace objects {
namespace creature {
class CreatureObject;
}
namespace player {
class PlayerObject;
}
}
}
}

namespace EarnedFrsState {

enum class Mode {
	LEGACY_COMPETITIVE,
	EARNED_RANKS
};

enum class MembershipProvenance {
	NONE,
	LEGACY_RECOGNIZED,
	CUSTOM_TRANSITION
};

enum class CustomAdmissionCode {
	COMPLETE = 0,
	PROJECTION_PENDING,
	DISABLED,
	INVALID_PLAYER,
	INVALID_AUTHORITY,
	CONFLICT,
	CORRUPT_STATE
};

enum class RobeEntitlementState {
	ENTITLED,
	DELIVERED
};

enum class RobeRecoveryRoute {
	FAIL_CLOSED,
	LEGACY_FALLBACK,
	EARNED_JOURNAL
};

struct RobeEntitlement {
	int rewardRank = -1;
	RobeEntitlementState state = RobeEntitlementState::ENTITLED;
	uint64_t playerID = 0;
	uint64_t rewardNonce = 0;
	int council = 0;
	std::string objectTemplate;
	uint64_t itemID = 0;
	uint64_t parentID = 0;
};

struct CustomAdmissionResult {
	CustomAdmissionCode code = CustomAdmissionCode::CORRUPT_STATE;
	uint64_t transitionNonce = 0;
	uint64_t rankZeroRewardNonce = 0;
	int council = 0;
};

enum class TrainingCode {
	READY = 0,
	COMPLETE,
	DISABLED,
	INVALID_PLAYER,
	INVALID_TRAINER,
	NOT_MEMBER,
	MAX_RANK,
	INSUFFICIENT_XP,
	STALE_QUOTE,
	CORRUPT_STATE,
	PROJECTION_PENDING
};

struct TrainingQuote {
	TrainingCode code = TrainingCode::CORRUPT_STATE;
	uint64_t nonce = 0;
	int council = 0;
	int currentRank = -1;
	int nextRank = -1;
	int cost = 0;
	int experience = 0;
};

struct TrainingResult {
	TrainingCode code = TrainingCode::CORRUPT_STATE;
	int currentRank = -1;
	int experience = 0;
};

enum class RewardDeliveryCode {
	AWARDED = 0,
	DUPLICATE,
	CAPPED,
	DISABLED,
	INVALID_PLAYER,
	NOT_MEMBER,
	CORRUPT_STATE
};

struct NpcDeathRewardSource {
	uint64_t victimID = 0;
	uint64_t lifeSequence = 0;
	uint64_t deathTime = 0;

	bool isValid() const {
		return victimID != 0 && lifeSequence != 0 && deathTime != 0;
	}
};

struct RewardDeliveryResult {
	RewardDeliveryCode code = RewardDeliveryCode::CORRUPT_STATE;
	int awarded = 0;
	int experience = -1;
};

inline const char* configKey() {
	return "Core3.Jedi.FrsProgressionMode";
}

inline const char* dataNamespace() {
	return "EarnedFrsState";
}

inline const char* customTransitionKey() {
	return "customTransition";
}

inline const char* customTransitionDoneKey() {
	return "customTransitionDone";
}

inline const char* robeEntitlementsKey() {
	return "robeEntitlements";
}

inline Mode parseMode(const std::string& value) {
	return value == "EARNED_RANKS" ? Mode::EARNED_RANKS : Mode::LEGACY_COMPETITIVE;
}

Mode configuredMode();
bool isEnabled();
bool isEnabledFor(server::zone::objects::creature::CreatureObject* player);
bool hasPreparedExternalReward(
		server::zone::objects::creature::CreatureObject* player);

// Must complete before login projection or any FRS XP award/debit. The durable
// PENDING journal is written before legacy rank/XP are reset and COMMITTED last.
bool ensureMigrated(server::zone::objects::creature::CreatureObject* player,
		bool notifyClient = false);

void notifyVluKnightReset(server::zone::objects::creature::CreatureObject* player);

// True only for a successfully migrated legacy member whose archived native
// council/rank and recognized Knight skill state agreed before the reset.
bool hasLegacyRecognizedIdentity(
		server::zone::objects::creature::CreatureObject* player);
// One-time migration decision: an empty journal for a proven legacy Knight becomes
// the durable rank-zero entitlement; existing valid E/D history is never changed.
bool ensureLegacyRankZeroRobeEntitlement(
		server::zone::objects::creature::CreatureObject* player);
// Classify recovery without granting anything. A canonical committed nonmember
// remains on the pre-Knight legacy path; malformed/incomplete member evidence
// never falls through to Lua giveItem.
RobeRecoveryRoute robeRecoveryRoute(
		server::zone::objects::creature::CreatureObject* player);

// Capture only the historical post-9 lightsaber-master skill before the load
// path can project newly added rank-11 schematic groups. A plain legacy rank-11
// box or later schematic presence is not evidence of this entitlement.
bool captureLegacyGen5Entitlement(
		server::zone::objects::creature::CreatureObject* player);
bool hasLegacyGen5Entitlement(
		server::zone::objects::creature::CreatureObject* player);

// Strict reusable robe reward protocol. Only the five ranks that introduce a
// new canonical council robe are valid entitlement keys.
const char* canonicalRobeTemplate(int council, int rewardRank);
bool encodeRobeEntitlements(const std::vector<RobeEntitlement>& entitlements,
		std::string& encoded);
bool decodeRobeEntitlements(const std::string& encoded,
		std::vector<RobeEntitlement>& entitlements);
bool ensureRobeEntitlementLocked(
		server::zone::objects::player::PlayerObject* ghost,
		uint64_t playerID, int council, int rewardRank, uint64_t excludedNonce,
		RobeEntitlement& entitlement);
bool nextPendingRobeEntitlementLocked(
		server::zone::objects::player::PlayerObject* ghost,
		uint64_t playerID, RobeEntitlement& entitlement);
bool markRobeEntitlementDeliveredLocked(
		server::zone::objects::player::PlayerObject* ghost,
		const RobeEntitlement& entitled, uint64_t itemID, uint64_t parentID,
		RobeEntitlement& delivered);
bool rollbackRobeEntitlementLocked(
		server::zone::objects::player::PlayerObject* ghost,
		const RobeEntitlement& delivered);

// Native-only guarded Shrine adapter. The caller must first persist and verify
// the matching personal-trial BEGUN authority. Replays are idempotent only for
// the exact player, transition nonce, council, and rank-zero entitlement.
CustomAdmissionResult admitCustomKnight(
		server::zone::objects::creature::CreatureObject* player,
		uint64_t transitionNonce, int council, bool notifyClient = true);
bool verifyCustomKnightAdmission(
		server::zone::objects::creature::CreatureObject* player,
		uint64_t transitionNonce, int council);
// The Personal Jedi Trial manager calls this only after it has durably moved
// the exact matching transition to DONE. Until this marker exists, native FRS
// XP and training remain unavailable so an interrupted admission cannot race
// ahead of its own recovery.
bool markCustomKnightTransitionDone(
		server::zone::objects::creature::CreatureObject* player,
		uint64_t transitionNonce, int council);

int authoritativeRank(server::zone::objects::creature::CreatureObject* player);
int authoritativeCouncil(server::zone::objects::creature::CreatureObject* player);
int authoritativeExperience(server::zone::objects::creature::CreatureObject* player);
void syncExperience(server::zone::objects::creature::CreatureObject* player);
RewardDeliveryResult awardNpcDeathReward(
		server::zone::objects::creature::CreatureObject* player,
		const NpcDeathRewardSource& source, int requestedExperience,
		bool notifyClient = true, bool trustedPreparedEventDelivery = false);

int trainingCostForNextRank(
		server::zone::managers::frs::FrsManager* manager, int nextRank);
bool canDiscussTraining(
		server::zone::objects::creature::CreatureObject* player,
		server::zone::objects::creature::CreatureObject* trainer);
TrainingQuote prepareTraining(
		server::zone::managers::frs::FrsManager* manager,
		server::zone::objects::creature::CreatureObject* player,
		server::zone::objects::creature::CreatureObject* trainer);
TrainingResult commitTraining(
		server::zone::managers::frs::FrsManager* manager,
		server::zone::objects::creature::CreatureObject* player,
		server::zone::objects::creature::CreatureObject* trainer,
		uint64_t nonce);
bool recoverTraining(
		server::zone::objects::creature::CreatureObject* player,
		bool notifyClient = false);

} // namespace EarnedFrsState
