#pragma once

#include <cstdint>
#include <cstddef>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace server { namespace zone { namespace objects { namespace creature { class CreatureObject; } } } }
namespace server { namespace zone { namespace objects { namespace tangible { class TangibleObject; namespace threat { class ThreatMap; } } } } }

namespace EarnedFrsEvents {

// Tokens are process-local capabilities only. Durable delivery identity is the
// stable site/event identity or the strict raid key, never this counter.
struct Token {
	uint64_t value = 0;
	uint64_t eventID = 0;
	bool valid() const { return value != 0 && eventID != 0; }
};
enum class Faction : uint8_t { NONE = 0, REBEL = 1, IMPERIAL = 2 };

bool gcwActionRecent(uint64_t nowMillis, uint64_t lastActionMillis);
// The production GCW completion gate. Administrative visibility/God Mode does
// not disqualify a legitimate current earned-FRS member.
bool gcwEligibleEarnedMember(
		server::zone::objects::creature::CreatureObject* player);

struct GcwContribution {
	uint64_t playerID = 0;
	uint64_t damage = 0;
	uint64_t lastActionMillis = 0;
};

// Process-local, bounded combat accumulator. Each registered battlefield actor
// can be consumed once, and contributions remain attached to that actor's side.
class GcwContributionLedger {
	struct Actor { Faction faction = Faction::NONE; bool consumed = false; };
	struct Credit { uint64_t damage = 0; uint64_t lastActionMillis = 0; };
	std::map<uint64_t, Actor> actors;
	std::map<uint64_t, Credit> rebelTargets;
	std::map<uint64_t, Credit> imperialTargets;
	bool tainted = false;

public:
	static constexpr size_t MAX_ACTORS = 1024;
	static constexpr size_t MAX_PLAYERS = 256;
	bool registerActor(uint64_t actorID, Faction faction);
	bool recordActor(uint64_t actorID,
			const std::vector<GcwContribution>& contribution, bool eventTainted);
	bool contributionsForWinner(Faction winner,
			std::vector<GcwContribution>& output) const;
	bool isActor(uint64_t actorID, Faction* faction = nullptr) const;
};

class Registry {
	enum class CompletionState : uint8_t { OPEN, CLAIMED, FROZEN, COMPLETE };
	struct FrozenObligation {
		uint64_t playerID = 0;
		uint32_t xp = 0;
	};
	struct Event {
		std::string siteKey;
		uint64_t eventID = 0;
		uint64_t markerID = 0;
		float radius = 0;
		Faction winner = Faction::NONE;
		CompletionState completion = CompletionState::OPEN;
		GcwContributionLedger contributions;
		std::vector<FrozenObligation> frozenObligations;
	};
	std::mutex mutex;
	uint64_t nextToken = 1;
	std::map<uint64_t, Event> events;

public:
	static Registry& instance();
	Token begin(const std::string& siteKey, uint64_t markerID, float radius);
	bool registerActor(Token token, uint64_t actorID, Faction faction);
	bool recordActor(Token token, uint64_t actorID,
			const std::vector<GcwContribution>& contribution, bool tainted);
	bool recordRegisteredActor(uint64_t actorID,
			const std::vector<GcwContribution>& contribution, bool tainted);
	bool isCurrentActor(Token token, uint64_t actorID, Faction* faction = nullptr);
	bool complete(Token token, uint64_t markerID, Faction winner);
	bool retryComplete(Token token, Faction winner);
	bool winner(Token token, Faction& value);
	bool close(Token token);
};

void recordGcwNpcDeath(server::zone::objects::creature::CreatureObject* victim,
		server::zone::objects::tangible::threat::ThreatMap* threatMap);
bool deliverPendingGcwRewards(server::zone::objects::creature::CreatureObject* player);
bool settlePreparedEventRewards(server::zone::objects::creature::CreatureObject* player);

// `stableKey` is the canonical production form
// `raid:<owner-id>:<generation>:<numeric Kind>`.
// A PREPARED receipt blocks ordinary NPC grants, preventing the bounded NPC
// history from evicting its journal key during an interrupted raid delivery.
bool deliverRaidReward(server::zone::objects::creature::CreatureObject* player,
		const std::string& stableKey, uint64_t generation, uint32_t budget);
bool releaseRaidReceipt(server::zone::objects::creature::CreatureObject* player,
		const std::string& stableKey, uint64_t generation);
bool hasPendingRaidReceipt(server::zone::objects::creature::CreatureObject* player);

} // namespace EarnedFrsEvents
