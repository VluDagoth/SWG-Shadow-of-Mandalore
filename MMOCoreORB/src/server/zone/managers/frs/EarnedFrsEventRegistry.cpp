#include "EarnedFrsEventRegistry.h"
#include "EarnedFrsGcwJournal.h"
#include "EarnedFrsRewardPolicy.h"
#include "EarnedFrsRewardConfig.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/frs/KnightRaidState.h"
#include "server/zone/managers/frs/KnightRaidManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/chat/StringIdChatParameter.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/tangible/threat/ThreatMap.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "templates/faction/Factions.h"
#include <sstream>
#include <climits>
#include <algorithm>
#include <set>
#include <vector>

namespace EarnedFrsEvents {
namespace {
const char* const RAID_RECEIPT_KEY = "raidReceipt";
struct RaidKey {
	uint64_t owner = 0;
	uint64_t generation = 0;
	uint64_t kind = 0;
};

struct Receipt {
	RaidKey key;
	uint32_t budget = 0;
	bool paid = false;
};

bool strictUint(const std::string& text, uint64_t& value) {
	if (text.empty())
		return false;

	value = 0;
	for (char character : text) {
		if (character < '0' || character > '9')
			return false;

		const uint64_t digit = static_cast<uint64_t>(character - '0');
		if (value > (UINT64_MAX - digit) / 10)
			return false;
		value = value * 10 + digit;
	}

	return value != 0 && std::to_string(value) == text;
}

bool parseKey(const std::string& text, uint64_t generation, RaidKey& key) {
	if (text.empty() || text.back() == ':')
		return false;

	std::vector<std::string> parts;
	std::stringstream stream(text);
	std::string part;
	while (std::getline(stream, part, ':'))
		parts.push_back(part);

	if (parts.size() != 4 || parts[0] != "raid" ||
			!strictUint(parts[1], key.owner) ||
			!strictUint(parts[2], key.generation) ||
			key.generation != generation ||
			!strictUint(parts[3], key.kind) ||
			(key.kind != static_cast<uint64_t>(KnightRaids::Kind::NORMAL) &&
			 key.kind != static_cast<uint64_t>(KnightRaids::Kind::SIGNATURE)))
		return false;

	if (KnightRaids::rewardKey(key.owner, key.generation,
			static_cast<KnightRaids::Kind>(key.kind)) != text)
		return false;

	return true;
}

std::string encode(const Receipt& receipt) {
	return std::string("1;") + std::to_string(receipt.key.owner) + ";" +
			std::to_string(receipt.key.generation) + ";" +
			std::to_string(receipt.key.kind) + ";" +
			std::to_string(receipt.budget) + ";" +
			(receipt.paid ? "P" : "R");
}

bool decode(const String& raw, Receipt& receipt) {
	const std::string encoded = raw.toCharArray();
	if (encoded.empty() || encoded.back() == ';')
		return false;

	std::stringstream stream(encoded);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ';'))
		fields.push_back(field);

	uint64_t budget = 0;
	Receipt decoded;
	if (fields.size() != 6 || fields[0] != "1" ||
			!strictUint(fields[1], decoded.key.owner) ||
			!strictUint(fields[2], decoded.key.generation) ||
			!strictUint(fields[3], decoded.key.kind) ||
			(decoded.key.kind != static_cast<uint64_t>(KnightRaids::Kind::NORMAL) &&
			 decoded.key.kind != static_cast<uint64_t>(KnightRaids::Kind::SIGNATURE)) ||
			!strictUint(fields[4], budget) || budget > INT_MAX ||
			(fields[5] != "R" && fields[5] != "P"))
		return false;

	decoded.budget = static_cast<uint32_t>(budget);
	decoded.paid = fields[5] == "P";
	if (encode(decoded) != encoded)
		return false;

	receipt = decoded;
	return true;
}

bool same(const RaidKey& first, const RaidKey& second) {
	return first.owner == second.owner &&
			first.generation == second.generation &&
			first.kind == second.kind;
}

bool parseGcwReceipt(const String& raw, std::string& site, uint64_t& eventID,
		uint32_t& xp, bool& paid) {
	const std::string encoded = raw.toCharArray();
	std::vector<std::string> fields; std::stringstream stream(encoded); std::string field;
	while (std::getline(stream, field, ';')) fields.push_back(field);
	uint64_t amount = 0;
	if (fields.size() != 5 || fields[0] != "1" || !isGcwSiteAllowed(fields[1]) ||
			!strictUint(fields[2], eventID) || !strictUint(fields[3], amount) ||
			amount > MAX_GCW_OBLIGATION_XP || (fields[4] != "R" && fields[4] != "P")) return false;
	site = fields[1]; xp = static_cast<uint32_t>(amount); paid = fields[4] == "P";
	return encoded == std::string("1;") + site + ";" + std::to_string(eventID) + ";" +
			std::to_string(xp) + ";" + (paid ? "P" : "R");
}
}

bool isCanonicalPaidRaidReceipt(const std::string& raw, uint64_t ownerID) {
	Receipt receipt;
	return decode(String(raw.c_str()), receipt) && receipt.paid &&
			receipt.key.owner == ownerID;
}

bool isCanonicalPaidGcwReceipt(const std::string& raw) {
	std::string site; uint64_t eventID = 0; uint32_t xp = 0; bool paid = false;
	return parseGcwReceipt(String(raw.c_str()), site, eventID, xp, paid) && paid;
}

bool gcwReceiptAllowsPreparation(const std::string& existing,
		const std::string& site, uint64_t eventID, uint32_t xp) {
	if (!isGcwSiteAllowed(site) || eventID == 0 || xp == 0 || xp > MAX_GCW_OBLIGATION_XP)
		return false;
	if (existing.empty())
		return true;
	const std::string prefix = std::string("1;") + site + ";" +
			std::to_string(eventID) + ";" + std::to_string(xp) + ";";
	if (existing == prefix + "R" || existing == prefix + "P")
		return true;
	std::string oldSite; uint64_t oldEventID = 0; uint32_t oldXp = 0; bool oldPaid = false;
	return parseGcwReceipt(String(existing.c_str()), oldSite, oldEventID, oldXp, oldPaid) && oldPaid;
}

bool GcwContributionLedger::registerActor(uint64_t actorID, Faction faction) {
	if (actorID == 0 || faction == Faction::NONE)
		return false;
	auto existing = actors.find(actorID);
	if (existing != actors.end())
		return existing->second.faction == faction;
	if (actors.size() >= MAX_ACTORS)
		return false;
	actors[actorID] = {faction, false};
	return true;
}

bool gcwActionRecent(uint64_t nowMillis, uint64_t lastActionMillis) {
	return lastActionMillis != 0 && nowMillis >= lastActionMillis &&
			nowMillis - lastActionMillis <= 10ULL * 60ULL * 1000ULL;
}

bool gcwEligibleEarnedMember(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	PlayerObject* ghost = player->getPlayerObject();
	return ghost != nullptr && ghost->getFrsData() != nullptr &&
			EarnedFrsState::authoritativeRank(player) >= 0;
}

bool GcwContributionLedger::recordActor(uint64_t actorID,
		const std::vector<GcwContribution>& contribution, bool eventTainted) {
	auto actor = actors.find(actorID);
	if (actor == actors.end() || actor->second.consumed)
		return false;
	actor->second.consumed = true;
	if (eventTainted) {
		tainted = true;
		return false;
	}
	if (contribution.empty() || contribution.size() > MAX_PLAYERS)
		return false;
	std::map<uint64_t, Credit>& target = actor->second.faction == Faction::REBEL ?
			rebelTargets : imperialTargets;
	std::set<uint64_t> seen;
	for (const auto& row : contribution) {
		if (row.playerID == 0 || row.damage == 0 || row.lastActionMillis == 0 ||
				!seen.insert(row.playerID).second)
			return false;
		auto existing = target.find(row.playerID);
		if ((existing == target.end() && target.size() >= MAX_PLAYERS) ||
				(existing != target.end() && UINT64_MAX - existing->second.damage < row.damage))
			return false;
	}
	for (const auto& row : contribution) {
		Credit& credit = target[row.playerID];
		credit.damage += row.damage;
		credit.lastActionMillis = std::max(credit.lastActionMillis, row.lastActionMillis);
	}
	return true;
}

bool GcwContributionLedger::contributionsForWinner(Faction winner,
		std::vector<GcwContribution>& output) const {
	output.clear();
	if (winner == Faction::NONE)
		return false;
	if (tainted)
		return true;
	const std::map<uint64_t, Credit>& source = winner == Faction::REBEL ?
			imperialTargets : rebelTargets;
	for (const auto& row : source)
		output.push_back({row.first, row.second.damage, row.second.lastActionMillis});
	return true;
}

bool GcwContributionLedger::isActor(uint64_t actorID, Faction* faction) const {
	auto actor = actors.find(actorID);
	if (actor == actors.end())
		return false;
	if (faction != nullptr)
		*faction = actor->second.faction;
	return true;
}

Registry& Registry::instance() { static Registry registry; return registry; }
Token Registry::begin(const std::string& siteKey, uint64_t markerID, float radius) {
	std::lock_guard<std::mutex> lock(mutex);
	if (!isGcwSiteAllowed(siteKey) || markerID == 0 ||
			(radius != 128.f && radius != 256.f) || nextToken == 0 ||
			events.size() >= 64) return {};
	for (const auto& entry : events)
		if (entry.second.siteKey == siteKey && entry.second.completion != CompletionState::COMPLETE) return {};
	ObjectManager* objectManager = ObjectManager::instance();
	String before; if (!objectManager->readEarnedFrsGcwJournal(before)) return {};
	GcwJournal journal; uint64_t eventID = 0;
	if (!decodeGcwJournal(before.toCharArray(), journal)) return {};
	for (auto it = journal.events.begin(); it != journal.events.end(); ++it) {
		if (it->site == siteKey && it->state == GcwJournalState::ACTIVE) {
			const uint64_t staleEventID = it->eventID;
			if (!cancelGcwJournalEvent(journal, siteKey, staleEventID)) return {};
			break;
		}
	}
	if (!beginGcwJournalEvent(journal, siteKey, eventID)) return {};
	const std::string encoded = encodeGcwJournal(journal);
	if (encoded.empty() || !objectManager->commitEarnedFrsGcwJournal(before, encoded.c_str())) return {};
	const uint64_t token = nextToken++;
	Event event; event.siteKey = siteKey; event.eventID = eventID; event.markerID = markerID;
	event.radius = radius; events[token] = event;
	return {token, eventID};
}
bool Registry::registerActor(Token token, uint64_t actorID, Faction faction) {
	std::lock_guard<std::mutex> lock(mutex); auto event = events.find(token.value);
	if (!token.valid() || actorID == 0 || faction == Faction::NONE || event == events.end() ||
			event->second.eventID != token.eventID ||
			event->second.completion != CompletionState::OPEN) return false;
	return event->second.contributions.registerActor(actorID, faction);
}
bool Registry::recordActor(Token token, uint64_t actorID,
		const std::vector<GcwContribution>& contribution, bool tainted) {
	std::lock_guard<std::mutex> lock(mutex); auto event = events.find(token.value);
	if (!token.valid() || actorID == 0 ||
			event == events.end() || event->second.eventID != token.eventID ||
			event->second.completion != CompletionState::OPEN) return false;
	return event->second.contributions.recordActor(actorID, contribution, tainted);
}
bool Registry::isCurrentActor(Token token, uint64_t actorID, Faction* faction) {
	std::lock_guard<std::mutex> lock(mutex); auto event = events.find(token.value);
	if (!token.valid() || actorID == 0 || event == events.end() || event->second.eventID != token.eventID) return false;
	return event->second.completion == CompletionState::OPEN &&
			event->second.contributions.isActor(actorID, faction);
}
bool Registry::complete(Token token, uint64_t markerID, Faction winner) {
	Event frozen;
	std::vector<GcwContribution> contributions;
	std::vector<GcwObligation> obligations;
	bool intentFrozen = false;
	{
		std::lock_guard<std::mutex> lock(mutex); auto event = events.find(token.value);
		if (!token.valid() || winner == Faction::NONE || event == events.end() ||
				event->second.eventID != token.eventID)
			return false;
		if (event->second.completion == CompletionState::FROZEN) {
			if (markerID != 0 || event->second.winner != winner)
				return false;
			for (const auto& row : event->second.frozenObligations)
				obligations.push_back({row.playerID, row.xp, false});
			intentFrozen = true;
		} else if (event->second.completion == CompletionState::OPEN) {
			if (markerID == 0 || event->second.markerID != markerID ||
					!event->second.contributions.contributionsForWinner(winner, contributions))
				return false;
		} else {
			return false;
		}
		event->second.completion = CompletionState::CLAIMED;
		frozen = event->second;
	}
	auto abandonClaim = [&]() {
		std::lock_guard<std::mutex> lock(mutex);
		auto event = events.find(token.value);
		if (event != events.end() && event->second.eventID == token.eventID &&
				event->second.completion == CompletionState::CLAIMED)
			event->second.completion = intentFrozen ? CompletionState::FROZEN : CompletionState::OPEN;
		return false;
	};
	if (!intentFrozen) {
		ManagedReference<SceneObject*> marker = Core::getObjectBroker()->lookUp(markerID).castTo<SceneObject*>();
		if (marker == nullptr) return abandonClaim();
		std::vector<EarnedFrsRewardPolicy::Participation> participation;
		Time completionTime;
		for (const auto& row : contributions) {
			EarnedFrsRewardPolicy::Participation evidence;
			evidence.actorID = row.playerID; evidence.currentFightDamage = row.damage;
			evidence.ownerHasCurrentAction = true;
			ManagedReference<CreatureObject*> player = Core::getObjectBroker()->lookUp(row.playerID).castTo<CreatureObject*>();
			if (player != nullptr && player->isPlayerCreature()) {
				PlayerObject* ghost = player->getPlayerObject();
				evidence.sameZoneAndCell = player->getZone() == marker->getZone() &&
						player->getParentID() == marker->getParentID();
				const bool recentlyActive = gcwActionRecent(completionTime.getMiliTime(),
						row.lastActionMillis);
				evidence.nearbyAliveOnline = player->isOnline() && !player->isDead() &&
						!player->isIncapacitated() && recentlyActive &&
						player->isInRange(marker, frozen.radius);
				evidence.eligibleEarnedMember = gcwEligibleEarnedMember(player);
				evidence.opposingCouncil = ghost != nullptr && ghost->getFrsData() != nullptr &&
						(winner == Faction::REBEL ?
						(player->getFaction() == Factions::FACTIONREBEL && ghost->getFrsData()->getCouncilType() == 1) :
						(player->getFaction() == Factions::FACTIONIMPERIAL && ghost->getFrsData()->getCouncilType() == 2));
			}
			participation.push_back(evidence);
		}
		EarnedFrsRewardPolicy::Config config;
		if (!EarnedFrsRewardConfig::current(config)) return abandonClaim();
		const auto awards = EarnedFrsRewardPolicy::apportion(config,
				{EarnedFrsRewardPolicy::EventKind::GCW_VICTORY, frozen.eventID},
				EarnedFrsRewardPolicy::eventBudget(config, EarnedFrsRewardPolicy::EventKind::GCW_VICTORY),
				participation);
		for (const auto& award : awards)
			obligations.push_back({award.recipientID, award.xp, false});
		{
			std::lock_guard<std::mutex> lock(mutex);
			auto event = events.find(token.value);
			if (event == events.end() || event->second.eventID != token.eventID ||
					event->second.completion != CompletionState::CLAIMED)
				return false;
			event->second.winner = winner;
			event->second.frozenObligations.clear();
			for (const auto& row : obligations)
				event->second.frozenObligations.push_back({row.playerID, row.xp});
			intentFrozen = true;
			frozen = event->second;
		}
	}
	ObjectManager* objectManager = ObjectManager::instance(); String before;
	if (!objectManager->readEarnedFrsGcwJournal(before)) return abandonClaim();
	GcwJournal journal;
	if (!decodeGcwJournal(before.toCharArray(), journal) || !completeGcwJournalEvent(journal,
			frozen.siteKey, frozen.eventID, static_cast<uint8_t>(winner), obligations)) return abandonClaim();
	const std::string encoded = encodeGcwJournal(journal);
	if (encoded.empty() || !objectManager->commitEarnedFrsGcwJournal(before, encoded.c_str()))
		return abandonClaim();
	{
		std::lock_guard<std::mutex> lock(mutex);
		auto event = events.find(token.value);
		if (event == events.end() || event->second.eventID != token.eventID ||
				event->second.completion != CompletionState::CLAIMED)
			return false;
		event->second.winner = winner;
		event->second.completion = CompletionState::COMPLETE;
	}
	for (const auto& obligation : obligations) {
		ManagedReference<CreatureObject*> recipient = Core::getObjectBroker()->lookUp(
				obligation.playerID).castTo<CreatureObject*>();
		if (recipient != nullptr && recipient->isOnline())
			deliverPendingGcwRewards(recipient);
	}
	return true;
}

bool Registry::retryComplete(Token token, Faction winner) {
	return complete(token, 0, winner);
}
bool Registry::winner(Token token, Faction& value) {
	std::lock_guard<std::mutex> lock(mutex); auto event = events.find(token.value);
	if (!token.valid() || event == events.end() || event->second.eventID != token.eventID ||
			event->second.completion != CompletionState::COMPLETE ||
			event->second.winner == Faction::NONE) return false;
	value = event->second.winner; return true;
}
bool Registry::close(Token token) {
	Event frozen;
	{
		std::lock_guard<std::mutex> lock(mutex); auto event = events.find(token.value);
		if (!token.valid() || event == events.end() || event->second.eventID != token.eventID)
			return false;
		if (event->second.completion == CompletionState::COMPLETE) {
			events.erase(event);
			return true;
		}
		if (event->second.completion != CompletionState::OPEN)
			return false;
		event->second.completion = CompletionState::CLAIMED;
		frozen = event->second;
	}
	auto abandonClaim = [&]() {
		std::lock_guard<std::mutex> lock(mutex);
		auto event = events.find(token.value);
		if (event != events.end() && event->second.eventID == token.eventID &&
				event->second.completion == CompletionState::CLAIMED)
			event->second.completion = CompletionState::OPEN;
		return false;
	};
	{
		ObjectManager* objectManager = ObjectManager::instance(); String before;
		if (!objectManager->readEarnedFrsGcwJournal(before)) return abandonClaim();
		GcwJournal journal;
		if (!decodeGcwJournal(before.toCharArray(), journal) || !cancelGcwJournalEvent(journal,
				frozen.siteKey, frozen.eventID)) return abandonClaim();
		const std::string encoded = encodeGcwJournal(journal);
		if (encoded.empty() || !objectManager->commitEarnedFrsGcwJournal(before, encoded.c_str()))
			return abandonClaim();
	}
	std::lock_guard<std::mutex> lock(mutex); auto event = events.find(token.value);
	if (event == events.end() || event->second.eventID != token.eventID ||
			event->second.completion != CompletionState::CLAIMED) return false;
	events.erase(event); return true;
}

void recordGcwNpcDeath(CreatureObject* victim, ThreatMap* threatMap) {
	if (victim == nullptr || threatMap == nullptr) return;
	std::vector<EarnedFrsParticipationEvidence> evidence;
	threatMap->copyEarnedParticipation(evidence);
	struct Credit { uint64_t damage = 0; uint64_t lastActionMillis = 0; };
	std::map<uint64_t, Credit> owners; std::set<uint64_t> direct;
	for (const auto& row : evidence)
		if (!row.creaturePet && row.actorID != 0 && row.effectiveDamage != 0 && row.creditActive)
			direct.insert(row.actorID);
	for (const auto& row : evidence) {
		const uint64_t owner = row.creaturePet ? row.petOwnerID : row.actorID;
		if (owner != 0 && row.effectiveDamage != 0 && row.creditActive &&
				(!row.creaturePet || direct.count(owner) != 0) &&
				row.lastDamageMillis != 0 &&
				UINT64_MAX - owners[owner].damage >= row.effectiveDamage) {
			owners[owner].damage += row.effectiveDamage;
			owners[owner].lastActionMillis = std::max(owners[owner].lastActionMillis,
					static_cast<uint64_t>(row.lastDamageMillis));
		}
	}
	std::vector<GcwContribution> contribution;
	for (const auto& row : owners)
		contribution.push_back({row.first, row.second.damage, row.second.lastActionMillis});
	Registry::instance().recordRegisteredActor(victim->getObjectID(), contribution,
			threatMap->isEarnedEventTainted() || threatMap->isEarnedParticipationOverflowed());
}

bool Registry::recordRegisteredActor(uint64_t actorID,
		const std::vector<GcwContribution>& contribution, bool tainted) {
	std::lock_guard<std::mutex> lock(mutex);
	Event* found = nullptr;
	for (auto& entry : events) {
		if (entry.second.completion == CompletionState::OPEN &&
				entry.second.contributions.isActor(actorID)) {
			if (found != nullptr) return false;
			found = &entry.second;
		}
	}
	return found != nullptr && found->contributions.recordActor(actorID, contribution, tainted);
}

bool deliverPendingGcwRewards(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature()) return false;
	Locker playerLocker(player); PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isPersistent()) return false;
	Locker ghostLocker(ghost, player);
	ObjectManager* objectManager = ObjectManager::instance();
	bool delivered = false;
	for (;;) {
		String before; GcwJournal journal;
		if (!objectManager->readEarnedFrsGcwJournal(before)) return false;
		if (!decodeGcwJournal(before.toCharArray(), journal)) return false;
		GcwJournalEvent* pendingEvent = nullptr; GcwObligation* pending = nullptr;
		for (auto& event : journal.events) for (auto& obligation : event.obligations)
			if (!obligation.paid && obligation.playerID == player->getObjectID() &&
					(pendingEvent == nullptr || event.eventID < pendingEvent->eventID)) {
				pendingEvent = &event; pending = &obligation;
			}
		if (pendingEvent == nullptr) return delivered;
		const String receiptKey = "gcwReceipt";
		const String prepared = String("1;") + pendingEvent->site.c_str() + ";" +
				String::valueOf(pendingEvent->eventID) + ";" + String::valueOf(pending->xp) + ";R";
		const String paid = prepared.subString(0, prepared.length() - 1) + "P";
		const String existing = ghost->getScreenPlayData(EarnedFrsState::dataNamespace(), receiptKey);
		if (!gcwReceiptAllowsPreparation(existing.toCharArray(), pendingEvent->site,
				pendingEvent->eventID, pending->xp)) return false;
		if (existing != paid) {
			if (!ghost->getScreenPlayData(EarnedFrsState::dataNamespace(), "training").isEmpty() ||
					!ghost->getScreenPlayData(EarnedFrsState::dataNamespace(), "rewardPending").isEmpty())
				return false;
			ObjectOutputStream beforePrepared(4096, 4096);
			ghost->writeObject(&beforePrepared);
			const bool beforePreparedUpdated = ghost->_isUpdated();
			const uint32 beforePreparedCrc = ghost->getLastCRCSave();
			auto restore = [&](ObjectOutputStream& state, bool updated, uint32 crc) {
				ObjectInputStream input(state.getBuffer(), state.size());
				ghost->readObject(&input);
				ghost->setLastCRCSave(crc);
				ghost->_setUpdated(updated);
			};
			ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), receiptKey, prepared);
			if (!objectManager->commitEarnedFrsGcwJournal(before, before, ghost)) {
				restore(beforePrepared, beforePreparedUpdated, beforePreparedCrc);
				return false;
			}
			ObjectOutputStream rollback(4096, 4096); ghost->writeObject(&rollback);
			const bool rollbackUpdated = ghost->_isUpdated();
			const uint32 rollbackCrc = ghost->getLastCRCSave();
			const EarnedFrsState::NpcDeathRewardSource source = {
					pendingEvent->eventID, player->getObjectID(), 0x474357ULL};
			const auto award = EarnedFrsState::awardNpcDeathReward(player, source,
					static_cast<int>(pending->xp), false, true);
			if (award.code != EarnedFrsState::RewardDeliveryCode::AWARDED &&
					award.code != EarnedFrsState::RewardDeliveryCode::DUPLICATE) {
				restore(rollback, rollbackUpdated, rollbackCrc);
				return false;
			}
			ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), receiptKey, paid);
			const std::string after = encodeGcwJournal([&]() {
				GcwJournal copy = journal; markGcwObligationPaid(copy, pendingEvent->site,
						pendingEvent->eventID, player->getObjectID()); return copy; }());
			if (!objectManager->commitEarnedFrsGcwJournal(before, after.c_str(), ghost)) {
				restore(rollback, rollbackUpdated, rollbackCrc);
				return false;
			}
			ghost->notifyExperience("force_rank_xp");
			if (award.awarded > 0) {
				StringIdChatParameter message("@force_rank:experience_granted");
				message.setDI(award.awarded);
				player->sendSystemMessage(message);
			}
			delivered = true;
			continue;
		}
		GcwJournal afterJournal = journal;
		if (!markGcwObligationPaid(afterJournal, pendingEvent->site,
				pendingEvent->eventID, player->getObjectID())) return false;
		const std::string after = encodeGcwJournal(afterJournal);
		if (!objectManager->commitEarnedFrsGcwJournal(before, after.c_str(), ghost)) return false;
		delivered = true;
	}
}

bool settlePreparedEventRewards(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	if (!EarnedFrsState::hasPreparedExternalReward(player))
		return true;
	deliverPendingGcwRewards(player);
	KnightRaids::PendingRewardIntent raid;
	if (KnightRaids::Manager::instance().pendingReward(player, raid) &&
			deliverRaidReward(player, raid.stableKey, raid.generation, raid.budget))
		KnightRaids::Manager::instance().acknowledgeReward(player,
				raid.generation, raid.stableKey);
	return !EarnedFrsState::hasPreparedExternalReward(player);
}

bool hasPendingRaidReceipt(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);

	const String raw = ghost->getScreenPlayData(
			EarnedFrsState::dataNamespace(), RAID_RECEIPT_KEY);
	if (raw.isEmpty())
		return false;

	Receipt receipt;
	return !decode(raw, receipt) ||
			receipt.key.owner != player->getObjectID() || !receipt.paid;
}

bool deliverRaidReward(CreatureObject* player, const std::string& stableKey, uint64_t generation, uint32_t budget) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);

	RaidKey key;
	if (!parseKey(stableKey, generation, key) ||
			key.owner != player->getObjectID())
		return false;

	KnightRaids::PendingRewardIntent intent;
	if (!KnightRaids::Manager::instance().pendingReward(player, intent) ||
			intent.ownerID != player->getObjectID() ||
			intent.ownerID != key.owner ||
			intent.generation != key.generation ||
			static_cast<uint64_t>(intent.kind) != key.kind ||
			intent.budget != budget || intent.stableKey != stableKey)
		return false;

	if (!EarnedFrsState::ensureMigrated(player, false) ||
			EarnedFrsState::authoritativeRank(player) < 0)
		return false;

	Receipt receipt;
	const String raw = ghost->getScreenPlayData(
			EarnedFrsState::dataNamespace(), RAID_RECEIPT_KEY);
	if (!raw.isEmpty()) {
		if (!decode(raw, receipt) || receipt.key.owner != player->getObjectID())
			return false;

		if (same(receipt.key, key)) {
			if (receipt.budget != intent.budget)
				return false;
			if (receipt.paid)
				return true;
		} else if (!receipt.paid || receipt.key.generation >= key.generation) {
			return false;
		}
	}

	Receipt prepared;
	prepared.key = key;
	prepared.budget = intent.budget;
	std::string encoded = encode(prepared);
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), RAID_RECEIPT_KEY, encoded.c_str());
	if (ghost->getScreenPlayData(EarnedFrsState::dataNamespace(),
			RAID_RECEIPT_KEY) != encoded.c_str())
		return false;

	const EarnedFrsState::NpcDeathRewardSource source = {
			intent.ownerID, intent.generation, static_cast<uint64_t>(intent.kind)};
	const auto result = EarnedFrsState::awardNpcDeathReward(player, source,
			static_cast<int>(intent.budget), true, true);
	if (result.code != EarnedFrsState::RewardDeliveryCode::AWARDED &&
			result.code != EarnedFrsState::RewardDeliveryCode::DUPLICATE)
		return false;

	prepared.paid = true;
	encoded = encode(prepared);
	ghost->setScreenPlayData(EarnedFrsState::dataNamespace(), RAID_RECEIPT_KEY,
			encoded.c_str());
	return ghost->getScreenPlayData(EarnedFrsState::dataNamespace(), RAID_RECEIPT_KEY) == encoded.c_str();
}

bool releaseRaidReceipt(CreatureObject* player, const std::string& stableKey, uint64_t generation) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);

	RaidKey key;
	if (!parseKey(stableKey, generation, key) ||
			key.owner != player->getObjectID())
		return false;

	Receipt receipt;
	const String raw = ghost->getScreenPlayData(
			EarnedFrsState::dataNamespace(), RAID_RECEIPT_KEY);
	if (!decode(raw, receipt) || receipt.key.owner != player->getObjectID() ||
			!receipt.paid || !same(receipt.key, key))
		return false;

	// PAID receipts are retained as source-specific durable dedupe evidence.
	return true;
}
} // namespace EarnedFrsEvents
