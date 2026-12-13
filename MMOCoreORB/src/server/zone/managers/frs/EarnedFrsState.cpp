#include "EarnedFrsState.h"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "conf/ConfigManager.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/frs/KnightPvpPolicy.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/objects/player/sui/messagebox/SuiMessageBox.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/chat/StringIdChatParameter.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/objects/player/variables/FrsData.h"
#include "templates/params/OptionBitmask.h"
#include "templates/faction/Factions.h"

namespace EarnedFrsEvents {
bool isCanonicalPaidRaidReceipt(const std::string& raw, uint64_t ownerID);
bool isCanonicalPaidGcwReceipt(const std::string& raw);
}

namespace EarnedFrsState {
namespace {

enum class Phase { RESET_PENDING, COMMITTED };
enum class TrainingStage { QUOTED, APPLYING, PROJECTION_PENDING };

struct Snapshot {
	Phase phase;
	int archiveCouncil;
	int archiveRank;
	int archiveExperience;
	MembershipProvenance provenance;
	int currentCouncil;
	int currentRank;
	int currentExperience;
	uint64_t lastIssuedTrainingNonce;
	uint64_t lastCommittedTrainingNonce;
};

struct TrainingJournal {
	TrainingStage stage;
	uint64_t playerID;
	uint64_t trainerID;
	uint64_t nonce;
	int council;
	int currentRank;
	int nextRank;
	int cost;
	int beforeExperience;
	uint64_t issuedAt;
	uint64_t deadline;
};

struct RewardKey {
	uint64_t victimID;
	uint64_t lifeSequence;
	uint64_t deathTime;
};

struct RewardJournal {
	RewardKey key;
	int amount;
	int beforeExperience;
	int afterExperience;
};

struct CustomTransition {
	uint64_t playerID;
	uint64_t transitionNonce;
	int council;
};

constexpr size_t MAX_REWARD_HISTORY = 64;
constexpr int MAX_FRS_EXPERIENCE = 2000000000;
constexpr uint64_t LEGACY_RANK_ZERO_ROBE_NONCE_DOMAIN = 0x4c45474143593030ULL; // LEGACY00

const char* canonicalRobeTemplateInternal(int council, int rewardRank) {
	int index = -1;
	switch (rewardRank) {
	case 0: index = 0; break;
	case 1: index = 1; break;
	case 5: index = 2; break;
	case 8: index = 3; break;
	case 10: index = 4; break;
	default: return nullptr;
	}
	static const char* const light[] = {
		"object/tangible/wearables/robe/robe_jedi_light_s01.iff",
		"object/tangible/wearables/robe/robe_jedi_light_s02.iff",
		"object/tangible/wearables/robe/robe_jedi_light_s03.iff",
		"object/tangible/wearables/robe/robe_jedi_light_s04.iff",
		"object/tangible/wearables/robe/robe_jedi_light_s05.iff"
	};
	static const char* const dark[] = {
		"object/tangible/wearables/robe/robe_jedi_dark_s01.iff",
		"object/tangible/wearables/robe/robe_jedi_dark_s02.iff",
		"object/tangible/wearables/robe/robe_jedi_dark_s03.iff",
		"object/tangible/wearables/robe/robe_jedi_dark_s04.iff",
		"object/tangible/wearables/robe/robe_jedi_dark_s05.iff"
	};
	return council == 1 ? light[index] : (council == 2 ? dark[index] : nullptr);
}

bool parseStrictInt(const std::string& value, int minimum, int maximum, int& result) {
	if (value.empty())
		return false;

	errno = 0;
	char* end = nullptr;
	const long parsed = std::strtol(value.c_str(), &end, 10);
	if (errno != 0 || end == value.c_str() || *end != '\0' || parsed < minimum || parsed > maximum)
		return false;
	if (std::to_string(parsed) != value)
		return false;

	result = static_cast<int>(parsed);
	return true;
}

bool parseStrictUint64(const std::string& value, uint64_t& result) {
	if (value.empty())
		return false;

	errno = 0;
	char* end = nullptr;
	const unsigned long long parsed = std::strtoull(value.c_str(), &end, 10);
	if (errno != 0 || end == value.c_str() || *end != '\0' ||
			parsed == ULLONG_MAX || std::to_string(parsed) != value)
		return false;

	result = static_cast<uint64_t>(parsed);
	return true;
}

String encodeCustomTransition(const CustomTransition& transition) {
	StringBuffer value;
	value << "1;" << transition.playerID << ";" << transition.transitionNonce
			<< ";" << transition.council;
	return value.toString();
}

bool decodeCustomTransition(const String& encoded, CustomTransition& transition) {
	const std::string canonical(encoded.toCharArray());
	if (canonical.empty() || canonical.back() == ';')
		return false;
	std::stringstream stream(canonical);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ';'))
		fields.push_back(field);
	int council = 0;
	if (fields.size() != 4 || fields[0] != "1" ||
			!parseStrictUint64(fields[1], transition.playerID) || transition.playerID == 0 ||
			!parseStrictUint64(fields[2], transition.transitionNonce) ||
			transition.transitionNonce == 0 ||
			!parseStrictInt(fields[3], 1, 2, council))
		return false;
	transition.council = council;
	return encodeCustomTransition(transition) == encoded;
}

bool validateRobeEntitlements(const std::vector<RobeEntitlement>& entitlements) {
	if (entitlements.size() > 5)
		return false;
	int previousRank = -1;
	const uint64_t expectedPlayerID = entitlements.empty() ? 0 : entitlements[0].playerID;
	const int expectedCouncil = entitlements.empty() ? 0 : entitlements[0].council;
	for (size_t index = 0; index < entitlements.size(); ++index) {
		const RobeEntitlement& value = entitlements[index];
		const char* expected = canonicalRobeTemplateInternal(value.council, value.rewardRank);
		if (expected == nullptr || value.rewardRank <= previousRank || value.playerID == 0 ||
				value.rewardNonce == 0 || value.objectTemplate != expected ||
				value.playerID != expectedPlayerID || value.council != expectedCouncil)
			return false;
		if (value.state == RobeEntitlementState::ENTITLED) {
			if (value.itemID != 0 || value.parentID != 0)
				return false;
		} else if (value.state == RobeEntitlementState::DELIVERED) {
			if (value.itemID == 0 || value.parentID == 0)
				return false;
		} else {
			return false;
		}
		for (size_t other = 0; other < index; ++other)
			if (entitlements[other].rewardNonce == value.rewardNonce)
				return false;
		previousRank = value.rewardRank;
	}
	return true;
}

std::string encodeRobeEntitlementsInternal(
		const std::vector<RobeEntitlement>& entitlements) {
	if (!validateRobeEntitlements(entitlements))
		return std::string();
	std::ostringstream value;
	value << "1;" << entitlements.size();
	for (const RobeEntitlement& entry : entitlements) {
		value << ';' << entry.rewardRank << ','
				<< (entry.state == RobeEntitlementState::ENTITLED ? 'E' : 'D') << ','
				<< entry.playerID << ',' << entry.rewardNonce << ',' << entry.council << ','
				<< entry.objectTemplate << ',' << entry.itemID << ',' << entry.parentID;
	}
	return value.str();
}

bool decodeRobeEntitlementsInternal(const std::string& encoded,
		std::vector<RobeEntitlement>& entitlements) {
	entitlements.clear();
	if (encoded.empty() || encoded.back() == ';')
		return false;
	std::stringstream stream(encoded);
	std::vector<std::string> records;
	std::string record;
	while (std::getline(stream, record, ';'))
		records.push_back(record);
	int count = 0;
	if (records.size() < 2 || records[0] != "1" ||
			!parseStrictInt(records[1], 0, 5, count) ||
			records.size() != static_cast<size_t>(count + 2))
		return false;
	for (int index = 0; index < count; ++index) {
		std::stringstream fieldsStream(records[index + 2]);
		std::vector<std::string> fields;
		std::string field;
		while (std::getline(fieldsStream, field, ','))
			fields.push_back(field);
		RobeEntitlement value;
		if (fields.size() != 8 ||
				!parseStrictInt(fields[0], 0, 10, value.rewardRank) ||
				(fields[1] != "E" && fields[1] != "D") ||
				!parseStrictUint64(fields[2], value.playerID) || value.playerID == 0 ||
				!parseStrictUint64(fields[3], value.rewardNonce) || value.rewardNonce == 0 ||
				!parseStrictInt(fields[4], 1, 2, value.council) ||
				!parseStrictUint64(fields[6], value.itemID) ||
				!parseStrictUint64(fields[7], value.parentID))
			return false;
		value.state = fields[1] == "E" ? RobeEntitlementState::ENTITLED :
				RobeEntitlementState::DELIVERED;
		value.objectTemplate = fields[5];
		entitlements.push_back(value);
	}
	return validateRobeEntitlements(entitlements) &&
			encodeRobeEntitlementsInternal(entitlements) == encoded;
}

bool customTransitionIsDone(PlayerObject* ghost, const Snapshot& snapshot,
		uint64_t playerID) {
	if (ghost == nullptr || snapshot.provenance != MembershipProvenance::CUSTOM_TRANSITION)
		return false;
	CustomTransition begun;
	CustomTransition done;
	return decodeCustomTransition(ghost->getScreenPlayData(
				dataNamespace(), customTransitionKey()), begun) &&
			decodeCustomTransition(ghost->getScreenPlayData(
				dataNamespace(), customTransitionDoneKey()), done) &&
			begun.playerID == playerID &&
			begun.playerID == done.playerID &&
			begun.transitionNonce == done.transitionNonce &&
			begun.council == done.council &&
			done.council == snapshot.currentCouncil;
}

// The Shrine transition and CreatureObject skill list are persisted by
// different objects. A completed transition is therefore not, by itself,
// proof that the title/rank projection made it into the CreatureObject save.
// This deliberately validates the immutable Rank-0 admission identity while
// accepting the *current* earned rank and XP from the snapshot.
bool hasCompletedCustomKnightIdentity(PlayerObject* ghost, const Snapshot& snapshot,
		uint64_t playerID) {
	if (!customTransitionIsDone(ghost, snapshot, playerID) ||
			snapshot.currentRank < 0 || snapshot.currentExperience < 0)
		return false;

	CustomTransition transition;
	if (!decodeCustomTransition(ghost->getScreenPlayData(
				dataNamespace(), customTransitionKey()), transition))
		return false;

	std::vector<RobeEntitlement> entries;
	const String robes = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	if (robes.isEmpty() || !decodeRobeEntitlementsInternal(robes.toCharArray(), entries))
		return false;
	for (const RobeEntitlement& entry : entries) {
		if (entry.rewardRank == 0 && entry.playerID == playerID &&
				entry.council == snapshot.currentCouncil &&
				entry.rewardNonce != transition.transitionNonce &&
				entry.objectTemplate == canonicalRobeTemplateInternal(
						snapshot.currentCouncil, 0))
			return true;
	}
	return false;
}

bool membershipCanProgress(PlayerObject* ghost, const Snapshot& snapshot,
		uint64_t playerID) {
	return snapshot.provenance == MembershipProvenance::LEGACY_RECOGNIZED ||
			(snapshot.provenance == MembershipProvenance::CUSTOM_TRANSITION &&
			 customTransitionIsDone(ghost, snapshot, playerID));
}

bool sameRewardKey(const RewardKey& left, const RewardKey& right) {
	return left.victimID == right.victimID &&
			left.lifeSequence == right.lifeSequence &&
			left.deathTime == right.deathTime;
}

String encodeRewardKey(const RewardKey& key) {
	StringBuffer value;
	value << key.victimID << "," << key.lifeSequence << "," << key.deathTime;
	return value.toString();
}

bool decodeRewardKey(const std::string& encoded, RewardKey& key) {
	std::stringstream stream(encoded);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ','))
		fields.push_back(field);
	return fields.size() == 3 &&
			parseStrictUint64(fields[0], key.victimID) && key.victimID != 0 &&
			parseStrictUint64(fields[1], key.lifeSequence) && key.lifeSequence != 0 &&
			parseStrictUint64(fields[2], key.deathTime) && key.deathTime != 0;
}

String encodeRewardHistory(const std::vector<RewardKey>& history) {
	StringBuffer value;
	value << "1";
	for (const RewardKey& key : history)
		value << ";" << encodeRewardKey(key);
	return value.toString();
}

bool decodeRewardHistory(const String& encoded, std::vector<RewardKey>& history) {
	history.clear();
	if (encoded.isEmpty())
		return true;
	const std::string canonical(encoded.toCharArray());
	if (canonical.empty() || canonical.back() == ';')
		return false;
	std::stringstream stream(canonical);
	std::string field;
	if (!std::getline(stream, field, ';') || field != "1")
		return false;
	while (std::getline(stream, field, ';')) {
		RewardKey key;
		if (!decodeRewardKey(field, key) || history.size() >= MAX_REWARD_HISTORY)
			return false;
		history.push_back(key);
	}
	return true;
}

bool rewardHistoryContains(const std::vector<RewardKey>& history, const RewardKey& key) {
	for (const RewardKey& committed : history) {
		if (sameRewardKey(committed, key))
			return true;
	}
	return false;
}

void appendRewardHistory(std::vector<RewardKey>& history, const RewardKey& key) {
	if (history.size() == MAX_REWARD_HISTORY)
		history.erase(history.begin());
	history.push_back(key);
}

String encodeRewardJournal(const RewardJournal& journal) {
	StringBuffer value;
	value << "1;" << journal.key.victimID << ";" << journal.key.lifeSequence
			<< ";" << journal.key.deathTime << ";" << journal.amount << ";"
			<< journal.beforeExperience << ";" << journal.afterExperience;
	return value.toString();
}

bool decodeRewardJournal(const String& encoded, RewardJournal& journal) {
	const std::string canonical(encoded.toCharArray());
	if (canonical.empty() || canonical.back() == ';')
		return false;
	std::stringstream stream(canonical);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ';'))
		fields.push_back(field);
	return fields.size() == 7 && fields[0] == "1" &&
			parseStrictUint64(fields[1], journal.key.victimID) && journal.key.victimID != 0 &&
			parseStrictUint64(fields[2], journal.key.lifeSequence) && journal.key.lifeSequence != 0 &&
			parseStrictUint64(fields[3], journal.key.deathTime) && journal.key.deathTime != 0 &&
			parseStrictInt(fields[4], 1, INT_MAX, journal.amount) &&
			parseStrictInt(fields[5], 0, INT_MAX, journal.beforeExperience) &&
			parseStrictInt(fields[6], 1, INT_MAX, journal.afterExperience) &&
			journal.beforeExperience <= MAX_FRS_EXPERIENCE &&
			journal.afterExperience <= MAX_FRS_EXPERIENCE &&
			journal.beforeExperience <= INT_MAX - journal.amount &&
			journal.afterExperience == journal.beforeExperience + journal.amount;
}

String encode(const Snapshot& snapshot) {
	const char* provenance = snapshot.provenance == MembershipProvenance::LEGACY_RECOGNIZED ? "L" :
			(snapshot.provenance == MembershipProvenance::CUSTOM_TRANSITION ? "T" : "N");
	StringBuffer value;
	value << "2;" << (snapshot.phase == Phase::RESET_PENDING ? "P" : "C") << ";"
			<< snapshot.archiveCouncil << ";" << snapshot.archiveRank << ";"
			<< snapshot.archiveExperience << ";" << provenance << ";"
			<< snapshot.currentCouncil << ";" << snapshot.currentRank << ";"
			<< snapshot.currentExperience << ";E;" << snapshot.lastIssuedTrainingNonce
			<< ";" << snapshot.lastCommittedTrainingNonce;
	return value.toString();
}

bool decode(const String& encoded, Snapshot& snapshot) {
	const std::string canonical(encoded.toCharArray());
	if (canonical.empty() || canonical.back() == ';')
		return false;
	std::stringstream stream(canonical);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ';'))
		fields.push_back(field);

	if (fields.size() != 12 || fields[0] != "2" ||
			(fields[1] != "P" && fields[1] != "C") || fields[9] != "E")
		return false;

	if (!parseStrictInt(fields[2], 0, 2, snapshot.archiveCouncil) ||
			!parseStrictInt(fields[3], -1, 11, snapshot.archiveRank) ||
			!parseStrictInt(fields[4], 0, INT_MAX, snapshot.archiveExperience) ||
			!parseStrictInt(fields[6], 0, 2, snapshot.currentCouncil) ||
			!parseStrictInt(fields[7], -1, 11, snapshot.currentRank) ||
			!parseStrictInt(fields[8], 0, INT_MAX, snapshot.currentExperience) ||
			!parseStrictUint64(fields[10], snapshot.lastIssuedTrainingNonce) ||
			!parseStrictUint64(fields[11], snapshot.lastCommittedTrainingNonce) ||
			snapshot.lastCommittedTrainingNonce > snapshot.lastIssuedTrainingNonce)
		return false;

	if (fields[5] == "N")
		snapshot.provenance = MembershipProvenance::NONE;
	else if (fields[5] == "L")
		snapshot.provenance = MembershipProvenance::LEGACY_RECOGNIZED;
	else if (fields[5] == "T")
		snapshot.provenance = MembershipProvenance::CUSTOM_TRANSITION;
	else
		return false;

	const bool isMember = snapshot.provenance != MembershipProvenance::NONE;
	if (!isMember && (snapshot.currentCouncil != 0 || snapshot.currentRank != -1 ||
			snapshot.currentExperience != 0))
		return false;
	if (isMember && ((snapshot.currentCouncil != 1 && snapshot.currentCouncil != 2) ||
			snapshot.currentRank < 0))
		return false;
	if (snapshot.provenance == MembershipProvenance::LEGACY_RECOGNIZED &&
			(snapshot.archiveRank < 0 || snapshot.archiveCouncil != snapshot.currentCouncil))
		return false;

	if (fields[1] == "P") {
		const bool validLegacyMember = snapshot.provenance == MembershipProvenance::LEGACY_RECOGNIZED;
		if (snapshot.provenance == MembershipProvenance::CUSTOM_TRANSITION ||
				snapshot.currentRank != (validLegacyMember ? 0 : -1) ||
				snapshot.currentExperience != 0 || snapshot.lastIssuedTrainingNonce != 0 ||
				snapshot.lastCommittedTrainingNonce != 0)
			return false;
	}

	snapshot.phase = fields[1] == "P" ? Phase::RESET_PENDING : Phase::COMMITTED;
	return true;
}

String getSnapshot(PlayerObject* ghost) {
	return ghost->getScreenPlayData(dataNamespace(), "snapshot");
}

void setSnapshot(PlayerObject* ghost, const Snapshot& snapshot) {
	ghost->setScreenPlayData(dataNamespace(), "snapshot", encode(snapshot));
}

String encodeTraining(const TrainingJournal& journal) {
	const char* stage = journal.stage == TrainingStage::QUOTED ? "Q" :
			(journal.stage == TrainingStage::APPLYING ? "A" : "P");
	StringBuffer value;
	value << "1;" << stage << ";" << journal.playerID << ";" << journal.trainerID
			<< ";" << journal.nonce << ";" << journal.council << ";"
			<< journal.currentRank << ";" << journal.nextRank << ";" << journal.cost
			<< ";" << journal.beforeExperience << ";" << journal.issuedAt << ";"
			<< journal.deadline;
	return value.toString();
}

bool decodeTraining(const String& encoded, TrainingJournal& journal) {
	const std::string canonical(encoded.toCharArray());
	if (canonical.empty() || canonical.back() == ';')
		return false;
	std::stringstream stream(canonical);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ';'))
		fields.push_back(field);

	if (fields.size() != 12 || fields[0] != "1" ||
			(fields[1] != "Q" && fields[1] != "A" && fields[1] != "P") ||
			!parseStrictUint64(fields[2], journal.playerID) ||
			!parseStrictUint64(fields[3], journal.trainerID) ||
			!parseStrictUint64(fields[4], journal.nonce) || journal.nonce == 0 ||
			!parseStrictInt(fields[5], 1, 2, journal.council) ||
			!parseStrictInt(fields[6], 0, 10, journal.currentRank) ||
			!parseStrictInt(fields[7], 1, 11, journal.nextRank) ||
			journal.nextRank != journal.currentRank + 1 ||
			!parseStrictInt(fields[8], 1, INT_MAX, journal.cost) ||
			!parseStrictInt(fields[9], 0, INT_MAX, journal.beforeExperience) ||
			!parseStrictUint64(fields[10], journal.issuedAt) ||
			!parseStrictUint64(fields[11], journal.deadline) ||
			journal.issuedAt == 0 || journal.deadline <= journal.issuedAt)
		return false;

	journal.stage = fields[1] == "Q" ? TrainingStage::QUOTED :
			(fields[1] == "A" ? TrainingStage::APPLYING : TrainingStage::PROJECTION_PENDING);
	return true;
}

String getTraining(PlayerObject* ghost) {
	return ghost->getScreenPlayData(dataNamespace(), "training");
}

bool hasPreparedExternalRewardLocked(PlayerObject* ghost, uint64_t ownerID) {
	if (ghost == nullptr)
		return true;
	const String gcw = ghost->getScreenPlayData(dataNamespace(), "gcwReceipt");
	const String raid = ghost->getScreenPlayData(dataNamespace(), "raidReceipt");
	return (!gcw.isEmpty() && !EarnedFrsEvents::isCanonicalPaidGcwReceipt(
			gcw.toCharArray())) ||
			(!raid.isEmpty() && !EarnedFrsEvents::isCanonicalPaidRaidReceipt(
			raid.toCharArray(), ownerID));
}

void setTraining(PlayerObject* ghost, const TrainingJournal& journal) {
	ghost->setScreenPlayData(dataNamespace(), "training", encodeTraining(journal));
}

void clearTraining(PlayerObject* ghost) {
	ghost->deleteScreenPlayData(dataNamespace(), "training");
}

bool setExactExperience(PlayerObject* ghost, int experience, bool notifyClient) {
	if (ghost->getExperience("force_rank_xp") == experience)
		return true;

	ghost->removeExperience("force_rank_xp", notifyClient);
	if (experience > 0)
		ghost->addExperience("force_rank_xp", experience, notifyClient);
	return ghost->getExperience("force_rank_xp") == experience;
}

bool hasExactSkill(CreatureObject* player, const String& skillName) {
	const SkillList* skills = player->getSkillList();
	if (skills == nullptr)
		return false;

	ReadLocker readLocker(skills->getLock());
	for (int i = 0; i < skills->size(); ++i) {
		Skill* skill = skills->get(i);
		if (skill != nullptr && skill->getSkillName() == skillName)
			return true;
	}
	return false;
}

int councilJediState(const Snapshot& snapshot) {
	if (snapshot.provenance == MembershipProvenance::NONE || snapshot.currentRank < 0)
		return 0;
	return snapshot.currentCouncil == 1 ? 4 :
			(snapshot.currentCouncil == 2 ? 8 : 0);
}

bool reconcileJediStateProjection(PlayerObject* ghost, const Snapshot& snapshot,
		bool notifyClient) {
	const int expected = councilJediState(snapshot);
	if (expected == 0)
		return snapshot.provenance == MembershipProvenance::NONE &&
				snapshot.currentCouncil == 0 && snapshot.currentRank < 0;

	if (ghost->getJediState() != expected)
		ghost->setJediState(expected, notifyClient);
	return ghost->getJediState() == expected;
}

void removeExactSkill(CreatureObject* player, const String& skillName, bool notifyClient) {
	Reference<Skill*> found = nullptr;
	const SkillList* skills = player->getSkillList();
	{
		ReadLocker readLocker(skills->getLock());
		for (int i = 0; i < skills->size(); ++i) {
			Skill* skill = skills->get(i);
			if (skill != nullptr && skill->getSkillName() == skillName) {
				found = skill;
				break;
			}
		}
	}
	if (found != nullptr)
		player->removeSkill(found, notifyClient);
}

void reconcileAccessProjection(CreatureObject* player, PlayerObject* ghost,
		const Snapshot& snapshot, bool notifyClient) {
	for (int rank = 0; rank <= 11; ++rank) {
		ghost->removePermissionGroup("LightEnclaveRank" + String::valueOf(rank), notifyClient);
		ghost->removePermissionGroup("DarkEnclaveRank" + String::valueOf(rank), notifyClient);
	}

	if (snapshot.currentRank >= 0) {
		const String prefix = snapshot.currentCouncil == 1 ? "LightEnclaveRank" : "DarkEnclaveRank";
		ghost->addPermissionGroup(prefix + String::valueOf(snapshot.currentRank), notifyClient);
	}

	if (snapshot.currentRank < 4)
		removeExactSkill(player, "force_title_jedi_rank_04", notifyClient);
	if (snapshot.currentRank < 8)
		removeExactSkill(player, "force_title_jedi_master", notifyClient);

	// A selected retired FRS rank title is stored independently from the skill
	// list. Resetting a Knight to rank zero must not leave a removed high-rank
	// title displayed. Unrelated Jedi/Master-tree titles are intentionally left
	// alone.
	const String selectedTitle = ghost->getTitle();
	const bool selectedFrsRank = selectedTitle.beginsWith("force_rank_light_") ||
			selectedTitle.beginsWith("force_rank_dark_");
	const bool selectedWrongCouncil = snapshot.currentRank >= 0 &&
			((snapshot.currentCouncil == 1 && selectedTitle.beginsWith("force_rank_dark_")) ||
			 (snapshot.currentCouncil == 2 && selectedTitle.beginsWith("force_rank_light_")));
	const bool selectedRemovedMilestone =
			(selectedTitle == "force_title_jedi_rank_04" && snapshot.currentRank < 4) ||
			(selectedTitle == "force_title_jedi_master" && snapshot.currentRank < 8);
	if ((selectedFrsRank && (snapshot.currentRank <= 0 || selectedWrongCouncil ||
			!hasExactSkill(player, selectedTitle))) || selectedRemovedMilestone)
		ghost->setTitle("", notifyClient);
}

bool hasMigrationKnightState(CreatureObject* player, int councilType, int rank) {
	if (hasExactSkill(player, "force_title_jedi_rank_03"))
		return true;
	if (rank >= 4 && hasExactSkill(player, "force_title_jedi_rank_04"))
		return true;
	if (rank >= 8 && hasExactSkill(player, "force_title_jedi_master"))
		return true;

	return (councilType == 1 && hasExactSkill(player, "force_rank_light_novice")) ||
			(councilType == 2 && hasExactSkill(player, "force_rank_dark_novice"));
}

// Reconcile only obsolete Knight/FRS entitlements. Never surrender the Vlu
// Padawan/Journeyman/Master professions or touch inventory/rewarded drafts.
bool clearVluLegacyKnightProjection(CreatureObject* player, PlayerObject* ghost,
		bool notifyClient) {
	SkillManager* skills = SkillManager::instance();
	if (skills == nullptr)
		return false;
	// Dependency order differs between historical skill tables. Make bounded
	// passes over the explicit FRS allowlist; surrender only removable leaves.
	for (int pass = 0; pass < 64; ++pass) {
		Vector<String> remaining;
		const SkillList* learned = player->getSkillList();
		for (int i = 0; i < learned->size(); ++i) {
			const String name = learned->get(i)->getSkillName();
			if (name == "force_rank_light" || name == "force_rank_dark" ||
					name.beginsWith("force_rank_light_") || name.beginsWith("force_rank_dark_") ||
					name == "frs_post9_light" || name.beginsWith("frs_post9_light_") ||
					name == "frs_post9_dark" || name.beginsWith("frs_post9_dark_"))
				remaining.add(name);
		}
		if (remaining.isEmpty())
			break;
		bool changed = false;
		for (int i = remaining.size() - 1; i >= 0; --i)
			changed = skills->surrenderSkill(remaining.get(i), player, notifyClient, false) || changed;
		if (!changed || pass == 63)
			return false;
	}
	removeExactSkill(player, "force_title_jedi_master", notifyClient);
	removeExactSkill(player, "force_title_jedi_rank_04", notifyClient);
	removeExactSkill(player, "force_title_jedi_rank_03", notifyClient);
	const String title = ghost->getTitle();
	if (title == "force_title_jedi_rank_03" || title == "force_title_jedi_rank_04" ||
			title == "force_title_jedi_master" || title.beginsWith("force_rank_light_") ||
			title.beginsWith("force_rank_dark_") || title.beginsWith("frs_post9_"))
		ghost->setTitle("", notifyClient);
	// Keep Force-sensitive/Padawan state. Only old council states are retired.
	if (ghost->getJediState() == 4 || ghost->getJediState() == 8)
		ghost->setJediState(hasExactSkill(player, "force_title_jedi_rank_02") ? 2 : 1, notifyClient);
	ghost->setScreenPlayData(dataNamespace(), "legacyGen5Entitlement", "0");
	SkillModManager::instance()->verifySkillBoxSkillMods(player);
	ghost->recalculateForcePower();
	return true;
}

bool getLegacyGen5CaptureCouncil(CreatureObject* player, PlayerObject* ghost,
		int& council) {
	const String encoded = getSnapshot(ghost);
	if (encoded.isEmpty()) {
		FrsData* data = ghost->getFrsData();
		if (data == nullptr)
			return false;
		const int rank = data->getRank();
		council = data->getCouncilType();
		return rank >= 0 && rank <= 11 && (council == 1 || council == 2) &&
				hasMigrationKnightState(player, council, rank);
	}

	Snapshot snapshot;
	if (!decode(encoded, snapshot) ||
			(snapshot.phase != Phase::RESET_PENDING && snapshot.phase != Phase::COMMITTED) ||
			snapshot.provenance != MembershipProvenance::LEGACY_RECOGNIZED ||
			snapshot.archiveRank < 0 || snapshot.archiveRank > 11 ||
			(snapshot.archiveCouncil != 1 && snapshot.archiveCouncil != 2))
		return false;

	council = snapshot.archiveCouncil;
	return true;
}

bool hasMatchingLegacyGen5Skill(CreatureObject* player, int council) {
	return council == 1 ? hasExactSkill(player, "frs_post9_light_lightsaber_04") :
			hasExactSkill(player, "frs_post9_dark_lightsaber_04");
}

int trainingCost(FrsManager* manager, int nextRank) {
	if (manager == nullptr || nextRank < 1 || nextRank > 11)
		return 0;
	return manager->getEarnedTrainingCost(nextRank);
}

String rankSkillName(int council, int rank) {
	const String prefix = council == 1 ? "force_rank_light_" : "force_rank_dark_";
	if (rank == 0)
		return prefix + "novice";
	if (rank == 11)
		return prefix + "master";
	return prefix + (rank < 10 ? "rank_0" : "rank_") + String::valueOf(rank);
}

bool isAssignedTrainer(FrsManager* manager, CreatureObject* player,
		CreatureObject* trainer, int council) {
	return manager != nullptr && manager->isEarnedTrainer(player, trainer, council);
}

bool awardRequiredProjection(CreatureObject* player, int council, int rank) {
	SkillManager* skillManager = nullptr;

	const String rankSkill = rankSkillName(council, rank);
	if (!hasExactSkill(player, rankSkill)) {
		skillManager = SkillManager::instance();
		if (skillManager == nullptr ||
				!skillManager->awardSkill(rankSkill, player, true, true, true))
			return false;
	}
	if (!hasExactSkill(player, rankSkill))
		return false;

	if (rank >= 4 && !hasExactSkill(player, "force_title_jedi_rank_04")) {
		if (skillManager == nullptr)
			skillManager = SkillManager::instance();
		if (skillManager == nullptr || !skillManager->awardSkill(
			"force_title_jedi_rank_04", player, true, true, true))
			return false;
	}
	if (rank >= 8 && !hasExactSkill(player, "force_title_jedi_master")) {
		if (skillManager == nullptr)
			skillManager = SkillManager::instance();
		if (skillManager == nullptr || !skillManager->awardSkill(
				"force_title_jedi_master", player, true, true, true))
			return false;
	}

	return (rank < 4 || hasExactSkill(player, "force_title_jedi_rank_04")) &&
			(rank < 8 || hasExactSkill(player, "force_title_jedi_master"));
}

bool grantKnightTitleProjection(CreatureObject* player, bool notifyClient) {
	if (hasExactSkill(player, "force_title_jedi_rank_03"))
		return true;
	try {
		SkillManager* skillManager = SkillManager::instance();
		Skill* title = skillManager == nullptr ? nullptr :
				skillManager->getSkill("force_title_jedi_rank_03");
		if (title == nullptr)
			return false;
		player->addSkill(title, notifyClient);
	} catch (...) {
		return false;
	}
	return hasExactSkill(player, "force_title_jedi_rank_03");
}

bool verifyProjection(CreatureObject* player, PlayerObject* ghost, const Snapshot& snapshot) {
	if (ghost->getFrsData()->getCouncilType() != snapshot.currentCouncil ||
			ghost->getFrsData()->getRank() != snapshot.currentRank ||
			ghost->getExperience("force_rank_xp") != snapshot.currentExperience)
		return false;
	if (snapshot.currentRank < 0)
		return snapshot.currentCouncil == 0;
	const String prefix = snapshot.currentCouncil == 1 ? "LightEnclaveRank" : "DarkEnclaveRank";
	return ghost->getJediState() == councilJediState(snapshot) &&
			ghost->hasPermissionGroup(prefix + String::valueOf(snapshot.currentRank)) &&
			hasExactSkill(player, rankSkillName(snapshot.currentCouncil, snapshot.currentRank)) &&
			(snapshot.currentRank < 4 || hasExactSkill(player, "force_title_jedi_rank_04")) &&
			(snapshot.currentRank < 8 || hasExactSkill(player, "force_title_jedi_master"));
}

bool reconcileCompletedCustomKnightProjection(CreatureObject* player,
		PlayerObject* ghost, const Snapshot& snapshot, bool notifyClient) {
	if (!hasCompletedCustomKnightIdentity(ghost, snapshot, player->getObjectID()))
		return false;

	FrsData* frsData = ghost->getFrsData();
	if (frsData == nullptr)
		return false;
	if (frsData->getCouncilType() != snapshot.currentCouncil)
		frsData->setCouncilType(snapshot.currentCouncil);
	if (frsData->getRank() != snapshot.currentRank)
		frsData->setRank(snapshot.currentRank);
	if (!reconcileJediStateProjection(ghost, snapshot, notifyClient) ||
			!setExactExperience(ghost, snapshot.currentExperience, notifyClient) ||
			!awardRequiredProjection(player, snapshot.currentCouncil, snapshot.currentRank))
		return false;
	if (!grantKnightTitleProjection(player, notifyClient))
			return false;
	reconcileAccessProjection(player, ghost, snapshot, notifyClient);
	return verifyProjection(player, ghost, snapshot) &&
			hasExactSkill(player, "force_title_jedi_rank_03");
}

bool verifyCustomKnightAdmissionLocked(CreatureObject* player, PlayerObject* ghost,
		uint64_t transitionNonce, int council) {
	if (player == nullptr || ghost == nullptr || ghost->getFrsData() == nullptr)
		return false;
	Snapshot snapshot;
	CustomTransition transition;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED ||
			snapshot.provenance != MembershipProvenance::CUSTOM_TRANSITION ||
			snapshot.currentCouncil != council || snapshot.currentRank != 0 ||
			snapshot.currentExperience != 0 ||
			!decodeCustomTransition(ghost->getScreenPlayData(
					dataNamespace(), customTransitionKey()), transition) ||
			transition.playerID != player->getObjectID() ||
			transition.transitionNonce != transitionNonce || transition.council != council)
		return false;
	std::vector<RobeEntitlement> entries;
	const String robes = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	if (robes.isEmpty() || !decodeRobeEntitlementsInternal(robes.toCharArray(), entries) ||
			entries.empty() || entries[0].playerID != player->getObjectID() ||
			entries[0].council != council)
		return false;
	bool rankZeroFound = false;
	for (const RobeEntitlement& entry : entries)
		if (entry.rewardRank == 0 && entry.rewardNonce != transitionNonce &&
				entry.objectTemplate == canonicalRobeTemplateInternal(council, 0))
			rankZeroFound = true;
	const unsigned int faction = council == 1 ?
			Factions::FACTIONREBEL : Factions::FACTIONIMPERIAL;
	const KnightPvpPolicy::Mode mode = KnightPvpPolicy::configuredMode();
	const String marker = ghost->getScreenPlayData(
			"KnightPvpPolicy", "factionOvertVersion");
	return rankZeroFound && verifyProjection(player, ghost, snapshot) &&
			hasExactSkill(player, "force_title_jedi_rank_03") &&
			player->getFaction() == faction &&
			marker == (mode == KnightPvpPolicy::Mode::FORCED_OVERT_PVP ?
					KnightPvpPolicy::forcedMigrationMarker() :
					KnightPvpPolicy::voluntaryMigrationMarker()) &&
			(mode != KnightPvpPolicy::Mode::FORCED_OVERT_PVP ||
			 player->getFactionStatus() == FactionStatus::OVERT);
}

uint64_t nextNonce(const Snapshot& snapshot, const String& existingTraining) {
	uint64_t floor = snapshot.lastIssuedTrainingNonce;
	if (snapshot.lastCommittedTrainingNonce > floor)
		floor = snapshot.lastCommittedTrainingNonce;
	TrainingJournal existing;
	if (!existingTraining.isEmpty() && decodeTraining(existingTraining, existing) && existing.nonce > floor)
		floor = existing.nonce;
	const uint64_t now = static_cast<uint64_t>(System::getMiliTime());
	return now > floor ? now : floor + 1;
}

TrainingCode finishTraining(FrsManager* manager, CreatureObject* player, PlayerObject* ghost,
		Snapshot& snapshot, TrainingJournal& journal, bool notifyClient) {
	if (journal.playerID != player->getObjectID() ||
			journal.council != snapshot.currentCouncil ||
			journal.beforeExperience < journal.cost)
		return TrainingCode::CORRUPT_STATE;

	if (journal.stage == TrainingStage::APPLYING) {
		if (snapshot.lastCommittedTrainingNonce == journal.nonce) {
			if (snapshot.currentRank != journal.nextRank)
				return TrainingCode::CORRUPT_STATE;
		} else {
			if (snapshot.currentRank != journal.currentRank ||
					snapshot.currentExperience != journal.beforeExperience)
				return TrainingCode::STALE_QUOTE;
			if (!reconcileJediStateProjection(ghost, snapshot, notifyClient))
				return TrainingCode::PROJECTION_PENDING;
			if (!awardRequiredProjection(player, journal.council, journal.nextRank))
				return TrainingCode::PROJECTION_PENDING;

			snapshot.currentRank = journal.nextRank;
			snapshot.currentExperience = journal.beforeExperience - journal.cost;
			snapshot.lastCommittedTrainingNonce = journal.nonce;
			setSnapshot(ghost, snapshot); // authoritative paid-rank commit
		}
		if (canonicalRobeTemplateInternal(journal.council, journal.nextRank) != nullptr) {
			RobeEntitlement entitlement;
			if (!ensureRobeEntitlementLocked(ghost, player->getObjectID(),
					journal.council, journal.nextRank, 0, entitlement))
				return TrainingCode::PROJECTION_PENDING;
		}

		journal.stage = TrainingStage::PROJECTION_PENDING;
		ghost->setScreenPlayData(dataNamespace(), "training", encodeTraining(journal));
	}

	if (journal.stage != TrainingStage::PROJECTION_PENDING ||
			snapshot.lastCommittedTrainingNonce != journal.nonce ||
			snapshot.currentRank != journal.nextRank)
		return TrainingCode::CORRUPT_STATE;
	if (canonicalRobeTemplateInternal(journal.council, journal.nextRank) != nullptr) {
		RobeEntitlement entitlement;
		if (!ensureRobeEntitlementLocked(ghost, player->getObjectID(),
				journal.council, journal.nextRank, 0, entitlement))
			return TrainingCode::PROJECTION_PENDING;
	}

	FrsData* frsData = ghost->getFrsData();
	frsData->setCouncilType(snapshot.currentCouncil);
	frsData->setRank(snapshot.currentRank);
	if (!reconcileJediStateProjection(ghost, snapshot, notifyClient))
		return TrainingCode::PROJECTION_PENDING;
	if (!setExactExperience(ghost, snapshot.currentExperience, notifyClient))
		return TrainingCode::PROJECTION_PENDING;
	if (!awardRequiredProjection(player, snapshot.currentCouncil, snapshot.currentRank))
		return TrainingCode::PROJECTION_PENDING;
	reconcileAccessProjection(player, ghost, snapshot, notifyClient);
	if (!verifyProjection(player, ghost, snapshot))
		return TrainingCode::PROJECTION_PENDING;

	ghost->deleteScreenPlayData(dataNamespace(), "training");
	return TrainingCode::COMPLETE;
}

TrainingCode recoverTrainingLocked(FrsManager* manager, CreatureObject* player, PlayerObject* ghost,
		Snapshot& snapshot, bool notifyClient) {
	const String encoded = getTraining(ghost);
	if (encoded.isEmpty())
		return TrainingCode::COMPLETE;

	TrainingJournal journal;
	if (!decodeTraining(encoded, journal) || journal.playerID != player->getObjectID())
		return TrainingCode::CORRUPT_STATE;
	if (journal.stage == TrainingStage::QUOTED)
		return TrainingCode::COMPLETE;

	return finishTraining(manager, player, ghost, snapshot, journal, notifyClient);
}

bool recoverRewardLocked(PlayerObject* ghost, Snapshot& snapshot, bool notifyClient) {
	const String pendingEncoded = ghost->getScreenPlayData(dataNamespace(), "rewardPending");
	if (pendingEncoded.isEmpty())
		return true;
	if (snapshot.phase != Phase::COMMITTED ||
			snapshot.provenance == MembershipProvenance::NONE || snapshot.currentRank < 0)
		return false;

	RewardJournal pending;
	std::vector<RewardKey> history;
	if (!decodeRewardJournal(pendingEncoded, pending) ||
			!decodeRewardHistory(ghost->getScreenPlayData(
					dataNamespace(), "rewardHistory"), history))
		return false;

	const int liveExperience = ghost->getExperience("force_rank_xp");
	if (rewardHistoryContains(history, pending.key)) {
		if (liveExperience != pending.afterExperience ||
				snapshot.currentExperience != pending.afterExperience)
			return false;
	} else {
		if (liveExperience == pending.beforeExperience)
			ghost->addExperience("force_rank_xp", pending.amount, notifyClient);
		else if (liveExperience != pending.afterExperience)
			return false;
		if (ghost->getExperience("force_rank_xp") != pending.afterExperience ||
				(snapshot.currentExperience != pending.beforeExperience &&
				 snapshot.currentExperience != pending.afterExperience))
			return false;
		snapshot.currentExperience = pending.afterExperience;
		setSnapshot(ghost, snapshot);
		appendRewardHistory(history, pending.key);
		const String encodedHistory = encodeRewardHistory(history);
		ghost->setScreenPlayData(dataNamespace(), "rewardHistory", encodedHistory);
		if (ghost->getScreenPlayData(dataNamespace(), "rewardHistory") != encodedHistory)
			return false;
	}
	ghost->deleteScreenPlayData(dataNamespace(), "rewardPending");
	return true;
}

} // namespace

bool hasPreparedExternalRewardUnderLocks(CreatureObject* player, PlayerObject* ghost) {
	if (player == nullptr || ghost == nullptr || player->getPlayerObject() != ghost)
		return true;
	return hasPreparedExternalRewardLocked(ghost, player->getObjectID());
}

bool hasPreparedExternalReward(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return true;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return true;
	Locker ghostLocker(ghost, player);
	return hasPreparedExternalRewardUnderLocks(player, ghost);
}

const char* canonicalRobeTemplate(int council, int rewardRank) {
	return canonicalRobeTemplateInternal(council, rewardRank);
}

bool encodeRobeEntitlements(const std::vector<RobeEntitlement>& entitlements,
		std::string& encoded) {
	encoded = encodeRobeEntitlementsInternal(entitlements);
	return !encoded.empty();
}

bool decodeRobeEntitlements(const std::string& encoded,
		std::vector<RobeEntitlement>& entitlements) {
	return decodeRobeEntitlementsInternal(encoded, entitlements);
}

bool ensureRobeEntitlementLocked(PlayerObject* ghost, uint64_t playerID,
		int council, int rewardRank, uint64_t excludedNonce,
		RobeEntitlement& entitlement) {
	if (ghost == nullptr || playerID == 0 || excludedNonce == ULLONG_MAX ||
			canonicalRobeTemplateInternal(council, rewardRank) == nullptr)
		return false;
	std::vector<RobeEntitlement> entries;
	const String stored = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	if (!stored.isEmpty() && !decodeRobeEntitlementsInternal(stored.toCharArray(), entries))
		return false;
	if (!entries.empty() && (entries[0].playerID != playerID ||
			entries[0].council != council))
		return false;
	for (const RobeEntitlement& existing : entries) {
		if (existing.rewardRank == rewardRank) {
			entitlement = existing;
			return existing.rewardNonce != excludedNonce;
		}
	}
	uint64_t floor = excludedNonce;
	const int64_t now = System::getMiliTime();
	if (now > 0 && static_cast<uint64_t>(now) > floor)
		floor = static_cast<uint64_t>(now);
	for (const RobeEntitlement& existing : entries)
		if (existing.rewardNonce > floor)
			floor = existing.rewardNonce;
	if (floor == ULLONG_MAX)
		return false;
	RobeEntitlement created;
	created.rewardRank = rewardRank;
	created.playerID = playerID;
	created.rewardNonce = floor + 1;
	created.council = council;
	created.objectTemplate = canonicalRobeTemplateInternal(council, rewardRank);
	entries.push_back(created);
	std::sort(entries.begin(), entries.end(),
			[](const RobeEntitlement& left, const RobeEntitlement& right) {
				return left.rewardRank < right.rewardRank;
			});
	const std::string encoded = encodeRobeEntitlementsInternal(entries);
	if (encoded.empty())
		return false;
	ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(), encoded.c_str());
	if (ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()) != encoded.c_str())
		return false;
	entitlement = created;
	return true;
}

bool nextPendingRobeEntitlementLocked(PlayerObject* ghost, uint64_t playerID,
		RobeEntitlement& entitlement) {
	if (ghost == nullptr || playerID == 0)
		return false;
	std::vector<RobeEntitlement> entries;
	const String stored = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	if (stored.isEmpty() || !decodeRobeEntitlementsInternal(stored.toCharArray(), entries) ||
			entries.empty())
		return false;
	if (entries[0].playerID != playerID)
		return false;
	for (const RobeEntitlement& existing : entries) {
		if (existing.state == RobeEntitlementState::ENTITLED) {
			entitlement = existing;
			return true;
		}
	}
	return false;
}

bool markRobeEntitlementDeliveredLocked(PlayerObject* ghost,
		const RobeEntitlement& entitled, uint64_t itemID, uint64_t parentID,
		RobeEntitlement& delivered) {
	if (ghost == nullptr || entitled.state != RobeEntitlementState::ENTITLED ||
			itemID == 0 || parentID == 0)
		return false;
	std::vector<RobeEntitlement> entries;
	const String stored = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	if (stored.isEmpty() || !decodeRobeEntitlementsInternal(stored.toCharArray(), entries) ||
			entries.empty())
		return false;
	if (entries[0].playerID != entitled.playerID ||
			entries[0].council != entitled.council)
		return false;
	for (RobeEntitlement& current : entries) {
		if (current.rewardRank != entitled.rewardRank)
			continue;
		if (current.state != RobeEntitlementState::ENTITLED ||
				current.playerID != entitled.playerID ||
				current.rewardNonce != entitled.rewardNonce ||
				current.council != entitled.council ||
				current.objectTemplate != entitled.objectTemplate)
			return false;
		current.state = RobeEntitlementState::DELIVERED;
		current.itemID = itemID;
		current.parentID = parentID;
		delivered = current;
		const std::string encoded = encodeRobeEntitlementsInternal(entries);
		if (encoded.empty())
			return false;
		ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(), encoded.c_str());
		return ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()) ==
				encoded.c_str();
	}
	return false;
}

bool rollbackRobeEntitlementLocked(PlayerObject* ghost,
		const RobeEntitlement& delivered) {
	if (ghost == nullptr || delivered.state != RobeEntitlementState::DELIVERED ||
			delivered.itemID == 0 || delivered.parentID == 0)
		return false;
	std::vector<RobeEntitlement> entries;
	const String stored = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	if (stored.isEmpty() || !decodeRobeEntitlementsInternal(stored.toCharArray(), entries) ||
			entries.empty())
		return false;
	if (entries[0].playerID != delivered.playerID ||
			entries[0].council != delivered.council)
		return false;
	for (RobeEntitlement& current : entries) {
		if (current.rewardRank != delivered.rewardRank)
			continue;
		if (current.state != RobeEntitlementState::DELIVERED ||
				current.playerID != delivered.playerID ||
				current.rewardNonce != delivered.rewardNonce ||
				current.council != delivered.council ||
				current.objectTemplate != delivered.objectTemplate ||
				current.itemID != delivered.itemID || current.parentID != delivered.parentID)
			return false;
		current.state = RobeEntitlementState::ENTITLED;
		current.itemID = 0;
		current.parentID = 0;
		const std::string encoded = encodeRobeEntitlementsInternal(entries);
		if (encoded.empty())
			return false;
		ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(), encoded.c_str());
		return ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()) ==
				encoded.c_str();
	}
	return false;
}

Mode configuredMode() {
	const String value = ConfigManager::instance()->getString(configKey(), "LEGACY_COMPETITIVE");
	return parseMode(value.toCharArray());
}

bool isEnabled() {
	return configuredMode() == Mode::EARNED_RANKS;
}

bool isEnabledFor(CreatureObject* player) {
	if (isEnabled())
		return true;
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return false;
	return !player->getPlayerObject()->getScreenPlayData(dataNamespace(), "snapshot").isEmpty();
}

CustomAdmissionResult admitCustomKnight(CreatureObject* player,
		uint64_t transitionNonce, int council, bool notifyClient) {
	CustomAdmissionResult result;
	result.transitionNonce = transitionNonce;
	result.council = council;
	if (player == nullptr || !player->isPlayerCreature() || player->getObjectID() == 0) {
		result.code = CustomAdmissionCode::INVALID_PLAYER;
		return result;
	}
	if (transitionNonce == 0 || transitionNonce == ULLONG_MAX ||
			(council != 1 && council != 2)) {
		result.code = CustomAdmissionCode::INVALID_AUTHORITY;
		return result;
	}
	if (!isEnabledFor(player)) {
		result.code = CustomAdmissionCode::DISABLED;
		return result;
	}

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->getFrsData() == nullptr) {
		result.code = CustomAdmissionCode::INVALID_PLAYER;
		return result;
	}
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED) {
		result.code = CustomAdmissionCode::CORRUPT_STATE;
		return result;
	}
	if (snapshot.provenance == MembershipProvenance::LEGACY_RECOGNIZED ||
			(snapshot.provenance == MembershipProvenance::NONE &&
			 (snapshot.currentCouncil != 0 || snapshot.currentRank != -1 ||
			  snapshot.currentExperience != 0)) ||
			(snapshot.provenance == MembershipProvenance::CUSTOM_TRANSITION &&
			 (snapshot.currentCouncil != council || snapshot.currentRank != 0 ||
			  snapshot.currentExperience != 0))) {
		result.code = CustomAdmissionCode::CONFLICT;
		return result;
	}

	const String transitionEncoded = ghost->getScreenPlayData(
			dataNamespace(), customTransitionKey());
	CustomTransition transition{player->getObjectID(), transitionNonce, council};
	if (!transitionEncoded.isEmpty()) {
		CustomTransition existing;
		if (!decodeCustomTransition(transitionEncoded, existing)) {
			result.code = CustomAdmissionCode::CORRUPT_STATE;
			return result;
		}
		if (existing.playerID != transition.playerID ||
				existing.transitionNonce != transition.transitionNonce ||
				existing.council != transition.council) {
			result.code = CustomAdmissionCode::CONFLICT;
			return result;
		}
	} else {
		ghost->setScreenPlayData(dataNamespace(), customTransitionKey(),
				encodeCustomTransition(transition));
		if (ghost->getScreenPlayData(dataNamespace(), customTransitionKey()) !=
				encodeCustomTransition(transition)) {
			result.code = CustomAdmissionCode::PROJECTION_PENDING;
			return result;
		}
	}

	RobeEntitlement rankZero;
	if (!ensureRobeEntitlementLocked(ghost, player->getObjectID(), council, 0,
			transitionNonce, rankZero)) {
		result.code = CustomAdmissionCode::CORRUPT_STATE;
		return result;
	}
	result.rankZeroRewardNonce = rankZero.rewardNonce;

	if (snapshot.provenance == MembershipProvenance::NONE) {
		snapshot.provenance = MembershipProvenance::CUSTOM_TRANSITION;
		snapshot.currentCouncil = council;
		snapshot.currentRank = 0;
		snapshot.currentExperience = 0;
		setSnapshot(ghost, snapshot);
		Snapshot persisted;
		if (!decode(getSnapshot(ghost), persisted) ||
				persisted.provenance != MembershipProvenance::CUSTOM_TRANSITION ||
				persisted.currentCouncil != council || persisted.currentRank != 0) {
			result.code = CustomAdmissionCode::PROJECTION_PENDING;
			return result;
		}
	}

	FrsData* frsData = ghost->getFrsData();
	frsData->setCouncilType(council);
	frsData->setRank(0);
	if (!reconcileJediStateProjection(ghost, snapshot, notifyClient) ||
			!setExactExperience(ghost, 0, notifyClient) ||
			!awardRequiredProjection(player, council, 0)) {
		result.code = CustomAdmissionCode::PROJECTION_PENDING;
		return result;
	}
	if (!grantKnightTitleProjection(player, notifyClient)) {
		result.code = CustomAdmissionCode::PROJECTION_PENDING;
		return result;
	}
	reconcileAccessProjection(player, ghost, snapshot, notifyClient);
	const unsigned int faction = council == 1 ?
			Factions::FACTIONREBEL : Factions::FACTIONIMPERIAL;
	KnightPvpPolicy::reconcileFactionAndOvert(player, faction);

	if (!verifyProjection(player, ghost, snapshot) ||
			!hasExactSkill(player, "force_title_jedi_rank_03") ||
			player->getFaction() != faction) {
		result.code = CustomAdmissionCode::PROJECTION_PENDING;
		return result;
	}
	const KnightPvpPolicy::Mode policyMode = KnightPvpPolicy::configuredMode();
	const String expectedMarker = policyMode == KnightPvpPolicy::Mode::FORCED_OVERT_PVP ?
			KnightPvpPolicy::forcedMigrationMarker() :
			KnightPvpPolicy::voluntaryMigrationMarker();
	if (ghost->getScreenPlayData("KnightPvpPolicy", "factionOvertVersion") !=
			expectedMarker ||
			(policyMode == KnightPvpPolicy::Mode::FORCED_OVERT_PVP &&
			 player->getFactionStatus() != FactionStatus::OVERT)) {
		result.code = CustomAdmissionCode::PROJECTION_PENDING;
		return result;
	}
	result.code = CustomAdmissionCode::COMPLETE;
	return result;
}

bool verifyCustomKnightAdmission(CreatureObject* player,
		uint64_t transitionNonce, int council) {
	if (player == nullptr || !player->isPlayerCreature() || transitionNonce == 0 ||
			(council != 1 && council != 2) || !isEnabledFor(player))
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->getFrsData() == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	return verifyCustomKnightAdmissionLocked(player, ghost, transitionNonce, council);
}

bool markCustomKnightTransitionDone(CreatureObject* player,
		uint64_t transitionNonce, int council) {
	if (player == nullptr || !player->isPlayerCreature() || transitionNonce == 0 ||
			(council != 1 && council != 2) || !isEnabledFor(player))
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	const CustomTransition transition{player->getObjectID(), transitionNonce, council};
	const String encoded = encodeCustomTransition(transition);
	CustomTransition begun;
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED ||
			snapshot.provenance != MembershipProvenance::CUSTOM_TRANSITION ||
			snapshot.currentCouncil != council || snapshot.currentRank < 0 ||
			!decodeCustomTransition(ghost->getScreenPlayData(
					dataNamespace(), customTransitionKey()), begun) ||
			begun.playerID != transition.playerID ||
			begun.transitionNonce != transitionNonce || begun.council != council)
		return false;
	const String existing = ghost->getScreenPlayData(
			dataNamespace(), customTransitionDoneKey());
	if (!existing.isEmpty()) {
		CustomTransition done;
		return existing == encoded && decodeCustomTransition(existing, done) &&
				done.playerID == player->getObjectID() &&
				done.transitionNonce == transitionNonce && done.council == council &&
				reconcileCompletedCustomKnightProjection(player, ghost, snapshot, false);
	}
	if (!verifyCustomKnightAdmissionLocked(player, ghost, transitionNonce, council))
		return false;
	if (existing.isEmpty())
		ghost->setScreenPlayData(dataNamespace(), customTransitionDoneKey(), encoded);
	return ghost->getScreenPlayData(dataNamespace(), customTransitionDoneKey()) == encoded &&
			reconcileCompletedCustomKnightProjection(player, ghost, snapshot, false);
}

bool ensureMigrated(CreatureObject* player, bool notifyClient) {
	if (!isEnabledFor(player))
		return true;
	if (player == nullptr || !player->isPlayerCreature())
		return false;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->getFrsData() == nullptr)
		return false;
	Locker ghostLocker(ghost, player);

	FrsData* frsData = ghost->getFrsData();
	const String encoded = getSnapshot(ghost);
	Snapshot snapshot;

	if (encoded.isEmpty()) {
		const int oldCouncil = frsData->getCouncilType();
		const int oldRank = frsData->getRank();
		const int oldExperience = ghost->getExperience("force_rank_xp");
		if (oldCouncil < 0 || oldCouncil > 2 || oldRank < -1 || oldRank > 11 || oldExperience < 0)
			return false;
		const bool legacyKnightRecognized = hasMigrationKnightState(player, oldCouncil, oldRank);
		// Vlu owner-approved reset: nobody keeps Knight/FRS membership. Persist
		// notice eligibility independently, including Knights with no council.
		ghost->setScreenPlayData(dataNamespace(), "vluKnightResetNotice", legacyKnightRecognized ? "P" : "N");
		ghost->setScreenPlayData(dataNamespace(), "vluKnightResetVersion", "1");
		snapshot = {Phase::RESET_PENDING, oldCouncil, oldRank, oldExperience,
				MembershipProvenance::NONE, 0, -1, 0, 0, 0};
		setSnapshot(ghost, snapshot); // durable intent precedes every reset write
	} else if (!decode(encoded, snapshot)) {
		return false; // unknown, future, or corrupt records never restart migration
	}

	if (snapshot.phase == Phase::COMMITTED) {
		if (ghost->getScreenPlayData(dataNamespace(), "vluKnightResetVersion") != "1")
			return false; // Foreign/unreviewed migration history needs explicit recovery.
		if (snapshot.provenance == MembershipProvenance::NONE &&
				!clearVluLegacyKnightProjection(player, ghost, notifyClient))
			return false;
		if (snapshot.provenance == MembershipProvenance::CUSTOM_TRANSITION &&
				!customTransitionIsDone(ghost, snapshot, player->getObjectID())) {
			CustomTransition transition;
			return snapshot.currentRank == 0 && snapshot.currentExperience == 0 &&
					(snapshot.currentCouncil == 1 || snapshot.currentCouncil == 2) &&
					decodeCustomTransition(ghost->getScreenPlayData(
							dataNamespace(), customTransitionKey()), transition) &&
					transition.playerID == player->getObjectID() &&
					transition.council == snapshot.currentCouncil;
		}
		// Finish an interrupted XP delivery before any login projection or paid
		// training can observe, reset, or spend the pre-award snapshot.
		if (!recoverRewardLocked(ghost, snapshot, notifyClient))
			return false;
		if (frsData->getCouncilType() != snapshot.currentCouncil)
			frsData->setCouncilType(snapshot.currentCouncil);
		if (frsData->getRank() != snapshot.currentRank)
			frsData->setRank(snapshot.currentRank);
		if (!reconcileJediStateProjection(ghost, snapshot, notifyClient))
			return false;
		reconcileAccessProjection(player, ghost, snapshot, notifyClient);
		if (!setExactExperience(ghost, snapshot.currentExperience, notifyClient))
			return false;
		if (snapshot.provenance == MembershipProvenance::CUSTOM_TRANSITION &&
				!reconcileCompletedCustomKnightProjection(player, ghost, snapshot, notifyClient))
			return false;
		ZoneServer* zoneServer = player->getZoneServer();
		FrsManager* manager = zoneServer == nullptr ? nullptr : zoneServer->getFrsManager();
		return recoverTrainingLocked(manager, player, ghost, snapshot, notifyClient) ==
				TrainingCode::COMPLETE;
	}

	if (ghost->getScreenPlayData(dataNamespace(), "vluKnightResetVersion") != "1" ||
			snapshot.provenance != MembershipProvenance::NONE ||
			!player->isPersistent() || !ghost->isPersistent() ||
			!ObjectManager::instance()->checkpointVluKnightReset(player, false))
		return false;
	// Only the pending migration clears historical completion. COMMITTED
	// players keep every attempt and reward earned after this checkpoint.
	ghost->clearScreenPlayData("KnightTrials");
	if (!clearVluLegacyKnightProjection(player, ghost, notifyClient))
		return false;
	frsData->setCouncilType(snapshot.currentCouncil);
	frsData->setRank(snapshot.currentRank);
	if (!reconcileJediStateProjection(ghost, snapshot, notifyClient))
		return false;
	if (!setExactExperience(ghost, snapshot.currentExperience, notifyClient))
		return false;
	reconcileAccessProjection(player, ghost, snapshot, notifyClient);
	if (frsData->getRank() != snapshot.currentRank ||
			frsData->getCouncilType() != snapshot.currentCouncil)
		return false;

	snapshot.phase = Phase::COMMITTED;
	setSnapshot(ghost, snapshot); // single-key commit is the last persistent transition
	if (!ObjectManager::instance()->checkpointVluKnightReset(player, true)) {
		snapshot.phase = Phase::RESET_PENDING;
		setSnapshot(ghost, snapshot);
		return false;
	}
	return true;
}

void notifyVluKnightReset(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || !ghost->isOnline() || ghost->isLoading())
		return;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED ||
			ghost->getScreenPlayData(dataNamespace(), "vluKnightResetNotice") != "P")
		return;
	ManagedReference<SuiMessageBox*> box = new SuiMessageBox(player, SuiWindowType::NONE);
	box->setPromptTitle("Jedi Knight and FRS Reset");
	box->setPromptText("Your previous Jedi Knight standing and all Force Ranking System progress and experience have been reset. Full Light or Dark Jedi Master training is required for a Knight Trials invitation, including for former Knights. Once you meet the requirements, meditate at a Jedi shrine to begin the new Knight Trials. Your other Jedi training and belongings have been preserved. After you complete the trials and become a Knight again, you will be overt and attackable by any player, and Jedi bounty hunting remains active.");
	ghost->addSuiBox(box);
	player->sendMessage(box->generateMessage());
	ghost->setScreenPlayData(dataNamespace(), "vluKnightResetNotice", "S");
}

bool ensureLegacyRankZeroRobeEntitlement(CreatureObject* player) {
	if (!isEnabledFor(player) || player == nullptr || !player->isPlayerCreature() ||
			player->getObjectID() == 0 || player->getObjectID() == ULLONG_MAX)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->getFrsData() == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED ||
			snapshot.provenance != MembershipProvenance::LEGACY_RECOGNIZED ||
			snapshot.archiveRank < 0 || snapshot.archiveRank > 11 ||
			(snapshot.archiveCouncil != 1 && snapshot.archiveCouncil != 2) ||
			snapshot.currentCouncil != snapshot.archiveCouncil || snapshot.currentRank < 0 ||
			ghost->getFrsData()->getCouncilType() != snapshot.currentCouncil ||
			ghost->getFrsData()->getRank() != snapshot.currentRank)
		return false;
	const String stored = ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey());
	std::vector<RobeEntitlement> entries;
	if (!stored.isEmpty()) {
		if (!decodeRobeEntitlementsInternal(stored.toCharArray(), entries) || entries.empty())
			return false;
		for (const RobeEntitlement& entry : entries)
			if (entry.playerID != player->getObjectID() || entry.council != snapshot.currentCouncil ||
					canonicalRobeTemplateInternal(entry.council, entry.rewardRank) == nullptr)
				return false;
		return true;
	}
	RobeEntitlement rankZero;
	rankZero.rewardRank = 0;
	rankZero.playerID = player->getObjectID();
	rankZero.rewardNonce = player->getObjectID() ^ LEGACY_RANK_ZERO_ROBE_NONCE_DOMAIN;
	if (rankZero.rewardNonce == 0 || rankZero.rewardNonce == ULLONG_MAX)
		return false;
	rankZero.council = snapshot.currentCouncil;
	rankZero.objectTemplate = canonicalRobeTemplateInternal(rankZero.council, 0);
	entries.push_back(rankZero);
	const std::string encoded = encodeRobeEntitlementsInternal(entries);
	if (encoded.empty())
		return false;
	ghost->setScreenPlayData(dataNamespace(), robeEntitlementsKey(), encoded.c_str());
	return ghost->getScreenPlayData(dataNamespace(), robeEntitlementsKey()) == encoded.c_str();
}

RobeRecoveryRoute robeRecoveryRoute(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() ||
			player->getObjectID() == 0 || player->getObjectID() == ULLONG_MAX)
		return RobeRecoveryRoute::FAIL_CLOSED;
	if (!isEnabledFor(player))
		return RobeRecoveryRoute::LEGACY_FALLBACK;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr || ghost->getFrsData() == nullptr)
		return RobeRecoveryRoute::FAIL_CLOSED;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED)
		return RobeRecoveryRoute::FAIL_CLOSED;
	if (snapshot.provenance == MembershipProvenance::NONE)
		return snapshot.currentCouncil == 0 && snapshot.currentRank == -1 &&
				snapshot.currentExperience == 0 &&
				ghost->getFrsData()->getCouncilType() == 0 &&
				ghost->getFrsData()->getRank() == -1 ?
				RobeRecoveryRoute::LEGACY_FALLBACK : RobeRecoveryRoute::FAIL_CLOSED;
	return membershipCanProgress(ghost, snapshot, player->getObjectID()) &&
			ghost->getFrsData()->getCouncilType() == snapshot.currentCouncil &&
			ghost->getFrsData()->getRank() == snapshot.currentRank ?
			RobeRecoveryRoute::EARNED_JOURNAL : RobeRecoveryRoute::FAIL_CLOSED;
}

bool hasLegacyRecognizedIdentity(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;

	ManagedReference<PlayerObject*> ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;

	// PvP status broadcasts enter here while holding a DIFFERENT player lock.
	// Do not acquire this player's or ghost's object lock: reciprocal broadcasts
	// would deadlock and block the task-manager save barrier. The screenplay
	// accessor copies one complete journal string under its private leaf mutex.
	// A valid stored snapshot itself enables earned-state recognition, so no
	// separate (racy) isEnabledFor/read is needed. Mutating paths keep their locks.
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot))
		return false;

	return snapshot.phase == Phase::COMMITTED &&
			snapshot.provenance == MembershipProvenance::LEGACY_RECOGNIZED &&
			snapshot.currentRank >= 0;
}

bool captureLegacyGen5Entitlement(CreatureObject* player) {
	if (!isEnabledFor(player) || player == nullptr || !player->isPlayerCreature())
		return false;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);

	const String outcome = ghost->getScreenPlayData(
			dataNamespace(), "legacyGen5Entitlement");
	if (!outcome.isEmpty()) {
		if (outcome != "0" && outcome != "1")
			return false;
		int council = 0;
		return outcome == "1" && getLegacyGen5CaptureCouncil(player, ghost, council);
	}

	// An unknown/future/corrupt authoritative record cannot be used as legacy
	// provenance and is left untouched for future recovery. A valid evaluated
	// state receives a terminal 0/1 outcome before rank-11 projection can run.
	int council = 0;
	const String encoded = getSnapshot(ghost);
	if (!encoded.isEmpty()) {
		Snapshot decoded;
		if (!decode(encoded, decoded))
			return false;
	}
	const bool entitled = getLegacyGen5CaptureCouncil(player, ghost, council) &&
			hasMatchingLegacyGen5Skill(player, council);
	ghost->setScreenPlayData(dataNamespace(), "legacyGen5Entitlement",
			entitled ? "1" : "0");
	return entitled;
}

bool hasLegacyGen5Entitlement(CreatureObject* player) {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	if (ghost->getScreenPlayData(dataNamespace(), "legacyGen5Entitlement") != "1")
		return false;
	int council = 0;
	return getLegacyGen5CaptureCouncil(player, ghost, council);
}

int authoritativeRank(CreatureObject* player) {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return -1;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	return decode(getSnapshot(ghost), snapshot) &&
			snapshot.phase == Phase::COMMITTED &&
			membershipCanProgress(ghost, snapshot, player->getObjectID()) ?
			snapshot.currentRank : -1;
}
int authoritativeCouncil(CreatureObject* player) {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return 0;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	return decode(getSnapshot(ghost), snapshot) &&
			snapshot.phase == Phase::COMMITTED &&
			membershipCanProgress(ghost, snapshot, player->getObjectID()) ?
			snapshot.currentCouncil : 0;
}


int authoritativeExperience(CreatureObject* player) {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return -1;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	return decode(getSnapshot(ghost), snapshot) &&
			snapshot.phase == Phase::COMMITTED &&
			membershipCanProgress(ghost, snapshot, player->getObjectID()) ?
			snapshot.currentExperience : -1;
}

void syncExperience(CreatureObject* player) {
	if (!isEnabledFor(player) || player == nullptr || player->getPlayerObject() == nullptr)
		return;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED ||
			!membershipCanProgress(ghost, snapshot, player->getObjectID()))
		return;

	snapshot.currentExperience = ghost->getExperience("force_rank_xp");
	setSnapshot(ghost, snapshot);
}

RewardDeliveryResult awardNpcDeathReward(CreatureObject* player,
		const NpcDeathRewardSource& source, int requestedExperience,
		bool notifyClient, bool trustedPreparedEventDelivery) {
	RewardDeliveryResult result;
	if (player == nullptr || !player->isPlayerCreature() ||
			player->getPlayerObject() == nullptr) {
		result.code = RewardDeliveryCode::INVALID_PLAYER;
		return result;
	}
	if (!isEnabledFor(player)) {
		result.code = RewardDeliveryCode::DISABLED;
		return result;
	}
	if (!source.isValid() || requestedExperience <= 0 ||
			!ensureMigrated(player, false)) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr) {
		result.code = RewardDeliveryCode::INVALID_PLAYER;
		return result;
	}
	Locker ghostLocker(ghost, player);
	if (!trustedPreparedEventDelivery && hasPreparedExternalRewardLocked(
			ghost, player->getObjectID())) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}

	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}
	if (!membershipCanProgress(ghost, snapshot, player->getObjectID()) ||
			snapshot.currentRank < 0 ||
			(snapshot.currentCouncil != 1 && snapshot.currentCouncil != 2)) {
		result.code = RewardDeliveryCode::NOT_MEMBER;
		result.experience = snapshot.currentExperience;
		return result;
	}

	std::vector<RewardKey> history;
	if (!decodeRewardHistory(ghost->getScreenPlayData(dataNamespace(), "rewardHistory"), history)) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}
	const RewardKey incoming = {source.victimID, source.lifeSequence, source.deathTime};

	const String pendingEncoded = ghost->getScreenPlayData(dataNamespace(), "rewardPending");
	if (!pendingEncoded.isEmpty()) {
		RewardJournal pending;
		if (!decodeRewardJournal(pendingEncoded, pending)) {
			result.code = RewardDeliveryCode::CORRUPT_STATE;
			return result;
		}
		const int liveExperience = ghost->getExperience("force_rank_xp");
		const bool alreadyCommitted = rewardHistoryContains(history, pending.key);
		if (alreadyCommitted) {
			if (liveExperience != pending.afterExperience ||
					snapshot.currentExperience != pending.afterExperience) {
				result.code = RewardDeliveryCode::CORRUPT_STATE;
				return result;
			}
		} else {
			if (liveExperience == pending.beforeExperience)
				ghost->addExperience("force_rank_xp", pending.amount, notifyClient);
			else if (liveExperience != pending.afterExperience) {
				result.code = RewardDeliveryCode::CORRUPT_STATE;
				return result;
			}
			if (ghost->getExperience("force_rank_xp") != pending.afterExperience ||
					(snapshot.currentExperience != pending.beforeExperience &&
					 snapshot.currentExperience != pending.afterExperience)) {
				result.code = RewardDeliveryCode::CORRUPT_STATE;
				return result;
			}
			snapshot.currentExperience = pending.afterExperience;
			setSnapshot(ghost, snapshot);
			appendRewardHistory(history, pending.key);
			ghost->setScreenPlayData(dataNamespace(), "rewardHistory",
					encodeRewardHistory(history));
		}
		ghost->deleteScreenPlayData(dataNamespace(), "rewardPending");
		if (sameRewardKey(pending.key, incoming)) {
			result.code = RewardDeliveryCode::DUPLICATE;
			result.experience = pending.afterExperience;
			return result;
		}
	}

	if (rewardHistoryContains(history, incoming)) {
		result.code = RewardDeliveryCode::DUPLICATE;
		result.experience = snapshot.currentExperience;
		return result;
	}
	const int liveExperience = ghost->getExperience("force_rank_xp");
	if (liveExperience != snapshot.currentExperience || liveExperience < 0 ||
			liveExperience > MAX_FRS_EXPERIENCE) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}
	if (liveExperience == MAX_FRS_EXPERIENCE) {
		result.code = RewardDeliveryCode::CAPPED;
		result.experience = liveExperience;
		return result;
	}

	const int amount = Math::min(requestedExperience,
			MAX_FRS_EXPERIENCE - liveExperience);
	RewardJournal journal = {incoming, amount, liveExperience, liveExperience + amount};
	const String encodedJournal = encodeRewardJournal(journal);
	ghost->setScreenPlayData(dataNamespace(), "rewardPending", encodedJournal);
	if (ghost->getScreenPlayData(dataNamespace(), "rewardPending") != encodedJournal) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}

	ghost->addExperience("force_rank_xp", amount, notifyClient);
	if (ghost->getExperience("force_rank_xp") != journal.afterExperience) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}
	snapshot.currentExperience = journal.afterExperience;
	setSnapshot(ghost, snapshot);
	appendRewardHistory(history, incoming);
	const String encodedHistory = encodeRewardHistory(history);
	ghost->setScreenPlayData(dataNamespace(), "rewardHistory", encodedHistory);
	if (ghost->getScreenPlayData(dataNamespace(), "rewardHistory") != encodedHistory) {
		result.code = RewardDeliveryCode::CORRUPT_STATE;
		return result;
	}
	ghost->deleteScreenPlayData(dataNamespace(), "rewardPending");

	result.code = RewardDeliveryCode::AWARDED;
	result.awarded = amount;
	result.experience = journal.afterExperience;
	if (notifyClient && result.awarded > 0) {
		StringIdChatParameter message("@force_rank:experience_granted");
		message.setDI(result.awarded);
		player->sendSystemMessage(message);
	}
	return result;
}

int trainingCostForNextRank(FrsManager* manager, int nextRank) {
	return trainingCost(manager, nextRank);
}

bool canDiscussTraining(CreatureObject* player, CreatureObject* trainer) {
	if (player == nullptr || !player->isPlayerCreature() || trainer == nullptr ||
			!isEnabledFor(player))
		return false;

	Locker playerLocker(player);
	Locker trainerLocker(trainer, player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);

	Snapshot snapshot;
	ZoneServer* zoneServer = player->getZoneServer();
	FrsManager* manager = zoneServer == nullptr ? nullptr : zoneServer->getFrsManager();
	return decode(getSnapshot(ghost), snapshot) && snapshot.phase == Phase::COMMITTED &&
			membershipCanProgress(ghost, snapshot, player->getObjectID()) &&
			snapshot.currentRank >= 0 &&
			isAssignedTrainer(manager, player, trainer, snapshot.currentCouncil);
}

TrainingQuote prepareTraining(FrsManager* manager, CreatureObject* player,
		CreatureObject* trainer) {
	TrainingQuote quote;
	if (player == nullptr || !player->isPlayerCreature()) {
		quote.code = TrainingCode::INVALID_PLAYER;
		return quote;
	}
	if (!isEnabledFor(player)) {
		quote.code = TrainingCode::DISABLED;
		return quote;
	}
	if (trainer == nullptr) {
		quote.code = TrainingCode::INVALID_TRAINER;
		return quote;
	}
	if (!ensureMigrated(player, false)) {
		quote.code = TrainingCode::CORRUPT_STATE;
		return quote;
	}

	Locker playerLocker(player);
	Locker trainerLocker(trainer, player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr) {
		quote.code = TrainingCode::INVALID_PLAYER;
		return quote;
	}
	Locker ghostLocker(ghost, player);
	if (hasPreparedExternalRewardLocked(ghost, player->getObjectID())) {
		quote.code = TrainingCode::CORRUPT_STATE;
		return quote;
	}
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED) {
		quote.code = TrainingCode::CORRUPT_STATE;
		return quote;
	}
	if (!isAssignedTrainer(manager, player, trainer, snapshot.currentCouncil)) {
		quote.code = TrainingCode::INVALID_TRAINER;
		return quote;
	}
	quote.council = snapshot.currentCouncil;
	quote.currentRank = snapshot.currentRank;
	quote.experience = snapshot.currentExperience;
	if (!membershipCanProgress(ghost, snapshot, player->getObjectID()) ||
			snapshot.currentRank < 0) {
		quote.code = TrainingCode::NOT_MEMBER;
		return quote;
	}
	if (snapshot.currentRank >= 11) {
		quote.code = TrainingCode::MAX_RANK;
		return quote;
	}

	const String existingEncoded = getTraining(ghost);
	const uint64_t now = static_cast<uint64_t>(System::getMiliTime());
	TrainingJournal existing;
	if (!existingEncoded.isEmpty()) {
		if (!decodeTraining(existingEncoded, existing) ||
				existing.playerID != player->getObjectID()) {
			quote.code = TrainingCode::CORRUPT_STATE;
			return quote;
		}
		if (existing.stage != TrainingStage::QUOTED) {
			quote.code = finishTraining(manager, player, ghost, snapshot, existing, false);
			if (quote.code != TrainingCode::COMPLETE)
				return quote;
			if (!decode(getSnapshot(ghost), snapshot)) {
				quote.code = TrainingCode::CORRUPT_STATE;
				return quote;
			}
			quote.council = snapshot.currentCouncil;
			quote.currentRank = snapshot.currentRank;
			quote.experience = snapshot.currentExperience;
			if (snapshot.currentRank >= 11) {
				quote.code = TrainingCode::MAX_RANK;
				return quote;
			}
		} else if (now <= existing.deadline &&
				existing.trainerID == trainer->getObjectID() &&
				existing.council == snapshot.currentCouncil &&
				existing.currentRank == snapshot.currentRank &&
				existing.nextRank == snapshot.currentRank + 1 &&
				existing.cost == trainingCost(manager, existing.nextRank) &&
				existing.beforeExperience == snapshot.currentExperience) {
			quote.code = TrainingCode::READY;
			quote.nonce = existing.nonce;
			quote.nextRank = existing.nextRank;
			quote.cost = existing.cost;
			return quote;
		}
	}

	quote.nextRank = snapshot.currentRank + 1;
	quote.cost = trainingCost(manager, quote.nextRank);
	if (quote.cost <= 0) {
		quote.code = TrainingCode::CORRUPT_STATE;
		return quote;
	}
	if (snapshot.currentExperience < quote.cost) {
		quote.code = TrainingCode::INSUFFICIENT_XP;
		return quote;
	}
	if (!hasExactSkill(player, rankSkillName(snapshot.currentCouncil, snapshot.currentRank)) ||
			hasExactSkill(player, rankSkillName(snapshot.currentCouncil, quote.nextRank))) {
		quote.code = TrainingCode::PROJECTION_PENDING;
		return quote;
	}

	const uint64_t quoteDuration = manager == nullptr ? 0 :
			manager->getEarnedTrainingQuoteDuration();
	if (quoteDuration == 0 || now == 0 || now > ULLONG_MAX - quoteDuration) {
		quote.code = TrainingCode::CORRUPT_STATE;
		return quote;
	}
	TrainingJournal journal = {TrainingStage::QUOTED, player->getObjectID(),
			trainer->getObjectID(), nextNonce(snapshot, existingEncoded),
			snapshot.currentCouncil, snapshot.currentRank, quote.nextRank,
			quote.cost, snapshot.currentExperience, now, now + quoteDuration};
	snapshot.lastIssuedTrainingNonce = journal.nonce;
	setSnapshot(ghost, snapshot);
	setTraining(ghost, journal);
	quote.code = TrainingCode::READY;
	quote.nonce = journal.nonce;
	return quote;
}

TrainingResult commitTraining(FrsManager* manager, CreatureObject* player,
		CreatureObject* trainer, uint64_t nonce) {
	TrainingResult result;
	if (player == nullptr || !player->isPlayerCreature()) {
		result.code = TrainingCode::INVALID_PLAYER;
		return result;
	}
	if (!isEnabledFor(player)) {
		result.code = TrainingCode::DISABLED;
		return result;
	}
	if (nonce == 0) {
		result.code = TrainingCode::STALE_QUOTE;
		return result;
	}
	const bool migrationReady = ensureMigrated(player, false);

	// Paid APPLYING/PROJECTING recovery and an already-committed replay are player
	// transactions.  They must remain recoverable after the player leaves, the
	// trainer despawns, or the quote window expires.
	{
		Locker playerLocker(player);
		PlayerObject* ghost = player->getPlayerObject();
		if (ghost == nullptr) {
			result.code = TrainingCode::INVALID_PLAYER;
			return result;
		}
		Locker ghostLocker(ghost, player);
		if (hasPreparedExternalRewardLocked(ghost, player->getObjectID())) {
			result.code = TrainingCode::CORRUPT_STATE;
			return result;
		}
		Snapshot snapshot;
		if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED) {
			result.code = TrainingCode::CORRUPT_STATE;
			return result;
		}
		result.currentRank = snapshot.currentRank;
		result.experience = snapshot.currentExperience;

		const String encoded = getTraining(ghost);
		if (encoded.isEmpty()) {
			result.code = migrationReady && snapshot.lastCommittedTrainingNonce == nonce ?
					TrainingCode::COMPLETE : TrainingCode::STALE_QUOTE;
			return result;
		}
		TrainingJournal journal;
		if (!decodeTraining(encoded, journal) || journal.playerID != player->getObjectID() ||
				journal.nonce != nonce) {
			result.code = TrainingCode::STALE_QUOTE;
			return result;
		}
		if (journal.stage != TrainingStage::QUOTED) {
			result.code = finishTraining(manager, player, ghost, snapshot, journal, true);
			result.currentRank = snapshot.currentRank;
			result.experience = snapshot.currentExperience;
			return result;
		}
	}

	// An unpaid quote is still bound to the exact assigned trainer and current
	// world context. Reload it after acquiring the trainer lock so the validation
	// and Q -> A transition are one transaction.
	if (trainer == nullptr) {
		result.code = TrainingCode::INVALID_TRAINER;
		return result;
	}
	Locker playerLocker(player);
	Locker trainerLocker(trainer, player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr) {
		result.code = TrainingCode::INVALID_PLAYER;
		return result;
	}
	Locker ghostLocker(ghost, player);
	if (hasPreparedExternalRewardLocked(ghost, player->getObjectID())) {
		result.code = TrainingCode::CORRUPT_STATE;
		return result;
	}
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED) {
		result.code = TrainingCode::CORRUPT_STATE;
		return result;
	}
	if (!isAssignedTrainer(manager, player, trainer, snapshot.currentCouncil)) {
		result.code = TrainingCode::INVALID_TRAINER;
		return result;
	}
	result.currentRank = snapshot.currentRank;
	result.experience = snapshot.currentExperience;
	TrainingJournal journal;
	const String encoded = getTraining(ghost);
	if (!decodeTraining(encoded, journal) || journal.stage != TrainingStage::QUOTED ||
			journal.playerID != player->getObjectID() ||
			journal.trainerID != trainer->getObjectID() || journal.nonce != nonce) {
		result.code = TrainingCode::STALE_QUOTE;
		return result;
	}
	if (journal.stage == TrainingStage::QUOTED) {
		if (static_cast<uint64_t>(System::getMiliTime()) > journal.deadline) {
			clearTraining(ghost);
			result.code = TrainingCode::STALE_QUOTE;
			return result;
		}
		if (!membershipCanProgress(ghost, snapshot, player->getObjectID()) ||
				snapshot.currentCouncil != journal.council ||
				snapshot.currentRank != journal.currentRank ||
				snapshot.currentExperience != journal.beforeExperience ||
				journal.cost != trainingCost(manager, journal.nextRank) ||
				snapshot.currentExperience < journal.cost) {
			clearTraining(ghost);
			result.code = TrainingCode::STALE_QUOTE;
			return result;
		}
		journal.stage = TrainingStage::APPLYING;
		setTraining(ghost, journal);
	}

	result.code = finishTraining(manager, player, ghost, snapshot, journal, true);
	result.currentRank = snapshot.currentRank;
	result.experience = snapshot.currentExperience;
	return result;
}

bool recoverTraining(CreatureObject* player, bool notifyClient) {
	if (player == nullptr || !player->isPlayerCreature() || !isEnabledFor(player))
		return false;
	if (!ensureMigrated(player, notifyClient))
		return false;

	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	if (hasPreparedExternalRewardLocked(ghost, player->getObjectID()))
		return false;
	Snapshot snapshot;
	if (!decode(getSnapshot(ghost), snapshot) || snapshot.phase != Phase::COMMITTED ||
			!membershipCanProgress(ghost, snapshot, player->getObjectID()))
		return false;
	ZoneServer* zoneServer = player->getZoneServer();
	FrsManager* manager = zoneServer == nullptr ? nullptr : zoneServer->getFrsManager();
	return recoverTrainingLocked(manager, player, ghost, snapshot, notifyClient) ==
			TrainingCode::COMPLETE;
}

} // namespace EarnedFrsState
