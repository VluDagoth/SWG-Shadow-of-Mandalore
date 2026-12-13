#include "PersonalJediTrialManager.h"
#include "PersonalJediTrialPresentation.h"

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <sstream>

#include "conf/ConfigManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/creature/variables/Skill.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "templates/params/creature/CreaturePosture.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/frs/KnightPvpPolicy.h"
#include "server/zone/managers/frs/KnightRaidWorldService.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/objects/creature/commands/QueueCommand.h"
#include "server/zone/objects/creature/commands/CombatQueueCommand.h"
#include "server/zone/objects/tangible/threat/ThreatMap.h"
#include "server/chat/StringIdChatParameter.h"

namespace PersonalJediTrials {
namespace {

using namespace PersonalJediTrialState;

struct DamageOverTimeAuthority {
	uint64_t token = 0;
	uint64_t defenderID = 0;
	uint64_t attackerID = 0;
};

struct ShrineConfirmation {
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	uint64_t shrineID = 0;
	Alignment alignment = Alignment::NONE;
	uint64_t nonce = 0;
	uint64_t deadline = 0;
};

const char* shrineConfirmationKey() {
	return "shrineConfirmation";
}

bool validFinalShrineLocked(CreatureObject* player, SceneObject* shrine) {
	return player != nullptr && shrine != nullptr && player->isPlayerCreature() &&
			player->getPlayerObject() != nullptr && !player->isDead() &&
			!player->isIncapacitated() && player->getPosture() == CreaturePosture::CROUCHED &&
			player->getZoneUnsafe() != nullptr &&
			shrine->getZoneUnsafe() == player->getZoneUnsafe() &&
			shrine->getParentID() == player->getParentID() &&
			shrine->getServerObjectCRC() ==
				STRING_HASHCODE("object/tangible/jedi/force_shrine_stone.iff") &&
			shrine->isInRange(player, 8.f);
}

bool parseStrictUnsigned(const std::string& value, uint64_t& result) {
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

String encodeShrineConfirmation(const ShrineConfirmation& confirmation) {
	StringBuffer encoded;
	encoded << "1;" << confirmation.ownerID << ";" << confirmation.generation << ";"
			<< confirmation.shrineID << ";" << static_cast<int>(confirmation.alignment)
			<< ";" << confirmation.nonce << ";" << confirmation.deadline;
	return encoded.toString();
}

bool decodeShrineConfirmation(const String& encoded, ShrineConfirmation& confirmation) {
	const std::string canonical(encoded.toCharArray());
	if (canonical.empty() || canonical.back() == ';')
		return false;
	std::stringstream stream(canonical);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ';'))
		fields.push_back(field);
	uint64_t alignment = 0;
	if (fields.size() != 7 || fields[0] != "1" ||
			!parseStrictUnsigned(fields[1], confirmation.ownerID) || confirmation.ownerID == 0 ||
			!parseStrictUnsigned(fields[2], confirmation.generation) || confirmation.generation == 0 ||
			!parseStrictUnsigned(fields[3], confirmation.shrineID) || confirmation.shrineID == 0 ||
			!parseStrictUnsigned(fields[4], alignment) || alignment < 1 || alignment > 2 ||
			!parseStrictUnsigned(fields[5], confirmation.nonce) || confirmation.nonce == 0 ||
			!parseStrictUnsigned(fields[6], confirmation.deadline) || confirmation.deadline == 0)
		return false;
	confirmation.alignment = static_cast<Alignment>(alignment);
	return encodeShrineConfirmation(confirmation) == encoded;
}

thread_local std::vector<DamageOverTimeAuthority> damageOverTimeAuthorities;
thread_local uint64_t nextDamageOverTimeToken = 1;

const char* snapshotKey() {
	return "snapshot";
}

bool readLocked(PlayerObject* ghost, Snapshot& snapshot) {
	const String encoded = ghost->getScreenPlayData(Manager::dataNamespace(), snapshotKey());
	return !encoded.isEmpty() && decode(encoded.toCharArray(), snapshot);
}

void writeLocked(PlayerObject* ghost, const Snapshot& snapshot) {
	ghost->setScreenPlayData(Manager::dataNamespace(), snapshotKey(), encode(snapshot).c_str());
}

bool hasExactSkills(CreatureObject* player, const char* const* names, size_t count) {
	const SkillList* skills = player == nullptr ? nullptr : player->getSkillList();
	if (skills == nullptr)
		return false;
	ReadLocker readLocker(skills->getLock());
	for (size_t required = 0; required < count; ++required) {
		bool found = false;
		for (int index = 0; index < skills->size(); ++index) {
			Skill* skill = skills->get(index);
			if (skill != nullptr && skill->getSkillName() == names[required]) {
				found = true;
				break;
			}
		}
		if (!found)
			return false;
	}
	return true;
}

uint32_t actualTemplateCRC(SceneObject* actor) {
	if (actor == nullptr)
		return 0;
	if (actor->isAiAgent()) {
		AiAgent* agent = cast<AiAgent*>(actor);
		const CreatureTemplate* creatureTemplate = agent == nullptr ? nullptr : agent->getCreatureTemplate();
		return creatureTemplate == nullptr ? 0 : creatureTemplate->getTemplateName().hashCode();
	}
	return actor->getServerObjectCRC();
}

EventType deathEventFor(const ActorRecord& actor) {
	switch (actor.role) {
	case Role::WAVE_OBJECTIVE:
		for (uint8_t value = 0; value <= static_cast<uint8_t>(EventType::ASCENSION_REFLECTION_DIED); ++value) {
			const EventType event = static_cast<EventType>(value);
			if ((actor.allowedEvents & eventMask(event)) != 0)
				return event;
		}
		break;
	case Role::BLADE_BATTLEMASTER: return EventType::BLADE_BOSS_DIED;
	case Role::HUNTER_ELITE: return EventType::HUNTER_ELITE_DIED;
	case Role::LOST_GUARDIAN: return EventType::LOST_GUARDIAN_DIED;
	case Role::SIEGE_POSITION_1:
	case Role::SIEGE_POSITION_2:
	case Role::SIEGE_POSITION_3: return EventType::SIEGE_POSITION_LOST;
	case Role::SIEGE_COMMANDER: return EventType::SIEGE_COMMANDER_DIED;
	case Role::ASCENSION_GUARDIAN_1:
	case Role::ASCENSION_GUARDIAN_2:
	case Role::ASCENSION_GUARDIAN_3: return EventType::ASCENSION_GUARDIAN_DIED;
	case Role::ASCENSION_REFLECTION: return EventType::ASCENSION_REFLECTION_DIED;
	default: break;
	}
	return static_cast<EventType>(255);
}

bool activeAdministrativeState(CreatureObject* player) {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return false;
	return player->getPlayerObject()->hasGodMode() || player->isInvulnerable();
}

bool encounterActivePhase(Trial trial, Phase phase) {
	// Approach is travel/preparation. Hunter warning and deceptive pause retain
	// arena/support isolation after activation even though no hostile cohort is
	// exposed during those brief presentation phases.
	if (trial == Trial::BLADE)
		return phase == Phase::BLADE_TECHNIQUE || phase == Phase::BLADE_CONTROL ||
				phase == Phase::BLADE_ENDURANCE || phase == Phase::BLADE_BATTLEMASTER;
	if (trial == Trial::HUNTER)
		return phase == Phase::HUNTER_WARNING || phase == Phase::HUNTER_MIXED ||
				phase == Phase::HUNTER_DROIDS || phase == Phase::HUNTER_HEAVY ||
				phase == Phase::HUNTER_PAUSE || phase == Phase::HUNTER_ELITE;
	if (trial == Trial::LOST_JEDI)
		return phase == Phase::LOST_BRANCH || phase == Phase::LOST_GUARDIAN;
	if (trial == Trial::SIEGE)
		return phase == Phase::SIEGE_ASSAULT || phase == Phase::SIEGE_HEAVY ||
				phase == Phase::SIEGE_BREACH || phase == Phase::SIEGE_COMMANDER;
	if (trial == Trial::ASCENSION)
		return phase == Phase::ASCENSION_GUARDIANS ||
				phase == Phase::ASCENSION_CHAMBER || phase == Phase::ASCENSION_ARTIFACT ||
				phase == Phase::ASCENSION_REFLECTION;
	return false;
}

bool immediateEncounterSuccessor(Trial trial, Phase previous, Phase current) {
	if (trial == Trial::LOST_JEDI)
		return previous == Phase::LOST_BRANCH && current == Phase::LOST_GUARDIAN;
	if (trial != Trial::SIEGE)
		return false;
	return (previous == Phase::SIEGE_ASSAULT && current == Phase::SIEGE_HEAVY) ||
			(previous == Phase::SIEGE_HEAVY && current == Phase::SIEGE_BREACH) ||
			(previous == Phase::SIEGE_BREACH && current == Phase::SIEGE_COMMANDER);
}

bool isInteractionEvent(EventType event) {
	switch (event) {
	case EventType::BLADE_APPROACH_REACHED:
	case EventType::HUNTER_APPROACH_REACHED:
	case EventType::HUNTER_WARNING_FINISHED:
	case EventType::HUNTER_PAUSE_FINISHED:
	case EventType::LOST_SEARCH_CLUE:
	case EventType::LOST_CAMP_CLUE:
	case EventType::LOST_RUIN_CLUE:
	case EventType::LOST_DIALOGUE_CHOICE:
	case EventType::SIEGE_DEPLOYED:
	case EventType::ASCENSION_APPROACH_REACHED:
	case EventType::ASCENSION_CHAMBER_ENTERED:
	case EventType::ASCENSION_ARTIFACT_USED:
		return true;
	default:
		return false;
	}
}

bool isDedicatedPersonalActor(SceneObject* object) {
	if (object == nullptr || !object->isAiAgent())
		return false;
	const uint32_t crc = actualTemplateCRC(object);
	for (const char* name : {
			"custom_knight_trial_blade_technique",
			"custom_knight_trial_blade_control",
			"custom_knight_trial_blade_endurance",
			"custom_knight_trial_blade_technique_striker",
			"custom_knight_trial_blade_technique_duelist",
			"custom_knight_trial_blade_control_marksman",
			"custom_knight_trial_blade_control_disruptor",
			"custom_knight_trial_blade_endurance_assault",
			"custom_knight_trial_blade_endurance_guard",
			"custom_knight_trial_blade_battlemaster",
			"custom_knight_trial_hunter_melee",
			"custom_knight_trial_hunter_ranged",
			"custom_knight_trial_hunter_tracker",
			"custom_knight_trial_hunter_control_droid",
			"custom_knight_trial_hunter_heavy",
			"custom_knight_trial_hunter_elite_saber",
			"custom_knight_trial_hunter_elite_force",
			"custom_knight_trial_hunter_elite_defense",
			"custom_knight_trial_lost_aggressor",
			"custom_knight_trial_lost_story_jedi",
			"custom_knight_trial_lost_reclaimer",
			"custom_knight_trial_lost_corruption",
			"custom_knight_trial_lost_dialogue",
			"custom_knight_trial_lost_ally",
			"custom_knight_trial_lost_guardian",
			"custom_knight_trial_siege_assault",
			"custom_knight_trial_siege_heavy",
			"custom_knight_trial_siege_walker",
			"custom_knight_trial_siege_breacher",
			"custom_knight_trial_siege_commander_guard",
			"custom_knight_trial_siege_ally",
			"custom_knight_trial_siege_position",
			"custom_knight_trial_siege_commander",
			"custom_knight_trial_ascension_guardian_technique",
			"custom_knight_trial_ascension_guardian_control",
			"custom_knight_trial_ascension_guardian_endurance",
			"custom_knight_trial_ascension_reflection_light",
			"custom_knight_trial_ascension_reflection_dark"})
		if (crc == String(name).hashCode())
			return true;
	return false;
}

bool sameEncounterSide(Team first, Team second) {
	return (first == Team::HOSTILE) == (second == Team::HOSTILE);
}

bool damagingDot(const DotEffect& effect) {
	return effect.getDotChance() > 0 && effect.getDotDuration() > 0 &&
			(effect.getDotStrength() > 0 || effect.isDotDamageofHit());
}

bool ownerContributedDamage(AiAgent* actor, uint64_t ownerID) {
	if (actor == nullptr || ownerID == 0 || actor->getThreatMap() == nullptr)
		return false;
	ThreatMap copied(*actor->getThreatMap());
	for (int index = 0; index < copied.size(); ++index) {
		CreatureObject* contributor = copied.elementAt(index).getKey();
		if (contributor != nullptr && contributor->getObjectID() == ownerID &&
				copied.elementAt(index).getValue().getTotalDamage() > 0)
			return true;
	}
	return false;
}

} // namespace

bool Manager::isEncounterActivePhase(Trial trial, Phase phase) {
	return encounterActivePhase(trial, phase);
}

Manager& Manager::instance() {
	static auto* manager = new Manager();
	return *manager;
}

ScopedRegisteredDamageOverTime::ScopedRegisteredDamageOverTime(
		TangibleObject* defender, TangibleObject* attacker) {
	access = Manager::instance().beginRegisteredDamageOverTime(
			defender, attacker, token, RegisteredDamageOverTimeOrigin{});
}

ScopedRegisteredDamageOverTime::ScopedRegisteredDamageOverTime(
		TangibleObject* defender, TangibleObject* attacker,
		const RegisteredDamageOverTimeOrigin& origin) {
	access = Manager::instance().beginRegisteredDamageOverTime(
			defender, attacker, token, origin);
}

ScopedRegisteredDamageOverTime::~ScopedRegisteredDamageOverTime() {
	if (token != 0)
		Manager::instance().endRegisteredDamageOverTime(token);
}

EncounterAccess Manager::beginRegisteredDamageOverTime(TangibleObject* defender,
		TangibleObject* attacker, uint64_t& token,
		const RegisteredDamageOverTimeOrigin& origin) {
	token = 0;
	if (defender == nullptr)
		return EncounterAccess::NOT_REGISTERED;
	ActorRecord ignored;
	const bool registeredDefender = actorRegistry.lookup(defender->getObjectID(), ignored);
	if (attacker == nullptr)
		return registeredDefender || isDedicatedPersonalActor(defender) || origin.captured ?
				EncounterAccess::DENY : EncounterAccess::NOT_REGISTERED;
	if (origin.captured) {
		ActorRecord currentOrigin;
		if (origin.ownerID == 0 || origin.generation == 0 || origin.actorID == 0 ||
				(origin.actorID != defender->getObjectID() &&
				 origin.actorID != attacker->getObjectID()) ||
				!actorRegistry.lookup(origin.actorID, currentOrigin) ||
				currentOrigin.ownerID != origin.ownerID ||
				currentOrigin.generation != origin.generation)
			return EncounterAccess::DENY;
	}
	const EncounterAccess result = evaluateAttack(defender, attacker);
	if (result != EncounterAccess::ALLOW)
		return result;
	if (!registeredDefender &&
			!actorRegistry.lookup(attacker->getObjectID(), ignored))
		return EncounterAccess::NOT_REGISTERED;
	token = nextDamageOverTimeToken++;
	if (token == 0)
		token = nextDamageOverTimeToken++;
	damageOverTimeAuthorities.push_back(
			DamageOverTimeAuthority{token, defender->getObjectID(), attacker->getObjectID()});
	return EncounterAccess::ALLOW;
}

RegisteredDamageOverTimeOrigin Manager::captureRegisteredDamageOverTimeOrigin(
		TangibleObject* defender, TangibleObject* attacker) const {
	RegisteredDamageOverTimeOrigin origin;
	ActorRecord defenderRecord;
	ActorRecord attackerRecord;
	const bool registeredDefender = defender != nullptr &&
			actorRegistry.lookup(defender->getObjectID(), defenderRecord);
	const bool registeredAttacker = attacker != nullptr &&
			actorRegistry.lookup(attacker->getObjectID(), attackerRecord);
	if (!registeredDefender && !registeredAttacker)
		return origin;

	origin.captured = true;
	if (registeredDefender && registeredAttacker &&
			(defenderRecord.ownerID != attackerRecord.ownerID ||
			 defenderRecord.generation != attackerRecord.generation))
		return origin;

	const ActorRecord& record = registeredDefender ? defenderRecord : attackerRecord;
	origin.ownerID = record.ownerID;
	origin.generation = record.generation;
	origin.actorID = record.actorID;
	return origin;
}

void Manager::endRegisteredDamageOverTime(uint64_t token) {
	if (token == 0 || damageOverTimeAuthorities.empty() ||
			damageOverTimeAuthorities.back().token != token) {
		damageOverTimeAuthorities.clear();
		return;
	}
	damageOverTimeAuthorities.pop_back();
}

bool Manager::authorizesCurrentDamageOverTime(TangibleObject* defender,
		TangibleObject* attacker) const {
	if (defender == nullptr || attacker == nullptr || damageOverTimeAuthorities.empty())
		return false;
	const DamageOverTimeAuthority& authority = damageOverTimeAuthorities.back();
	return authority.defenderID == defender->getObjectID() &&
			authority.attackerID == attacker->getObjectID();
}

const char* Manager::configKey() {
	return "Core3.Jedi.PersonalTrialMode";
}

const char* Manager::dataNamespace() {
	return "PersonalJediTrialsV1";
}

bool Manager::configuredEnabled() {
	return ConfigManager::instance()->getString(configKey(), "DISABLED") == "NATIVE_PERSONAL_TRIALS";
}

bool Manager::isEnabledFor(CreatureObject* player) {
	if (configuredEnabled())
		return true;
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return false;
	return !player->getPlayerObject()->getScreenPlayData(dataNamespace(), snapshotKey()).isEmpty();
}

bool Manager::eligibleAlignment(CreatureObject* player, Alignment& alignment) {
	alignment = Alignment::NONE;
	if (player == nullptr || !player->isPlayerCreature() || player->getPlayerObject() == nullptr)
		return false;
	// Existing recognized Knights use the separate legacy/earned preservation
	// path. A retained or admin-granted Knight identity must never reopen the
	// pre-Knight trial sequence.
	if (KnightPvpPolicy::isProtectedKnight(player))
		return false;
	static const char* const light[] = {
		"force_title_jedi_rank_02", "jedi_light_side_master_master",
		"jedi_light_side_master_saber_04", "jedi_light_side_master_healing_04",
		"jedi_light_side_master_force_power_04", "jedi_light_side_master_force_manipulation_04"
	};
	static const char* const dark[] = {
		"force_title_jedi_rank_02", "jedi_dark_side_master_master",
		"jedi_dark_side_master_saber_04", "jedi_dark_side_master_healing_04",
		"jedi_dark_side_master_force_power_04", "jedi_dark_side_master_force_manipulation_04"
	};
	const bool isLight = hasExactSkills(player, light, sizeof(light) / sizeof(light[0]));
	const bool isDark = hasExactSkills(player, dark, sizeof(dark) / sizeof(dark[0]));
	if (isLight == isDark)
		return false;
	alignment = isLight ? Alignment::LIGHT : Alignment::DARK;
	return true;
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

StartCode Manager::startAttempt(CreatureObject* player, uint64_t deadline,
		std::string& opaqueGeneration) {
	if (player == nullptr || !player->isPlayerCreature() || player->getObjectID() == 0)
		return StartCode::INVALID_PLAYER;
	if (!isEnabledFor(player))
		return StartCode::DISABLED;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return StartCode::INVALID_PLAYER;
	Locker ghostLocker(ghost, player);
	Alignment alignment;
	if (!eligibleAlignment(player, alignment))
		return StartCode::INELIGIBLE;
	Snapshot snapshot;
	const String encoded = ghost->getScreenPlayData(dataNamespace(), snapshotKey());
	if (encoded.isEmpty()) {
		if (!initialize(snapshot, player->getObjectID(), alignment))
			return StartCode::CORRUPT_STATE;
	} else if (!decode(encoded.toCharArray(), snapshot) || snapshot.ownerID != player->getObjectID()) {
		return StartCode::CORRUPT_STATE;
	}
	if (snapshot.completedPrefix == 5)
		return StartCode::ALL_TRIALS_COMPLETE;
	if (snapshot.phase != Phase::NONE)
		return StartCode::ACTIVE_ATTEMPT;
	if (snapshot.retry == RetryState::CLEANUP_PENDING || snapshot.retry == RetryState::BLOCKED)
		return StartCode::CLEANUP_PENDING;
	if (snapshot.alignment != alignment) {
		// A failed first attempt must not permanently bind a fully trained Master
		// to an obsolete side. Never transfer earned progress or a live encounter.
		// Change only this local candidate; beginAttempt advances the generation
		// and the successful start below persists both changes under these locks.
		if (snapshot.completedPrefix != 0 || snapshot.currentTrial != Trial::BLADE ||
				snapshot.finalState != FinalState::NONE)
			return StartCode::ALIGNMENT_CONFLICT;
		if (!ghost->getScreenPlayData(dataNamespace(), "worldCleanup").isEmpty())
			return StartCode::CLEANUP_PENDING;
		snapshot.alignment = alignment;
	}
	const uint8_t hunterProfile = snapshot.currentTrial == Trial::HUNTER ?
			static_cast<uint8_t>(System::random(2) + 1) : 0;
	if (!beginAttempt(snapshot, player->getObjectID(), alignment, deadline,
			hunterProfile, opaqueGeneration))
		return StartCode::CORRUPT_STATE;
	writeLocked(ghost, snapshot);
	publishRuntimeState(snapshot);
	{
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		liveOwners[player->getObjectID()] = player;
	}
	return StartCode::STARTED;
}

bool Manager::beginCohort(CreatureObject* player, uint64_t cohortID, uint32_t expectedActors) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.phase == Phase::NONE)
		return false;
	return actorRegistry.beginCohort(cohortID, snapshot.ownerID, snapshot.generation,
			snapshot.currentTrial, snapshot.phase, expectedActors);
}

bool Manager::sealCohort(CreatureObject* player, uint64_t cohortID) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.phase == Phase::NONE)
		return false;
	return actorRegistry.sealCohort(cohortID, snapshot.ownerID, snapshot.generation);
}

bool Manager::advanceSiegePositions(CreatureObject* player, Phase previousPhase) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.currentTrial != Trial::SIEGE || snapshot.phase == Phase::NONE)
		return false;
	return actorRegistry.advanceSiegePositions(snapshot.ownerID, snapshot.generation,
			previousPhase, snapshot.phase, snapshot.siegePositionMask);
}

bool Manager::advanceLostAlly(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.currentTrial != Trial::LOST_JEDI ||
			snapshot.phase != Phase::LOST_GUARDIAN || snapshot.lostBranch != 2)
		return false;
	return actorRegistry.advanceLostAlly(snapshot.ownerID, snapshot.generation);
}

bool Manager::registerActor(CreatureObject* player, SceneObject* actor, const ActorSpec& spec) {
	if (player == nullptr || !player->isPlayerCreature() || actor == nullptr ||
			actor->getObjectID() == 0 || spec.templateCRC == 0)
		return false;
	// Public registration is self-contained. Spawn code may already own this
	// reentrant actor lock, but no caller is required to do so.
	Locker actorLocker(actor);
	if (actualTemplateCRC(actor) != spec.templateCRC)
		return false;
	Locker playerLocker(player, actor);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.phase == Phase::NONE)
		return false;
	ActorRecord record;
	record.actorID = actor->getObjectID();
	record.ownerID = snapshot.ownerID;
	record.generation = snapshot.generation;
	record.trial = snapshot.currentTrial;
	record.phase = snapshot.phase;
	record.team = spec.team;
	record.role = spec.role;
	record.templateCRC = spec.templateCRC;
	record.allowedEvents = spec.allowedEvents;
	record.cohortID = spec.cohortID;
	if (!actorRegistry.registerActor(record))
		return false;
	std::lock_guard<std::mutex> ownerGuard(ownerMutex);
	liveOwners[snapshot.ownerID] = player;
	return true;
}

ManagedReference<CreatureObject*> Manager::findLiveOwner(uint64_t ownerID) {
	std::lock_guard<std::mutex> ownerGuard(ownerMutex);
	auto owner = liveOwners.find(ownerID);
	if (owner == liveOwners.end())
		return nullptr;
	// Keep a strong reference alive after ownerMutex is released. Returning the
	// raw pointer from WeakReference::get() would immediately discard the
	// temporary strong pin and race player logout/destruction.
	ManagedReference<CreatureObject*> liveOwner = owner->second.get();
	return liveOwner;
}

void Manager::publishRuntimeState(const Snapshot& snapshot) {
	std::lock_guard<std::mutex> ownerGuard(ownerMutex);
	if (snapshot.phase == Phase::NONE) {
		runtimeOwners.erase(snapshot.ownerID);
		return;
	}
	bool preserveArmed = false;
	bool preserveParticipation = false;
	uint64_t preserveSiegeHold = 0;
	auto previous = runtimeOwners.find(snapshot.ownerID);
	if (previous != runtimeOwners.end()) {
		const RuntimeOwnerState& value = previous->second;
		preserveArmed = value.generation == snapshot.generation &&
				value.trial == snapshot.currentTrial && value.phase == snapshot.phase &&
				value.phaseArmed;
		preserveParticipation = value.generation == snapshot.generation &&
				value.trial == snapshot.currentTrial && value.phase == snapshot.phase &&
				value.ownerParticipated;
		if (value.generation == snapshot.generation && value.phase == snapshot.phase)
			preserveSiegeHold = value.siegeDeploymentHoldUntil;
	}
	runtimeOwners[snapshot.ownerID] = RuntimeOwnerState{
			snapshot.generation, snapshot.currentTrial, snapshot.phase,
			preserveArmed, preserveParticipation, preserveSiegeHold};
}

bool Manager::armCurrentPhase(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() || player->getPlayerObject() == nullptr)
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			!isEncounterActivePhase(snapshot.currentTrial, snapshot.phase))
		return false;
	std::lock_guard<std::mutex> ownerGuard(ownerMutex);
	auto current = runtimeOwners.find(snapshot.ownerID);
	if (current == runtimeOwners.end() || current->second.generation != snapshot.generation ||
			current->second.trial != snapshot.currentTrial || current->second.phase != snapshot.phase)
		return false;
	current->second.phaseArmed = true;
	return true;
}

ApplyCode Manager::poisonAttempt(CreatureObject* owner, SceneObject* actor,
		uint64_t actorID, uint64_t generation) {
	if (owner == nullptr || actor == nullptr)
		return ApplyCode::INVALID_STATE;
	// Death and /kill already hold the actor; interaction and tests need this
	// boundary to establish the same precondition themselves.
	Locker actorLocker(actor);
	Locker playerLocker(owner, actor);
	PlayerObject* ghost = owner->getPlayerObject();
	if (ghost == nullptr)
		return ApplyCode::INVALID_STATE;
	Locker ghostLocker(ghost, owner);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != owner->getObjectID())
		return ApplyCode::INVALID_STATE;
	if (!recordAdminIntervention(snapshot, actorRegistry, actorID,
			owner->getObjectID(), generation) ||
			!invalidateAttempt(snapshot, owner->getObjectID(), generation,
					FailureReason::ADMIN_INTERVENTION))
		return ApplyCode::INVALID_STATE;
	writeLocked(ghost, snapshot);
	publishRuntimeState(snapshot);
	return ApplyCode::ADMIN_INVALIDATED;
}

ApplyCode Manager::notifyRegisteredInteraction(CreatureObject* player, SceneObject* actor,
		EventType eventType, uint8_t variant) {
	if (player == nullptr || actor == nullptr || !isInteractionEvent(eventType))
		return ApplyCode::UNKNOWN_ACTOR;
	Locker actorLocker(actor);
	ActorRecord record;
	if (!actorRegistry.lookup(actor->getObjectID(), record) || record.ownerID != player->getObjectID())
		return ApplyCode::WRONG_OBJECTIVE;
	if (actualTemplateCRC(actor) != record.templateCRC)
		return ApplyCode::WRONG_OBJECTIVE;
	if (activeAdministrativeState(player))
		return poisonAttempt(player, actor, record.actorID, record.generation);
	Locker playerLocker(player, actor);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return ApplyCode::INVALID_STATE;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID())
		return ApplyCode::INVALID_STATE;
	const ApplyCode result = applyRegisteredEvent(snapshot, actorRegistry,
			Event{eventType, actor->getObjectID(), record.ownerID, record.generation, variant});
	if (result == ApplyCode::ADVANCED || result == ApplyCode::UPDATED ||
			result == ApplyCode::TRIAL_COMPLETED || result == ApplyCode::AWAITING_SHRINE ||
			result == ApplyCode::ADMIN_INVALIDATED || result == ApplyCode::ATTEMPT_FAILED)
		writeLocked(ghost, snapshot);
	if (result == ApplyCode::ADVANCED || result == ApplyCode::UPDATED ||
			result == ApplyCode::TRIAL_COMPLETED || result == ApplyCode::AWAITING_SHRINE ||
			result == ApplyCode::ADMIN_INVALIDATED || result == ApplyCode::ATTEMPT_FAILED)
		publishRuntimeState(snapshot);
	return result;
}

ApplyCode Manager::notifyActorDestroyed(AiAgent* actor, TangibleObject* attacker,
		bool isCombatAction) {
	if (actor == nullptr)
		return ApplyCode::UNKNOWN_ACTOR;
	Locker actorLocker(actor);
	if (!actor->isDead())
		return ApplyCode::UNKNOWN_ACTOR;
	ActorRecord record;
	if (!actorRegistry.lookup(actor->getObjectID(), record))
		return ApplyCode::UNKNOWN_ACTOR;
	if (actualTemplateCRC(actor) != record.templateCRC)
		return ApplyCode::WRONG_OBJECTIVE;
	if (!actorRegistry.observeDeath(record.actorID, record.ownerID, record.generation))
		return ApplyCode::UNKNOWN_ACTOR;
	ManagedReference<CreatureObject*> owner = findLiveOwner(record.ownerID);
	if (owner == nullptr)
		return ApplyCode::INVALID_STATE;
	ManagedReference<CreatureObject*> attackerPlayer = attacker != nullptr &&
			attacker->isCreatureObject() && attacker->asCreatureObject()->isPlayerCreature() ?
			attacker->asCreatureObject() : nullptr;
	if (attackerPlayer != nullptr && activeAdministrativeState(attackerPlayer))
		return poisonAttempt(owner, actor, record.actorID, record.generation);
	Locker playerLocker(owner, actor);
	PlayerObject* ghost = owner->getPlayerObject();
	if (ghost == nullptr)
		return ApplyCode::INVALID_STATE;
	Locker ghostLocker(ghost, owner);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != record.ownerID ||
			snapshot.generation != record.generation)
		return ApplyCode::INVALID_STATE;
	// A duplicate terminal callback can arrive after its cohort advanced. Do not
	// interpret that already-authorized, already-consumed death as an unarmed
	// death in the new phase. No credit is reissued, and unconsumed events retain
	// all existing owner, combat, template and administrative checks below.
	const uint64_t terminalMask = eventMask(deathEventFor(record));
	// Acquiring the owner lock may temporarily release the actor lock. Re-read
	// only terminal bookkeeping; retain the original phase for carry-forward deaths.
	ActorRecord terminalRecord;
	if (terminalMask != 0 && actorRegistry.lookup(record.actorID, terminalRecord) &&
			terminalRecord.ownerID == record.ownerID && terminalRecord.generation == record.generation &&
			terminalRecord.templateCRC == record.templateCRC && terminalRecord.deathAuthorized &&
			(terminalRecord.consumedEvents & terminalMask) != 0)
		return ApplyCode::DUPLICATE_EVENT;
	const bool nonCriticalFriendlyCasualty = record.role == Role::LOST_ALLY ||
			record.role == Role::SIEGE_ALLY;
	const bool persistentSiegePosition = record.role == Role::SIEGE_POSITION_1 ||
			record.role == Role::SIEGE_POSITION_2 || record.role == Role::SIEGE_POSITION_3;
	// A verified friendly casualty is terminal bookkeeping, not phase progress.
	// Replayed destruction notifications for that exact generation/template are
	// benign even after later phases have advanced; they must never re-arm credit
	// or invalidate the surviving attempt.
	if (nonCriticalFriendlyCasualty && record.deathAuthorized)
		return ApplyCode::UPDATED;
	// DEAD was already published while this callback waited for the owner lock.
	// Only an exact observed carry-forward actor from the immediately preceding
	// phase may finish that old-phase callback after the wave advanced.
	const bool pendingPriorPhaseDeath = record.deathObserved &&
			snapshot.currentTrial == record.trial &&
			(nonCriticalFriendlyCasualty || persistentSiegePosition) &&
			immediateEncounterSuccessor(record.trial, record.phase, snapshot.phase);
	bool phaseArmed = false;
	{
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		auto current = runtimeOwners.find(record.ownerID);
		phaseArmed = current != runtimeOwners.end() && current->second.phaseArmed &&
				current->second.generation == record.generation &&
				current->second.trial == record.trial && current->second.phase == record.phase;
	}
	if (!phaseArmed && !pendingPriorPhaseDeath) {
		if (!invalidateAttempt(snapshot, record.ownerID, record.generation,
				FailureReason::SPAWN_FAILED))
			return ApplyCode::INVALID_STATE;
		writeLocked(ghost, snapshot);
		publishRuntimeState(snapshot);
		return ApplyCode::ATTEMPT_FAILED;
	}
	if (!isCombatAction && !authorizesCurrentDamageOverTime(actor, attacker)) {
		if (!invalidateAttempt(snapshot, record.ownerID,
				record.generation, FailureReason::INVALID_EVENT))
			return ApplyCode::INVALID_STATE;
		writeLocked(ghost, snapshot);
		publishRuntimeState(snapshot);
		return ApplyCode::ATTEMPT_FAILED;
	}
	bool authorizedDestroyer = attackerPlayer != nullptr &&
			attackerPlayer->getObjectID() == record.ownerID;
	bool ownerParticipatedInPhase = false;
	{
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		auto current = runtimeOwners.find(record.ownerID);
		ownerParticipatedInPhase = current != runtimeOwners.end() &&
				current->second.generation == record.generation &&
				current->second.trial == record.trial &&
				current->second.phase == snapshot.phase &&
				current->second.phaseArmed && current->second.ownerParticipated;
	}
	ActorRecord registeredAttacker;
	const bool hasRegisteredAttacker = attacker != nullptr &&
			actorRegistry.lookup(attacker->getObjectID(), registeredAttacker);
	const bool exactSameAttemptAttacker = hasRegisteredAttacker &&
			registeredAttacker.ownerID == record.ownerID &&
			registeredAttacker.generation == record.generation &&
			registeredAttacker.trial == record.trial &&
			registeredAttacker.phase == (pendingPriorPhaseDeath ? record.phase : snapshot.phase) &&
			actualTemplateCRC(attacker) == registeredAttacker.templateCRC;
	const bool phaseAssistanceAllowed = ownerParticipatedInPhase &&
			(record.role == Role::WAVE_OBJECTIVE ||
			 record.role == Role::SIEGE_COMMANDER_GUARD);
	if (!authorizedDestroyer && record.team == Team::HOSTILE &&
			exactSameAttemptAttacker && registeredAttacker.team == Team::FRIENDLY &&
			(ownerContributedDamage(actor, record.ownerID) || phaseAssistanceAllowed))
		authorizedDestroyer = true;
	if (!authorizedDestroyer && (record.role == Role::SIEGE_POSITION_1 ||
			record.role == Role::SIEGE_POSITION_2 || record.role == Role::SIEGE_POSITION_3) &&
			exactSameAttemptAttacker && registeredAttacker.team == Team::HOSTILE)
		authorizedDestroyer = true;
	const bool nonCriticalCommanderGuard = record.role == Role::SIEGE_COMMANDER_GUARD;
	if (!authorizedDestroyer && nonCriticalFriendlyCasualty &&
			exactSameAttemptAttacker && registeredAttacker.team == Team::HOSTILE)
		authorizedDestroyer = true;
	if (!authorizedDestroyer) {
		if (!invalidateAttempt(snapshot, record.ownerID,
				record.generation, FailureReason::INVALID_EVENT))
			return ApplyCode::INVALID_STATE;
		writeLocked(ghost, snapshot);
		publishRuntimeState(snapshot);
		return ApplyCode::ATTEMPT_FAILED;
	}
	if (!actorRegistry.authorizeObservedDeath(record.actorID,
			record.ownerID, record.generation))
		return ApplyCode::INVALID_STATE;
	if (nonCriticalFriendlyCasualty || nonCriticalCommanderGuard)
		return ApplyCode::UPDATED;
	const EventType eventType = deathEventFor(record);
	if (eventMask(eventType) == 0 || (record.allowedEvents & eventMask(eventType)) == 0)
		return ApplyCode::WRONG_OBJECTIVE;
	const uint8_t lostOutcomeBranch = snapshot.currentTrial == Trial::LOST_JEDI ?
			snapshot.lostBranch : 0;
	const bool lostAllySurvived = lostOutcomeBranch == 2 &&
			actorRegistry.lostAllySurvived(record.ownerID, record.generation);
	const ApplyCode result = applyRegisteredEvent(snapshot, actorRegistry,
			Event{eventType, actor->getObjectID(), record.ownerID, record.generation, 0});
	if (result == ApplyCode::ADVANCED || result == ApplyCode::UPDATED ||
			result == ApplyCode::TRIAL_COMPLETED || result == ApplyCode::AWAITING_SHRINE ||
			result == ApplyCode::ADMIN_INVALIDATED || result == ApplyCode::ATTEMPT_FAILED)
		writeLocked(ghost, snapshot);
	if (result == ApplyCode::ADVANCED || result == ApplyCode::UPDATED ||
			result == ApplyCode::TRIAL_COMPLETED || result == ApplyCode::AWAITING_SHRINE ||
			result == ApplyCode::ADMIN_INVALIDATED || result == ApplyCode::ATTEMPT_FAILED)
		publishRuntimeState(snapshot);
	if (result == ApplyCode::ADVANCED && record.trial == Trial::LOST_JEDI &&
			record.phase == Phase::LOST_BRANCH) {
		owner->sendSystemMessage(snapshot.lostBranch == 1 ?
				"@custom_knight_frs:trial_lost_branch_force" :
				snapshot.lostBranch == 2 ?
				"@custom_knight_frs:trial_lost_branch_reason" :
				"@custom_knight_frs:trial_lost_branch_mastery");
	}
	if (result == ApplyCode::TRIAL_COMPLETED && record.trial == Trial::LOST_JEDI &&
			record.role == Role::LOST_GUARDIAN) {
		owner->sendSystemMessage(lostOutcomeBranch == 1 ?
				"@custom_knight_frs:trial_lost_complete_force" :
				lostOutcomeBranch == 2 && lostAllySurvived ?
				"@custom_knight_frs:trial_lost_complete_reason_survived" :
				lostOutcomeBranch == 2 ?
				"@custom_knight_frs:trial_lost_complete_reason_fell" :
				"@custom_knight_frs:trial_lost_complete_mastery");
	}
	if (record.trial == Trial::SIEGE && record.role == Role::WAVE_OBJECTIVE &&
			record.phase == Phase::SIEGE_BREACH && result == ApplyCode::ADVANCED)
		owner->sendSystemMessage("@custom_knight_frs:trial_siege_breach_contained");
	if (record.trial == Trial::SIEGE &&
			(record.role == Role::SIEGE_POSITION_1 || record.role == Role::SIEGE_POSITION_2 ||
			 record.role == Role::SIEGE_POSITION_3)) {
		if (result == ApplyCode::ATTEMPT_FAILED)
			owner->sendSystemMessage("@custom_knight_frs:trial_siege_failed");
		else if (result == ApplyCode::UPDATED) {
			const uint8_t mask = snapshot.siegePositionMask;
			const int remaining = ((mask & 1) != 0 ? 1 : 0) +
					((mask & 2) != 0 ? 1 : 0) + ((mask & 4) != 0 ? 1 : 0);
			StringIdChatParameter message("@custom_knight_frs:trial_siege_position_fallen");
			message.setDI(remaining);
			owner->sendSystemMessage(message);
		}
	}
	return result;
}

bool Manager::observeActorDeathIntent(AiAgent* actor) {
	if (actor == nullptr)
		return false;
	ActorRecord record;
	if (!actorRegistry.lookup(actor->getObjectID(), record) ||
			actualTemplateCRC(actor) != record.templateCRC)
		return false;
	return actorRegistry.observeDeath(record.actorID, record.ownerID, record.generation);
}

void Manager::recordOwnerCombatDamage(AiAgent* actor, TangibleObject* attacker,
		int64_t actualDamage) {
	if (actor == nullptr || attacker == nullptr || actualDamage <= 0 ||
			!attacker->isCreatureObject())
		return;
	CreatureObject* player = attacker->asCreatureObject();
	if (player == nullptr || !player->isPlayerCreature() ||
			activeAdministrativeState(player))
		return;
	ActorRecord record;
	if (!actorRegistry.lookup(actor->getObjectID(), record) ||
			record.team != Team::HOSTILE || record.ownerID != player->getObjectID() ||
			actualTemplateCRC(actor) != record.templateCRC)
		return;
	std::lock_guard<std::mutex> ownerGuard(ownerMutex);
	auto current = runtimeOwners.find(record.ownerID);
	if (current == runtimeOwners.end() || !current->second.phaseArmed ||
			current->second.generation != record.generation ||
			current->second.trial != record.trial ||
			current->second.phase != record.phase)
		return;
	current->second.ownerParticipated = true;
}

ApplyCode Manager::notifyActorHealthThreshold(AiAgent* actor) {
	if (actor == nullptr || actor->isDead() || actor->isIncapacitated())
		return ApplyCode::UNKNOWN_ACTOR;
	Locker actorLocker(actor);
	ActorRecord record;
	if (!actorRegistry.lookup(actor->getObjectID(), record) ||
			actualTemplateCRC(actor) != record.templateCRC)
		return ApplyCode::UNKNOWN_ACTOR;
	const int maximum = actor->getMaxHAM(CreatureAttribute::HEALTH);
	const int current = actor->getHAM(CreatureAttribute::HEALTH);
	if (maximum <= 0 || current <= 0)
		return ApplyCode::UPDATED;
	if (record.role == Role::ASCENSION_GUARDIAN_3) {
		if (current > maximum / 3)
			return ApplyCode::UPDATED;
		ManagedReference<CreatureObject*> owner = findLiveOwner(record.ownerID);
		if (owner == nullptr)
			return ApplyCode::INVALID_STATE;
		Locker playerLocker(owner, actor);
		PlayerObject* ghost = owner->getPlayerObject();
		if (ghost == nullptr)
			return ApplyCode::INVALID_STATE;
		Locker ghostLocker(ghost, owner);
		Snapshot snapshot;
		if (!readLocked(ghost, snapshot) || snapshot.ownerID != record.ownerID ||
				snapshot.generation != record.generation ||
				snapshot.currentTrial != Trial::ASCENSION ||
				snapshot.phase != Phase::ASCENSION_GUARDIANS)
			return ApplyCode::INVALID_STATE;
		const ApplyCode result = applyRegisteredEvent(snapshot, actorRegistry,
				Event{EventType::ASCENSION_RESOLVE_LOW_HEALTH, record.actorID,
					record.ownerID, record.generation, 0});
		if (result == ApplyCode::UPDATED) {
			actor->addSkillMod(SkillModManager::TEMPLATE,
					"private_pve_direct_damage_percent", 30, true);
			actor->selectSpecialAttack();
			owner->sendSystemMessage("@custom_knight_frs:trial_guardian_resolve_enraged");
		}
		return result;
	}
	if (record.role == Role::ASCENSION_REFLECTION) {
		if (current > maximum / 2)
			return ApplyCode::UPDATED;
		ManagedReference<CreatureObject*> owner = findLiveOwner(record.ownerID);
		if (owner == nullptr)
			return ApplyCode::INVALID_STATE;
		Locker playerLocker(owner, actor);
		PlayerObject* ghost = owner->getPlayerObject();
		if (ghost == nullptr)
			return ApplyCode::INVALID_STATE;
		Locker ghostLocker(ghost, owner);
		Snapshot snapshot;
		if (!readLocked(ghost, snapshot) || snapshot.ownerID != record.ownerID ||
				snapshot.generation != record.generation ||
				snapshot.currentTrial != Trial::ASCENSION ||
				snapshot.phase != Phase::ASCENSION_REFLECTION)
			return ApplyCode::INVALID_STATE;
		const ApplyCode result = applyRegisteredEvent(snapshot, actorRegistry,
				Event{EventType::ASCENSION_REFLECTION_HEAL, record.actorID,
					record.ownerID, record.generation, 0});
		if (result == ApplyCode::UPDATED) {
			const int missing = maximum - current;
			const int amount = Math::min(missing, Math::max(1, maximum / 5));
			if (amount > 0)
				actor->healDamage(actor, CreatureAttribute::HEALTH, amount, true, false);
			actor->selectSpecialAttack();
			owner->sendSystemMessage("@custom_knight_frs:trial_reflection_heals");
		}
		return result;
	}
	if (record.role != Role::BLADE_BATTLEMASTER)
		return ApplyCode::UNKNOWN_ACTOR;
	if (current > maximum / 2)
		return ApplyCode::UPDATED;
	ManagedReference<CreatureObject*> owner = findLiveOwner(record.ownerID);
	if (owner == nullptr)
		return ApplyCode::INVALID_STATE;
	Locker playerLocker(owner, actor);
	PlayerObject* ghost = owner->getPlayerObject();
	if (ghost == nullptr)
		return ApplyCode::INVALID_STATE;
	Locker ghostLocker(ghost, owner);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != record.ownerID ||
			snapshot.generation != record.generation)
		return ApplyCode::INVALID_STATE;
	ApplyCode result = applyRegisteredEvent(snapshot, actorRegistry,
			Event{EventType::BLADE_HALF_HEALTH, record.actorID,
				record.ownerID, record.generation, 0});
	bool changed = result == ApplyCode::UPDATED;
	if (changed) {
		actor->addSkillMod(SkillModManager::TEMPLATE,
				"private_pve_direct_damage_percent", 20, true);
		actor->selectSpecialAttack();
		owner->sendSystemMessage("@custom_knight_frs:trial_battlemaster_half");
	}
	if (current <= maximum / 4) {
		const ApplyCode quarter = applyRegisteredEvent(snapshot, actorRegistry,
				Event{EventType::BLADE_QUARTER_HEALTH, record.actorID,
					record.ownerID, record.generation, 0});
		if (quarter == ApplyCode::UPDATED) {
			actor->addSkillMod(SkillModManager::TEMPLATE,
					"private_pve_direct_damage_percent", 20, true);
			actor->selectSpecialAttack();
			owner->sendSystemMessage("@custom_knight_frs:trial_battlemaster_quarter");
			changed = true;
			result = quarter;
		}
	}
	if (changed) {
		writeLocked(ghost, snapshot);
		publishRuntimeState(snapshot);
	}
	return result;
}

bool Manager::shouldSuppressTerminalPosturePublication(AiAgent* actor) {
	if (actor == nullptr)
		return false;
	Locker actorLocker(actor);
	ActorRecord record;
	if (!actorRegistry.lookup(actor->getObjectID(), record) ||
			record.trial != Trial::ASCENSION ||
			record.phase != Phase::ASCENSION_REFLECTION ||
			record.role != Role::ASCENSION_REFLECTION ||
			actualTemplateCRC(actor) != record.templateCRC)
		return false;
	std::lock_guard<std::mutex> ownerGuard(ownerMutex);
	auto current = runtimeOwners.find(record.ownerID);
	return current != runtimeOwners.end() && current->second.phaseArmed &&
			current->second.generation == record.generation &&
			current->second.trial == record.trial &&
			current->second.phase == record.phase && record.deathObserved;
}

bool Manager::usesTerminalDeathPresentation(AiAgent* actor) {
	if (actor == nullptr)
		return false;
	Locker actorLocker(actor);
	ActorRecord record;
	return actorRegistry.lookup(actor->getObjectID(), record) &&
			record.trial == Trial::ASCENSION &&
			record.phase == Phase::ASCENSION_REFLECTION &&
			record.role == Role::ASCENSION_REFLECTION &&
			record.deathObserved && record.deathAuthorized && actor->isDead() &&
			actualTemplateCRC(actor) == record.templateCRC;
}

uint8_t combatPresentationPosture(CreatureObject* creature) noexcept {
	if (creature == nullptr)
		return 0;
	const uint8_t actualPosture = creature->getPosture();
	if (actualPosture != CreaturePosture::DEAD || !creature->isAiAgent())
		return actualPosture;
	try {
		if (Manager::instance().usesTerminalDeathPresentation(creature->asAiAgent()))
			return CreaturePosture::UPRIGHT;
	} catch (...) {
		// Presentation policy must not interrupt ordinary combat packet creation.
	}
	return actualPosture;
}

ApplyCode Manager::notifyAdministrativeActorIntervention(SceneObject* actor) {
	if (actor == nullptr)
		return ApplyCode::UNKNOWN_ACTOR;
	Locker actorLocker(actor);
	ActorRecord record;
	if (!actorRegistry.lookup(actor->getObjectID(), record))
		return ApplyCode::UNKNOWN_ACTOR;
	if (actualTemplateCRC(actor) != record.templateCRC)
		return ApplyCode::WRONG_OBJECTIVE;
	ManagedReference<CreatureObject*> owner = findLiveOwner(record.ownerID);
	return owner == nullptr ? ApplyCode::INVALID_STATE :
			poisonAttempt(owner, actor, record.actorID, record.generation);
}

bool Manager::notifyAdminModeActivated(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() ||
			!activeAdministrativeState(player))
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.phase == Phase::NONE)
		return false;
	if (!invalidateAttempt(snapshot, snapshot.ownerID, snapshot.generation,
			FailureReason::ADMIN_INTERVENTION))
		return false;
	writeLocked(ghost, snapshot);
	publishRuntimeState(snapshot);
	return true;
}

bool Manager::notifyOwnerDefeated(CreatureObject* player, FailureReason reason) {
	if (player == nullptr || !player->isPlayerCreature() ||
			(reason != FailureReason::INCAPACITATED && reason != FailureReason::PLAYER_DIED))
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.phase == Phase::NONE)
		return false;
	if (!invalidateAttempt(snapshot, snapshot.ownerID, snapshot.generation, reason))
		return false;
	writeLocked(ghost, snapshot);
	publishRuntimeState(snapshot);
	return true;
}

bool Manager::notifyWorldFailure(CreatureObject* player, uint64_t generation,
		FailureReason reason) {
	if (player == nullptr || !player->isPlayerCreature() ||
			(reason != FailureReason::SPAWN_FAILED &&
			 reason != FailureReason::ABANDONED &&
			 reason != FailureReason::SERVER_RESTART))
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.generation != generation || snapshot.phase == Phase::NONE)
		return false;
	const Phase failedPhase = snapshot.phase;
	if (!invalidateAttempt(snapshot, snapshot.ownerID, generation, reason))
		return false;
	writeLocked(ghost, snapshot);
	publishRuntimeState(snapshot);
	try {
		Logger::console.error() << "Personal Jedi Trial world failure: owner=" << snapshot.ownerID
				<< " generation=" << generation << " trial=" << static_cast<int>(snapshot.currentTrial)
				<< " phase=" << static_cast<int>(failedPhase) << " reason=" << static_cast<int>(reason);
	} catch (...) {}
	return true;
}

bool Manager::completeWorldCleanup(CreatureObject* player, uint64_t generation) {
	if (player == nullptr || !player->isPlayerCreature())
		return false;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return false;
	Locker ghostLocker(ghost, player);
	Snapshot snapshot;
	if (!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID() ||
			snapshot.generation != generation ||
			!markCleanupComplete(snapshot, actorRegistry, snapshot.ownerID, generation))
		return false;
	writeLocked(ghost, snapshot);
	publishRuntimeState(snapshot);
	return true;
}

EncounterAccess Manager::evaluateAttack(TangibleObject* defender, TangibleObject* attacker) {
	if (defender == nullptr || attacker == nullptr)
		return EncounterAccess::NOT_REGISTERED;
	ActorRecord defenderRecord;
	ActorRecord attackerRecord;
	const bool registeredDefender = actorRegistry.lookup(defender->getObjectID(), defenderRecord);
	const bool registeredAttacker = actorRegistry.lookup(attacker->getObjectID(), attackerRecord);
	if (!registeredDefender && !registeredAttacker) {
		// Vlu trial ownership protects the trial actors, not players from PvP
		// or bounty hunters. Defer player-vs-player permission to the ordinary
		// combat rules; this does not itself authorize either player to attack.
		auto defenderCreature = defender->asCreatureObject();
		auto attackerCreature = attacker->asCreatureObject();
		if (defenderCreature != nullptr && attackerCreature != nullptr &&
				defenderCreature->isPlayerCreature() && attackerCreature->isPlayerCreature())
			return EncounterAccess::NOT_REGISTERED;
		bool activeOwnerParticipant = false;
		{
			std::lock_guard<std::mutex> ownerGuard(ownerMutex);
			for (TangibleObject* participant : {defender, attacker}) {
				if (!participant->isCreatureObject() ||
						!participant->asCreatureObject()->isPlayerCreature())
					continue;
				auto current = runtimeOwners.find(participant->getObjectID());
				if (current != runtimeOwners.end() &&
						isEncounterActivePhase(current->second.trial, current->second.phase)) {
					activeOwnerParticipant = true;
					break;
				}
			}
		}
		// Once an owner has activated a personal encounter, unregistered actors
		// cannot attack them and they cannot attack out of the encounter.
		if (activeOwnerParticipant)
			return EncounterAccess::DENY;
		if (isDedicatedPersonalActor(defender) || isDedicatedPersonalActor(attacker))
			return EncounterAccess::DENY;
		return EncounterAccess::NOT_REGISTERED;
	}
	if (defender->getZoneUnsafe() == nullptr || attacker->getZoneUnsafe() == nullptr ||
			defender->getZoneUnsafe() != attacker->getZoneUnsafe())
		return EncounterAccess::DENY;

	if ((registeredDefender && actualTemplateCRC(defender) != defenderRecord.templateCRC) ||
			(registeredAttacker && actualTemplateCRC(attacker) != attackerRecord.templateCRC))
		return EncounterAccess::DENY;
	const uint64_t ownerID = registeredDefender ? defenderRecord.ownerID : attackerRecord.ownerID;
	if (registeredDefender && registeredAttacker &&
			(defenderRecord.ownerID != attackerRecord.ownerID ||
			 defenderRecord.generation != attackerRecord.generation ||
			 defenderRecord.trial != attackerRecord.trial))
		return EncounterAccess::DENY;

	RuntimeOwnerState active;
	{
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		auto current = runtimeOwners.find(ownerID);
		if (current == runtimeOwners.end())
			return EncounterAccess::DENY;
		active = current->second;
	}
	if (!isEncounterActivePhase(active.trial, active.phase))
		return EncounterAccess::DENY;
	if (!active.phaseArmed)
		return EncounterAccess::DENY;
	// A short, server-owned deployment hold protects NPC objectives from queued
	// damage/DOTs while no next wave is exposed. It never protects the player.
	if (registeredDefender && defenderRecord.team == Team::FRIENDLY &&
			active.trial == Trial::SIEGE && Time().getMiliTime() < active.siegeDeploymentHoldUntil)
		return EncounterAccess::DENY;
	auto activeRecord = [&](const ActorRecord& record) {
		return record.ownerID == ownerID && record.generation == active.generation &&
				record.trial == active.trial && record.phase == active.phase;
	};
	if ((registeredDefender && !activeRecord(defenderRecord)) ||
			(registeredAttacker && !activeRecord(attackerRecord)))
		return EncounterAccess::DENY;
	if ((defender->isCreatureObject() &&
			(defender->asCreatureObject()->isDead() || defender->asCreatureObject()->isIncapacitated())) ||
			(attacker->isCreatureObject() &&
			 (attacker->asCreatureObject()->isDead() || attacker->asCreatureObject()->isIncapacitated())))
		return EncounterAccess::DENY;

	if (registeredDefender && registeredAttacker)
		return sameEncounterSide(defenderRecord.team, attackerRecord.team) ?
				EncounterAccess::DENY : EncounterAccess::ALLOW;
	if (registeredDefender) {
		const bool directOwner = attacker->isCreatureObject() &&
				attacker->asCreatureObject()->isPlayerCreature() &&
				attacker->getObjectID() == ownerID;
		if (!directOwner || defenderRecord.team != Team::HOSTILE)
			return EncounterAccess::DENY;
		return EncounterAccess::ALLOW;
	}
	const bool directOwner = defender->isCreatureObject() &&
			defender->asCreatureObject()->isPlayerCreature() && defender->getObjectID() == ownerID;
	return directOwner && attackerRecord.team == Team::HOSTILE ?
			EncounterAccess::ALLOW : EncounterAccess::DENY;
}

void Manager::holdSiegeDeployment(uint64_t ownerID, uint64_t generation, uint64_t until) {
	std::lock_guard<std::mutex> guard(ownerMutex);
	auto found = runtimeOwners.find(ownerID);
	if (found == runtimeOwners.end() || found->second.generation != generation ||
			found->second.trial != Trial::SIEGE) return;
	const uint64_t now = Time().getMiliTime();
	if (until == 0) found->second.siegeDeploymentHoldUntil = 0;
	else if (found->second.siegeDeploymentHoldUntil == 0 && until > now && until - now <= 10000)
		found->second.siegeDeploymentHoldUntil = until;
}

bool Manager::suppressesSiegeFire(CreatureObject* attacker) {
	if (attacker == nullptr) return false;
	ActorRecord record;
	// Source-scoped, not player fire immunity. Covers every Siege enemy's
	// command/weapon DOT against either the owner or NPC defenders, including
	// future attacks, while leaving direct damage and other encounters intact.
	return actorRegistry.lookup(attacker->getObjectID(), record) &&
			record.trial == Trial::SIEGE && record.team == Team::HOSTILE &&
			actualTemplateCRC(attacker) == record.templateCRC;
}

bool Manager::permitsSiegeForceSupport(CreatureObject* target, CreatureObject* supporter) {
	if (target == nullptr || supporter == nullptr || !supporter->isPlayerCreature()) return false;
	ActorRecord record;
	if (!actorRegistry.lookup(target->getObjectID(), record) || record.trial != Trial::SIEGE ||
			record.ownerID != supporter->getObjectID() || record.team != Team::FRIENDLY ||
			(record.role != Role::SIEGE_POSITION_1 && record.role != Role::SIEGE_POSITION_2 &&
			 record.role != Role::SIEGE_POSITION_3 && record.role != Role::SIEGE_ALLY)) return false;
	return evaluateSupport(target, supporter) == EncounterAccess::ALLOW;
}

EncounterAccess Manager::evaluateSupport(CreatureObject* target, CreatureObject* supporter) {
	if (target == nullptr || supporter == nullptr)
		return EncounterAccess::NOT_REGISTERED;
	ActorRecord targetRecord;
	ActorRecord supporterRecord;
	const bool registeredTarget = actorRegistry.lookup(target->getObjectID(), targetRecord);
	const bool registeredSupporter = actorRegistry.lookup(supporter->getObjectID(), supporterRecord);
	if (!registeredTarget && !registeredSupporter) {
		bool targetIsActiveOwner = false;
		bool supporterIsActiveOwner = false;
		{
			std::lock_guard<std::mutex> ownerGuard(ownerMutex);
			auto targetOwner = runtimeOwners.find(target->getObjectID());
			targetIsActiveOwner = target->isPlayerCreature() && targetOwner != runtimeOwners.end() &&
					isEncounterActivePhase(targetOwner->second.trial, targetOwner->second.phase);
			auto supporterOwner = runtimeOwners.find(supporter->getObjectID());
			supporterIsActiveOwner = supporter->isPlayerCreature() &&
					supporterOwner != runtimeOwners.end() &&
					isEncounterActivePhase(supporterOwner->second.trial, supporterOwner->second.phase);
		}
		if (targetIsActiveOwner || supporterIsActiveOwner) {
			if (target != supporter || !targetIsActiveOwner || !supporterIsActiveOwner ||
					target->getZoneUnsafe() == nullptr || target->getZoneUnsafe() != supporter->getZoneUnsafe() ||
					target->isDead() || target->isIncapacitated())
				return EncounterAccess::DENY;
			return EncounterAccess::ALLOW;
		}
		if (isDedicatedPersonalActor(target) || isDedicatedPersonalActor(supporter))
			return EncounterAccess::DENY;
		return EncounterAccess::NOT_REGISTERED;
	}
	if (target->getZoneUnsafe() == nullptr || supporter->getZoneUnsafe() == nullptr ||
			target->getZoneUnsafe() != supporter->getZoneUnsafe() || target->isDead() ||
			target->isIncapacitated() || supporter->isDead() || supporter->isIncapacitated())
		return EncounterAccess::DENY;
	if ((registeredTarget && actualTemplateCRC(target) != targetRecord.templateCRC) ||
			(registeredSupporter && actualTemplateCRC(supporter) != supporterRecord.templateCRC))
		return EncounterAccess::DENY;
	const uint64_t ownerID = registeredTarget ? targetRecord.ownerID : supporterRecord.ownerID;
	if (registeredTarget && registeredSupporter &&
			(targetRecord.ownerID != supporterRecord.ownerID ||
			 targetRecord.generation != supporterRecord.generation ||
			 targetRecord.trial != supporterRecord.trial))
		return EncounterAccess::DENY;
	RuntimeOwnerState active;
	{
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		auto current = runtimeOwners.find(ownerID);
		if (current == runtimeOwners.end())
			return EncounterAccess::DENY;
		active = current->second;
	}
	if (!isEncounterActivePhase(active.trial, active.phase))
		return EncounterAccess::DENY;
	if (!active.phaseArmed)
		return EncounterAccess::DENY;
	auto activeRecord = [&](const ActorRecord& record) {
		return record.ownerID == ownerID && record.generation == active.generation &&
				record.trial == active.trial && record.phase == active.phase;
	};
	if ((registeredTarget && !activeRecord(targetRecord)) ||
			(registeredSupporter && !activeRecord(supporterRecord)))
		return EncounterAccess::DENY;
	if (registeredTarget && registeredSupporter)
		return sameEncounterSide(targetRecord.team, supporterRecord.team) ?
				EncounterAccess::ALLOW : EncounterAccess::DENY;
	if (registeredTarget) {
		const bool directOwner = supporter->isPlayerCreature() && supporter->getObjectID() == ownerID;
		return directOwner && targetRecord.team != Team::HOSTILE ?
				EncounterAccess::ALLOW : EncounterAccess::DENY;
	}
	const bool directOwner = target->isPlayerCreature() && target->getObjectID() == ownerID;
	return directOwner && supporterRecord.team != Team::HOSTILE ?
			EncounterAccess::ALLOW : EncounterAccess::DENY;
}

bool Manager::isOffensiveForceDamageCommand(
		const server::zone::objects::creature::commands::QueueCommand* command) {
	const auto* combat = dynamic_cast<const CombatQueueCommand*>(command);
	if (combat == nullptr || !combat->isForceAttack())
		return false;
	const bool directDamage = combat->getPoolsToDamage() != CombatManager::NONE &&
			combat->getDamageMultiplier() > 0 &&
			(combat->getMinDamage() > 0 || combat->getMaxDamage() > 0);
	const Vector<DotEffect>* dots = combat->getDotEffects();
	bool dotDamage = false;
	if (dots != nullptr)
		for (int i = 0; i < dots->size(); ++i)
			if (damagingDot(dots->get(i))) {
				dotDamage = true;
				break;
			}
	return directDamage || dotDamage;
}


bool Manager::blocksBladeCommand(CreatureObject* player,
		const server::zone::objects::creature::commands::QueueCommand* command) {
	if (player == nullptr || !player->isPlayerCreature() ||
			!isOffensiveForceDamageCommand(command))
		return false;
	std::lock_guard<std::mutex> ownerGuard(ownerMutex);
	auto current = runtimeOwners.find(player->getObjectID());
	return current != runtimeOwners.end() &&
			current->second.trial == Trial::BLADE &&
			isEncounterActivePhase(current->second.trial, current->second.phase);
}

FinalTransitionCode Manager::prepareFinalTransition(CreatureObject* player,
		SceneObject* shrine, std::string& opaqueConfirmation) {
	opaqueConfirmation.clear();
	if (!configuredEnabled())
		return FinalTransitionCode::DISABLED;
	if (player == nullptr || !player->isPlayerCreature() || shrine == nullptr ||
			shrine->getObjectID() == 0)
		return FinalTransitionCode::INVALID_PLAYER;
	Snapshot existingSnapshot;
	if (!readSnapshot(player, existingSnapshot) || existingSnapshot.completedPrefix != 5 ||
			existingSnapshot.phase != Phase::NONE)
		return FinalTransitionCode::INELIGIBLE;
	if (existingSnapshot.completedPrefix == 5 &&
			existingSnapshot.phase == Phase::NONE &&
			(existingSnapshot.finalState == FinalState::BEGUN ||
			 existingSnapshot.finalState == FinalState::DONE))
		return recoverFinalTransition(player);
	if (existingSnapshot.finalState != FinalState::AWAITING_SHRINE)
		return FinalTransitionCode::CORRUPT_STATE;
	Alignment alignment;
	if (!eligibleAlignment(player, alignment))
		return FinalTransitionCode::INELIGIBLE;
	if (!EarnedFrsState::ensureMigrated(player, false))
		return FinalTransitionCode::CORRUPT_STATE;

	Locker playerLocker(player);
	Locker shrineLocker(shrine, player);
	PlayerObject* ghost = player->getPlayerObject();
	if (ghost == nullptr)
		return FinalTransitionCode::INVALID_PLAYER;
	Locker ghostLocker(ghost, player);
	Alignment lockedAlignment;
	Snapshot snapshot;
	if (!validFinalShrineLocked(player, shrine) ||
			!eligibleAlignment(player, lockedAlignment) || lockedAlignment != alignment ||
			!readLocked(ghost, snapshot) || snapshot.ownerID != player->getObjectID())
		return FinalTransitionCode::INELIGIBLE;
	if (snapshot.completedPrefix != 5 || snapshot.phase != Phase::NONE)
		return FinalTransitionCode::INELIGIBLE;
	if (snapshot.finalState == FinalState::BEGUN || snapshot.finalState == FinalState::DONE)
		return FinalTransitionCode::PROJECTION_PENDING;
	if (snapshot.finalState != FinalState::AWAITING_SHRINE ||
			snapshot.alignment != alignment || snapshot.generation == 0)
		return FinalTransitionCode::CORRUPT_STATE;

	const uint64_t now = static_cast<uint64_t>(System::getMiliTime());
	if (now == 0 || now > ULLONG_MAX - 120000)
		return FinalTransitionCode::CORRUPT_STATE;
	const String stored = ghost->getScreenPlayData(dataNamespace(), shrineConfirmationKey());
	ShrineConfirmation existing;
	if (!stored.isEmpty()) {
		if (!decodeShrineConfirmation(stored, existing))
			return FinalTransitionCode::CORRUPT_STATE;
		if (existing.ownerID == snapshot.ownerID &&
				existing.generation == snapshot.generation &&
				existing.shrineID == shrine->getObjectID() &&
				existing.alignment == alignment && existing.deadline >= now) {
			opaqueConfirmation = stored.toCharArray();
			return FinalTransitionCode::READY;
		}
	}
	uint64_t floor = snapshot.generation;
	if (existing.nonce > floor)
		floor = existing.nonce;
	if (now > floor)
		floor = now;
	if (floor == ULLONG_MAX)
		return FinalTransitionCode::CORRUPT_STATE;
	const ShrineConfirmation confirmation{snapshot.ownerID, snapshot.generation,
			shrine->getObjectID(), alignment, floor + 1, now + 120000};
	const String encoded = encodeShrineConfirmation(confirmation);
	ghost->setScreenPlayData(dataNamespace(), shrineConfirmationKey(), encoded);
	if (ghost->getScreenPlayData(dataNamespace(), shrineConfirmationKey()) != encoded)
		return FinalTransitionCode::CORRUPT_STATE;
	opaqueConfirmation = encoded.toCharArray();
	return FinalTransitionCode::READY;
}

FinalTransitionCode Manager::recoverFinalTransition(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature())
		return FinalTransitionCode::INVALID_PLAYER;
	if (!isEnabledFor(player))
		return FinalTransitionCode::DISABLED;
	Snapshot before;
	if (!readSnapshot(player, before) || before.ownerID != player->getObjectID() ||
			before.completedPrefix != 5 || before.phase != Phase::NONE ||
			(before.finalState != FinalState::BEGUN && before.finalState != FinalState::DONE))
		return FinalTransitionCode::INELIGIBLE;
	const int council = before.alignment == Alignment::LIGHT ? 1 :
			(before.alignment == Alignment::DARK ? 2 : 0);
	if (council == 0 || before.generation == 0)
		return FinalTransitionCode::CORRUPT_STATE;
	if (before.finalState == FinalState::BEGUN) {
		const EarnedFrsState::CustomAdmissionResult admitted =
				EarnedFrsState::admitCustomKnight(
						player, before.generation, council, true);
		if (admitted.code != EarnedFrsState::CustomAdmissionCode::COMPLETE ||
				!EarnedFrsState::verifyCustomKnightAdmission(
						player, before.generation, council))
			return FinalTransitionCode::PROJECTION_PENDING;
		Locker playerLocker(player);
		PlayerObject* ghost = player->getPlayerObject();
		if (ghost == nullptr)
			return FinalTransitionCode::INVALID_PLAYER;
		Locker ghostLocker(ghost, player);
		Snapshot current;
		if (!readLocked(ghost, current) || current.ownerID != before.ownerID ||
				current.generation != before.generation || current.alignment != before.alignment ||
				!completeFinalTransition(current, before.ownerID,
						before.generation, before.alignment))
			return FinalTransitionCode::CORRUPT_STATE;
		writeLocked(ghost, current);
		Snapshot persisted;
		if (!readLocked(ghost, persisted) || persisted.finalState != FinalState::DONE ||
				persisted.ownerID != before.ownerID ||
				persisted.generation != before.generation)
			return FinalTransitionCode::PROJECTION_PENDING;
	}
	if (!EarnedFrsState::markCustomKnightTransitionDone(
			player, before.generation, council))
		return FinalTransitionCode::PROJECTION_PENDING;
	KnightRaids::WorldService::instance().recoverOwnerOnLogin(player);
	// Delivery is deliberately best-effort after DONE. Inventory/service failures
	// leave the durable E record pending and cannot roll back Knight admission.
	if (player->getZoneServer() != nullptr)
		ObjectManager::instance()->deliverPendingEarnedFrsRobe(player);
	return FinalTransitionCode::COMPLETE;
}

FinalTransitionCode Manager::confirmFinalTransition(CreatureObject* player,
		SceneObject* shrine, const std::string& opaqueConfirmation) {
	if (!configuredEnabled())
		return FinalTransitionCode::DISABLED;
	if (player == nullptr || !player->isPlayerCreature() || shrine == nullptr ||
			shrine->getObjectID() == 0 ||
			opaqueConfirmation.empty())
		return FinalTransitionCode::STALE_CONFIRMATION;
	{
		Locker playerLocker(player);
		Locker shrineLocker(shrine, player);
		PlayerObject* ghost = player->getPlayerObject();
		if (ghost == nullptr)
			return FinalTransitionCode::INVALID_PLAYER;
		Locker ghostLocker(ghost, player);
		const String stored = ghost->getScreenPlayData(
				dataNamespace(), shrineConfirmationKey());
		ShrineConfirmation confirmation;
		Snapshot snapshot;
		Alignment alignment;
		const uint64_t now = static_cast<uint64_t>(System::getMiliTime());
		if (!validFinalShrineLocked(player, shrine) || stored.isEmpty() ||
				stored != opaqueConfirmation.c_str() ||
				!decodeShrineConfirmation(stored, confirmation) ||
				!readLocked(ghost, snapshot) || !eligibleAlignment(player, alignment) ||
				confirmation.ownerID != player->getObjectID() ||
				confirmation.generation != snapshot.generation ||
				confirmation.shrineID != shrine->getObjectID() ||
				confirmation.alignment != alignment ||
				confirmation.deadline < now || snapshot.completedPrefix != 5 ||
				snapshot.finalState != FinalState::AWAITING_SHRINE ||
				!beginFinalTransition(snapshot, confirmation.ownerID,
						confirmation.generation, alignment))
			return FinalTransitionCode::STALE_CONFIRMATION;
		writeLocked(ghost, snapshot);
		Snapshot persisted;
		if (!readLocked(ghost, persisted) || persisted.finalState != FinalState::BEGUN ||
				persisted.generation != confirmation.generation)
			return FinalTransitionCode::CORRUPT_STATE;
		ghost->deleteScreenPlayData(dataNamespace(), shrineConfirmationKey());
	}
	return recoverFinalTransition(player);
}

LifecycleCode Manager::playerLoggedIn(CreatureObject* player) {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return LifecycleCode::NO_RECORD;
	Snapshot snapshot;
	bool invalidatedActiveAttempt = false;
	{
		Locker playerLocker(player);
		PlayerObject* ghost = player->getPlayerObject();
		if (ghost == nullptr)
			return LifecycleCode::NO_RECORD;
		Locker ghostLocker(ghost, player);
		const String encoded = ghost->getScreenPlayData(dataNamespace(), snapshotKey());
		if (encoded.isEmpty())
			return LifecycleCode::NO_RECORD;
		if (!decode(encoded.toCharArray(), snapshot) ||
				snapshot.ownerID != player->getObjectID())
			return LifecycleCode::CORRUPT_STATE;
		if (snapshot.phase != Phase::NONE) {
			invalidatedActiveAttempt = true;
			if (!invalidateAttempt(snapshot, snapshot.ownerID, snapshot.generation,
					FailureReason::SERVER_RESTART))
				return LifecycleCode::CORRUPT_STATE;
			writeLocked(ghost, snapshot);
		}
	}
	{
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		liveOwners[player->getObjectID()] = player;
	}
	publishRuntimeState(snapshot);
	if (invalidatedActiveAttempt)
		return LifecycleCode::RECOVERY_PENDING;
	if (snapshot.completedPrefix == 5 &&
			(snapshot.finalState == FinalState::BEGUN || snapshot.finalState == FinalState::DONE)) {
		const FinalTransitionCode recovered = recoverFinalTransition(player);
		return recovered == FinalTransitionCode::COMPLETE ? LifecycleCode::UNCHANGED :
			(recovered == FinalTransitionCode::PROJECTION_PENDING ?
			 LifecycleCode::RECOVERY_PENDING : LifecycleCode::CORRUPT_STATE);
	}
	return LifecycleCode::UNCHANGED;
}

LifecycleCode Manager::playerLoggedOut(CreatureObject* player) {
	if (player == nullptr || player->getPlayerObject() == nullptr)
		return LifecycleCode::NO_RECORD;
	Locker playerLocker(player);
	PlayerObject* ghost = player->getPlayerObject();
	Locker ghostLocker(ghost, player);
	const String encoded = ghost->getScreenPlayData(dataNamespace(), snapshotKey());
	if (encoded.isEmpty())
		return LifecycleCode::NO_RECORD;
	Snapshot snapshot;
	if (!decode(encoded.toCharArray(), snapshot) || snapshot.ownerID != player->getObjectID())
		return LifecycleCode::CORRUPT_STATE;
	if (snapshot.phase == Phase::NONE) {
		publishRuntimeState(snapshot);
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		liveOwners.erase(player->getObjectID());
		return LifecycleCode::UNCHANGED;
	}
	if (!invalidateAttempt(snapshot, snapshot.ownerID, snapshot.generation, FailureReason::LOGOUT))
		return LifecycleCode::CORRUPT_STATE;
	writeLocked(ghost, snapshot);
	publishRuntimeState(snapshot);
	{
		std::lock_guard<std::mutex> ownerGuard(ownerMutex);
		liveOwners.erase(player->getObjectID());
	}
	return LifecycleCode::RECOVERY_PENDING;
}

} // namespace PersonalJediTrials
