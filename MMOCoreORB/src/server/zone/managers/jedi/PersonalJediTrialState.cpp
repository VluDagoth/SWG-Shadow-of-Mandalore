#include "PersonalJediTrialState.h"

#include <climits>
#include <sstream>
#include <vector>

namespace PersonalJediTrialState {
namespace {

std::mutex stateMutationMutex;

bool parseUnsigned(const std::string& value, uint64_t maximum, uint64_t& result) {
	if (value.empty())
		return false;
	uint64_t parsed = 0;
	for (char character : value) {
		if (character < '0' || character > '9')
			return false;
		const uint64_t digit = static_cast<uint64_t>(character - '0');
		if (digit > maximum)
			return false;
		if (parsed > (maximum - digit) / 10)
			return false;
		parsed = parsed * 10 + digit;
	}
	if (value.size() > 1 && value[0] == '0')
		return false;
	result = parsed;
	return true;
}

Trial expectedTrial(uint8_t prefix) {
	return prefix < 5 ? static_cast<Trial>(prefix + 1) : Trial::ASCENSION;
}

bool phaseBelongs(Trial trial, Phase phase) {
	const int value = static_cast<int>(phase);
	switch (trial) {
	case Trial::BLADE: return value >= static_cast<int>(Phase::BLADE_APPROACH) && value <= static_cast<int>(Phase::BLADE_BATTLEMASTER);
	case Trial::HUNTER: return value >= static_cast<int>(Phase::HUNTER_APPROACH) && value <= static_cast<int>(Phase::HUNTER_ELITE);
	case Trial::LOST_JEDI: return value >= static_cast<int>(Phase::LOST_SEARCH) && value <= static_cast<int>(Phase::LOST_GUARDIAN);
	case Trial::SIEGE: return value >= static_cast<int>(Phase::SIEGE_DEPLOYMENT) && value <= static_cast<int>(Phase::SIEGE_COMMANDER);
	case Trial::ASCENSION: return value >= static_cast<int>(Phase::ASCENSION_APPROACH) && value <= static_cast<int>(Phase::ASCENSION_REFLECTION);
	default: return false;
	}
}

Phase initialPhase(Trial trial) {
	switch (trial) {
	case Trial::BLADE: return Phase::BLADE_APPROACH;
	case Trial::HUNTER: return Phase::HUNTER_APPROACH;
	case Trial::LOST_JEDI: return Phase::LOST_SEARCH;
	case Trial::SIEGE: return Phase::SIEGE_DEPLOYMENT;
	case Trial::ASCENSION: return Phase::ASCENSION_APPROACH;
	default: return Phase::NONE;
	}
}

bool objectiveMatches(Role role, EventType event) {
	switch (event) {
	case EventType::BLADE_HALF_HEALTH:
	case EventType::BLADE_QUARTER_HEALTH:
	case EventType::BLADE_BOSS_DIED: return role == Role::BLADE_BATTLEMASTER;
	case EventType::HUNTER_ELITE_DIED: return role == Role::HUNTER_ELITE;
	case EventType::LOST_GUARDIAN_DIED: return role == Role::LOST_GUARDIAN;
	case EventType::SIEGE_POSITION_LOST: return role == Role::SIEGE_POSITION_1 || role == Role::SIEGE_POSITION_2 || role == Role::SIEGE_POSITION_3;
	case EventType::SIEGE_COMMANDER_DIED: return role == Role::SIEGE_COMMANDER;
	case EventType::ASCENSION_GUARDIAN_DIED: return role == Role::ASCENSION_GUARDIAN_1 || role == Role::ASCENSION_GUARDIAN_2 || role == Role::ASCENSION_GUARDIAN_3;
	case EventType::ASCENSION_RESOLVE_LOW_HEALTH: return role == Role::ASCENSION_GUARDIAN_3;
	case EventType::ASCENSION_ARTIFACT_USED: return role == Role::ASCENSION_ARTIFACT;
	case EventType::ASCENSION_REFLECTION_DIED:
	case EventType::ASCENSION_REFLECTION_HEAL: return role == Role::ASCENSION_REFLECTION;
	default: return role == Role::PHASE_TRIGGER || role == Role::WAVE_OBJECTIVE;
	}
}

uint64_t permittedEvents(Trial trial, Phase phase, Role role) {
	switch (trial) {
	case Trial::BLADE:
		switch (phase) {
		case Phase::BLADE_APPROACH: return role == Role::PHASE_TRIGGER ? eventMask(EventType::BLADE_APPROACH_REACHED) : 0;
		case Phase::BLADE_TECHNIQUE: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::BLADE_TECHNIQUE_OBJECTIVE) : 0;
		case Phase::BLADE_CONTROL: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::BLADE_CONTROL_OBJECTIVE) : 0;
		case Phase::BLADE_ENDURANCE: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::BLADE_ENDURANCE_OBJECTIVE) : 0;
		case Phase::BLADE_BATTLEMASTER: return role == Role::BLADE_BATTLEMASTER ?
				eventMask(EventType::BLADE_HALF_HEALTH) | eventMask(EventType::BLADE_QUARTER_HEALTH) |
				eventMask(EventType::BLADE_BOSS_DIED) : 0;
		default: return 0;
		}
	case Trial::HUNTER:
		switch (phase) {
		case Phase::HUNTER_APPROACH: return role == Role::PHASE_TRIGGER ? eventMask(EventType::HUNTER_APPROACH_REACHED) : 0;
		case Phase::HUNTER_WARNING: return role == Role::PHASE_TRIGGER ? eventMask(EventType::HUNTER_WARNING_FINISHED) : 0;
		case Phase::HUNTER_MIXED: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::HUNTER_MIXED_OBJECTIVE) : 0;
		case Phase::HUNTER_DROIDS: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::HUNTER_DROIDS_OBJECTIVE) : 0;
		case Phase::HUNTER_HEAVY: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::HUNTER_HEAVY_OBJECTIVE) : 0;
		case Phase::HUNTER_PAUSE: return role == Role::PHASE_TRIGGER ? eventMask(EventType::HUNTER_PAUSE_FINISHED) : 0;
		case Phase::HUNTER_ELITE: return role == Role::HUNTER_ELITE ? eventMask(EventType::HUNTER_ELITE_DIED) : 0;
		default: return 0;
		}
	case Trial::LOST_JEDI:
		switch (phase) {
		case Phase::LOST_SEARCH: return role == Role::PHASE_TRIGGER ? eventMask(EventType::LOST_SEARCH_CLUE) : 0;
		case Phase::LOST_CAMP: return role == Role::PHASE_TRIGGER ? eventMask(EventType::LOST_CAMP_CLUE) : 0;
		case Phase::LOST_RUIN: return role == Role::PHASE_TRIGGER ? eventMask(EventType::LOST_RUIN_CLUE) : 0;
		case Phase::LOST_DIALOGUE: return role == Role::PHASE_TRIGGER ? eventMask(EventType::LOST_DIALOGUE_CHOICE) : 0;
		case Phase::LOST_BRANCH: return role == Role::WAVE_OBJECTIVE || role == Role::LOST_ALLY ?
				eventMask(EventType::LOST_BRANCH_RESOLVED) : 0;
		case Phase::LOST_GUARDIAN: return role == Role::LOST_GUARDIAN || role == Role::LOST_ALLY ?
				eventMask(EventType::LOST_GUARDIAN_DIED) : 0;
		default: return 0;
		}
	case Trial::SIEGE:
		if (role == Role::SIEGE_POSITION_1 || role == Role::SIEGE_POSITION_2 || role == Role::SIEGE_POSITION_3)
			return eventMask(EventType::SIEGE_POSITION_LOST);
		if (role == Role::SIEGE_ALLY) {
			switch (phase) {
			case Phase::SIEGE_ASSAULT: return eventMask(EventType::SIEGE_ASSAULT_OBJECTIVE);
			case Phase::SIEGE_HEAVY: return eventMask(EventType::SIEGE_HEAVY_OBJECTIVE);
			case Phase::SIEGE_BREACH: return eventMask(EventType::SIEGE_BREACH_OBJECTIVE);
			case Phase::SIEGE_COMMANDER: return eventMask(EventType::SIEGE_COMMANDER_DIED);
			default: return 0;
			}
		}
		if (role == Role::SIEGE_COMMANDER_GUARD)
			return phase == Phase::SIEGE_COMMANDER ?
					eventMask(EventType::SIEGE_COMMANDER_DIED) : 0;
		switch (phase) {
		case Phase::SIEGE_DEPLOYMENT: return role == Role::PHASE_TRIGGER ? eventMask(EventType::SIEGE_DEPLOYED) : 0;
		case Phase::SIEGE_ASSAULT: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::SIEGE_ASSAULT_OBJECTIVE) : 0;
		case Phase::SIEGE_HEAVY: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::SIEGE_HEAVY_OBJECTIVE) : 0;
		case Phase::SIEGE_BREACH: return role == Role::WAVE_OBJECTIVE ? eventMask(EventType::SIEGE_BREACH_OBJECTIVE) : 0;
		case Phase::SIEGE_COMMANDER: return role == Role::SIEGE_COMMANDER ? eventMask(EventType::SIEGE_COMMANDER_DIED) : 0;
		default: return 0;
		}
	case Trial::ASCENSION:
		switch (phase) {
		case Phase::ASCENSION_APPROACH: return role == Role::PHASE_TRIGGER ? eventMask(EventType::ASCENSION_APPROACH_REACHED) : 0;
		case Phase::ASCENSION_GUARDIANS:
			if (role == Role::ASCENSION_GUARDIAN_3)
				return eventMask(EventType::ASCENSION_GUARDIAN_DIED) |
						eventMask(EventType::ASCENSION_RESOLVE_LOW_HEALTH);
			return (role == Role::ASCENSION_GUARDIAN_1 ||
					role == Role::ASCENSION_GUARDIAN_2) ?
					eventMask(EventType::ASCENSION_GUARDIAN_DIED) : 0;
		case Phase::ASCENSION_CHAMBER: return role == Role::PHASE_TRIGGER ? eventMask(EventType::ASCENSION_CHAMBER_ENTERED) : 0;
		case Phase::ASCENSION_ARTIFACT: return role == Role::ASCENSION_ARTIFACT ? eventMask(EventType::ASCENSION_ARTIFACT_USED) : 0;
		case Phase::ASCENSION_REFLECTION: return role == Role::ASCENSION_REFLECTION ?
				(eventMask(EventType::ASCENSION_REFLECTION_DIED) |
				 eventMask(EventType::ASCENSION_REFLECTION_HEAL)) : 0;
		default: return 0;
		}
	default: return 0;
	}
}

bool eventAllowedInPhase(Trial trial, Phase phase, EventType event) {
	const uint64_t mask = eventMask(event);
	for (uint8_t value = static_cast<uint8_t>(Role::PHASE_TRIGGER);
			value <= static_cast<uint8_t>(Role::SIEGE_COMMANDER_GUARD); ++value) {
		if ((permittedEvents(trial, phase, static_cast<Role>(value)) & mask) != 0)
			return true;
	}
	return false;
}

void clearAttemptFields(Snapshot& snapshot) {
	snapshot.guardianMask = 0;
	snapshot.siegePositionMask = 0;
	snapshot.hunterProfile = 0;
	snapshot.lostBranch = 0;
	snapshot.bossActionMask = 0;
	snapshot.deadline = 0;
}

ApplyCode completeTrial(Snapshot& snapshot) {
	if (snapshot.completedPrefix + 1 != static_cast<uint8_t>(snapshot.currentTrial))
		return ApplyCode::INVALID_STATE;
	++snapshot.completedPrefix;
	clearAttemptFields(snapshot);
	snapshot.failure = FailureReason::NONE;
	snapshot.retry = RetryState::NONE;
	snapshot.adminIntervened = false;
	if (snapshot.completedPrefix == 5) {
		snapshot.phase = Phase::NONE;
		snapshot.finalState = FinalState::AWAITING_SHRINE;
		return ApplyCode::AWAITING_SHRINE;
	}
	snapshot.currentTrial = expectedTrial(snapshot.completedPrefix);
	snapshot.phase = Phase::NONE;
	return ApplyCode::TRIAL_COMPLETED;
}

bool invalidateUnlocked(Snapshot& snapshot, FailureReason reason) {
	if (!validate(snapshot) || snapshot.completedPrefix == 5 || snapshot.phase == Phase::NONE)
		return false;
	if (reason == FailureReason::NONE || reason > FailureReason::SERVER_RESTART)
		return false;
	Snapshot candidate = snapshot;
	candidate.phase = Phase::NONE;
	clearAttemptFields(candidate);
	candidate.adminIntervened = candidate.adminIntervened || reason == FailureReason::ADMIN_INTERVENTION;
	candidate.failure = candidate.adminIntervened ? FailureReason::ADMIN_INTERVENTION : reason;
	candidate.retry = RetryState::CLEANUP_PENDING;
	if (!validate(candidate))
		return false;
	snapshot = candidate;
	return true;
}

} // namespace

uint64_t eventMask(EventType eventType) {
	const uint8_t value = static_cast<uint8_t>(eventType);
	return value <= static_cast<uint8_t>(EventType::ASCENSION_REFLECTION_HEAL) ?
			(uint64_t(1) << value) : 0;
}

bool ActorRegistry::beginCohort(uint64_t cohortID, uint64_t ownerID, uint64_t generation,
		Trial trial, Phase phase, uint32_t expectedActors) {
	if (cohortID == 0 || ownerID == 0 || generation == 0 || expectedActors == 0 || expectedActors > 1024 ||
			trial == Trial::NONE || phase == Phase::NONE ||
			permittedEvents(trial, phase, Role::WAVE_OBJECTIVE) == 0)
		return false;
	CohortRecord cohort;
	cohort.cohortID = cohortID;
	cohort.ownerID = ownerID;
	cohort.generation = generation;
	cohort.trial = trial;
	cohort.phase = phase;
	cohort.expectedActors = expectedActors;
	std::lock_guard<std::mutex> guard(mutex);
	auto retired = retiredThroughGeneration.find(ownerID);
	if (retired != retiredThroughGeneration.end() && generation <= retired->second)
		return false;
	return cohorts.emplace(cohortID, cohort).second;
}

bool ActorRegistry::registerActor(const ActorRecord& record) {
	if (record.actorID == 0 || record.ownerID == 0 || record.generation == 0 ||
			record.trial == Trial::NONE || record.phase == Phase::NONE ||
			record.team < Team::OWNER || record.team > Team::OBJECTIVE ||
			record.role == Role::NONE || record.role > Role::SIEGE_COMMANDER_GUARD ||
			record.templateCRC == 0 || record.allowedEvents == 0 || record.consumedEvents != 0 ||
			record.adminIntervened || record.deathObserved || record.deathAuthorized ||
			(record.allowedEvents & ~permittedEvents(record.trial, record.phase, record.role)) != 0)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto retired = retiredThroughGeneration.find(record.ownerID);
	if (retired != retiredThroughGeneration.end() && record.generation <= retired->second)
		return false;
	if (actors.find(record.actorID) != actors.end())
		return false;
	if (record.role == Role::WAVE_OBJECTIVE) {
		auto cohort = cohorts.find(record.cohortID);
		if (record.cohortID == 0 || cohort == cohorts.end() || cohort->second.sealed ||
				cohort->second.ownerID != record.ownerID || cohort->second.generation != record.generation ||
				cohort->second.trial != record.trial || cohort->second.phase != record.phase ||
				cohort->second.actorIDs.size() >= cohort->second.expectedActors)
			return false;
		cohort->second.actorIDs.insert(record.actorID);
	} else if (record.cohortID != 0) {
		return false;
	}
	actors.emplace(record.actorID, record);
	return true;
}

bool ActorRegistry::sealCohort(uint64_t cohortID, uint64_t ownerID, uint64_t generation) {
	std::lock_guard<std::mutex> guard(mutex);
	auto cohort = cohorts.find(cohortID);
	if (cohort == cohorts.end() || cohort->second.ownerID != ownerID ||
			cohort->second.generation != generation || cohort->second.sealed ||
			cohort->second.actorIDs.size() != cohort->second.expectedActors)
		return false;
	cohort->second.sealed = true;
	return true;
}

bool ActorRegistry::advanceSiegePositions(uint64_t ownerID, uint64_t generation,
		Phase fromPhase, Phase toPhase, uint8_t survivingMask) {
	const bool validTransition =
			(fromPhase == Phase::SIEGE_ASSAULT && toPhase == Phase::SIEGE_HEAVY) ||
			(fromPhase == Phase::SIEGE_HEAVY && toPhase == Phase::SIEGE_BREACH) ||
			(fromPhase == Phase::SIEGE_BREACH && toPhase == Phase::SIEGE_COMMANDER);
	if (ownerID == 0 || generation == 0 || !validTransition || survivingMask == 0 ||
			(survivingMask & ~uint8_t(7)) != 0)
		return false;

	std::lock_guard<std::mutex> guard(mutex);
	ActorRecord* records[3] = {nullptr, nullptr, nullptr};
	for (auto& entry : actors) {
		ActorRecord& record = entry.second;
		if (record.ownerID != ownerID || record.generation != generation ||
				record.trial != Trial::SIEGE)
			continue;
		const int index = record.role == Role::SIEGE_POSITION_1 ? 0 :
				record.role == Role::SIEGE_POSITION_2 ? 1 :
				record.role == Role::SIEGE_POSITION_3 ? 2 : -1;
		if (index < 0)
			continue;
		if (records[index] != nullptr)
			return false;
		records[index] = &record;
	}
	for (int index = 0; index < 3; ++index) {
		ActorRecord* record = records[index];
		if (record == nullptr || record->allowedEvents != eventMask(EventType::SIEGE_POSITION_LOST))
			return false;
		const uint8_t bit = uint8_t(1) << index;
		if ((survivingMask & bit) != 0) {
			if (record->phase != fromPhase ||
					(record->consumedEvents & eventMask(EventType::SIEGE_POSITION_LOST)) != 0)
				return false;
		} else if ((record->consumedEvents & eventMask(EventType::SIEGE_POSITION_LOST)) == 0) {
			return false;
		}
	}
	uint32_t alliedDefenders = 0;
	for (auto& entry : actors) {
		ActorRecord& record = entry.second;
		if (record.ownerID != ownerID || record.generation != generation ||
				record.trial != Trial::SIEGE || record.role != Role::SIEGE_ALLY)
			continue;
		const int recordPhase = static_cast<int>(record.phase);
		if (recordPhase < static_cast<int>(Phase::SIEGE_ASSAULT) ||
				recordPhase > static_cast<int>(fromPhase) ||
				record.allowedEvents != permittedEvents(Trial::SIEGE,
						record.phase, Role::SIEGE_ALLY))
			return false;
		if (!record.deathObserved) {
			if (record.deathAuthorized || record.phase != fromPhase ||
					record.consumedEvents != 0)
				return false;
		} else if (!record.deathAuthorized) {
			// An observed casualty may remain in the phase being advanced while its
			// owner-serialized callback drains. It may not survive unconsumed across
			// another phase boundary.
			if (record.phase != fromPhase || record.consumedEvents != 0)
				return false;
		} else if (record.consumedEvents != 0) {
			return false;
		}
		++alliedDefenders;
	}
	if (alliedDefenders != 6)
		return false;
	for (int index = 0; index < 3; ++index)
		if ((survivingMask & (uint8_t(1) << index)) != 0 &&
				!records[index]->deathObserved)
			records[index]->phase = toPhase;
	for (auto& entry : actors) {
		ActorRecord& record = entry.second;
		if (record.ownerID == ownerID && record.generation == generation &&
				record.trial == Trial::SIEGE && record.role == Role::SIEGE_ALLY &&
				!record.deathObserved) {
			record.phase = toPhase;
			record.allowedEvents = permittedEvents(Trial::SIEGE, toPhase, Role::SIEGE_ALLY);
		}
	}
	return true;
}

bool ActorRegistry::advanceLostAlly(uint64_t ownerID, uint64_t generation) {
	if (ownerID == 0 || generation == 0)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	ActorRecord* ally = nullptr;
	for (auto& entry : actors) {
		ActorRecord& record = entry.second;
		if (record.ownerID != ownerID || record.generation != generation ||
				record.trial != Trial::LOST_JEDI || record.role != Role::LOST_ALLY)
			continue;
		if (ally != nullptr || record.phase != Phase::LOST_BRANCH ||
				record.allowedEvents != eventMask(EventType::LOST_BRANCH_RESOLVED) ||
				record.consumedEvents != 0)
			return false;
		ally = &record;
	}
	if (ally == nullptr)
		return false;
	// A legitimate branch casualty remains tracked for cleanup but is not
	// re-authorized in the Guardian phase.
	if (!ally->deathObserved) {
		ally->phase = Phase::LOST_GUARDIAN;
		ally->allowedEvents = eventMask(EventType::LOST_GUARDIAN_DIED);
	}
	return true;
}

bool ActorRegistry::lostAllySurvived(uint64_t ownerID, uint64_t generation) const {
	if (ownerID == 0 || generation == 0)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	const ActorRecord* ally = nullptr;
	for (const auto& entry : actors) {
		const ActorRecord& record = entry.second;
		if (record.ownerID != ownerID || record.generation != generation ||
				record.trial != Trial::LOST_JEDI || record.role != Role::LOST_ALLY)
			continue;
		if (ally != nullptr)
			return false;
		ally = &record;
	}
	return ally != nullptr && !ally->deathObserved;
}

bool ActorRegistry::observeDeath(uint64_t actorID, uint64_t ownerID, uint64_t generation) {
	if (actorID == 0 || ownerID == 0 || generation == 0)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	if (found == actors.end() || found->second.ownerID != ownerID ||
			found->second.generation != generation)
		return false;
	found->second.deathObserved = true;
	return true;
}

bool ActorRegistry::authorizeObservedDeath(uint64_t actorID, uint64_t ownerID,
		uint64_t generation) {
	if (actorID == 0 || ownerID == 0 || generation == 0)
		return false;
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	if (found == actors.end() || found->second.ownerID != ownerID ||
			found->second.generation != generation || !found->second.deathObserved)
		return false;
	found->second.deathAuthorized = true;
	return true;
}

bool ActorRegistry::lookup(uint64_t actorID, ActorRecord& record) const {
	std::lock_guard<std::mutex> guard(mutex);
	auto found = actors.find(actorID);
	if (found == actors.end())
		return false;
	record = found->second;
	return true;
}

void ActorRegistry::invalidateOwner(uint64_t ownerID, uint64_t generation) {
	std::lock_guard<std::mutex> guard(mutex);
	for (auto iterator = actors.begin(); iterator != actors.end();) {
		if (iterator->second.ownerID == ownerID && iterator->second.generation == generation)
			iterator = actors.erase(iterator);
		else
			++iterator;
	}
	for (auto iterator = cohorts.begin(); iterator != cohorts.end();) {
		if (iterator->second.ownerID == ownerID && iterator->second.generation == generation)
			iterator = cohorts.erase(iterator);
		else
			++iterator;
	}
	auto retired = retiredThroughGeneration.find(ownerID);
	if (retired == retiredThroughGeneration.end() || retired->second < generation)
		retiredThroughGeneration[ownerID] = generation;
}

bool validate(const Snapshot& snapshot) {
	if (snapshot.version != 1 || snapshot.ownerID == 0 || snapshot.completedPrefix > 5 ||
			snapshot.currentTrial != expectedTrial(snapshot.completedPrefix) ||
			snapshot.alignment == Alignment::NONE || snapshot.alignment > Alignment::DARK ||
			snapshot.guardianMask > 7 || snapshot.siegePositionMask > 7 ||
			snapshot.hunterProfile > 3 || snapshot.lostBranch > 3 || snapshot.bossActionMask > 3 ||
			snapshot.failure > FailureReason::SERVER_RESTART || snapshot.retry > RetryState::BLOCKED ||
			snapshot.finalState > FinalState::DONE)
		return false;
	if (snapshot.completedPrefix == 5)
		return snapshot.generation != 0 && snapshot.phase == Phase::NONE &&
			(snapshot.finalState == FinalState::AWAITING_SHRINE ||
			 snapshot.finalState == FinalState::BEGUN || snapshot.finalState == FinalState::DONE) &&
			snapshot.guardianMask == 0 && snapshot.siegePositionMask == 0 &&
			snapshot.hunterProfile == 0 && snapshot.lostBranch == 0 && snapshot.bossActionMask == 0 &&
			snapshot.failure == FailureReason::NONE && snapshot.retry == RetryState::NONE && snapshot.deadline == 0 &&
			!snapshot.adminIntervened;
	if (snapshot.finalState != FinalState::NONE)
		return false;
	if (snapshot.phase == Phase::NONE) {
		const bool failureState = snapshot.failure != FailureReason::NONE &&
				(snapshot.retry == RetryState::READY || snapshot.retry == RetryState::CLEANUP_PENDING || snapshot.retry == RetryState::BLOCKED);
		return (snapshot.completedPrefix == 0 || snapshot.generation != 0) &&
				snapshot.guardianMask == 0 && snapshot.siegePositionMask == 0 &&
				snapshot.hunterProfile == 0 && snapshot.lostBranch == 0 && snapshot.bossActionMask == 0 &&
				snapshot.deadline == 0 && (snapshot.adminIntervened == (snapshot.failure == FailureReason::ADMIN_INTERVENTION)) &&
				(snapshot.failure == FailureReason::NONE || snapshot.generation != 0) &&
				((snapshot.failure == FailureReason::NONE && snapshot.retry == RetryState::NONE && !snapshot.adminIntervened) || failureState);
	}
	if (snapshot.generation == 0 || snapshot.deadline == 0 || snapshot.failure != FailureReason::NONE ||
			snapshot.retry != RetryState::NONE || !phaseBelongs(snapshot.currentTrial, snapshot.phase))
		return false;
	if (snapshot.currentTrial != Trial::SIEGE && snapshot.siegePositionMask != 0)
		return false;
	if (snapshot.currentTrial != Trial::ASCENSION && snapshot.guardianMask != 0)
		return false;
	if (snapshot.currentTrial != Trial::HUNTER && snapshot.hunterProfile != 0)
		return false;
	if (snapshot.currentTrial != Trial::LOST_JEDI && snapshot.lostBranch != 0)
		return false;
	if (snapshot.currentTrial != Trial::BLADE && snapshot.bossActionMask != 0)
		return false;
	if (snapshot.currentTrial == Trial::SIEGE && (snapshot.siegePositionMask == 0 || snapshot.siegePositionMask > 7))
		return false;
	if (snapshot.currentTrial == Trial::HUNTER) {
		if (snapshot.hunterProfile < 1 || snapshot.hunterProfile > 3)
			return false;
	}
	if (snapshot.currentTrial == Trial::LOST_JEDI) {
		const bool branchChosen = snapshot.phase == Phase::LOST_BRANCH || snapshot.phase == Phase::LOST_GUARDIAN;
		if ((branchChosen && snapshot.lostBranch == 0) || (!branchChosen && snapshot.lostBranch != 0))
			return false;
	}
	if (snapshot.currentTrial == Trial::ASCENSION) {
		if (snapshot.phase == Phase::ASCENSION_APPROACH && snapshot.guardianMask != 0)
			return false;
		if (snapshot.phase == Phase::ASCENSION_GUARDIANS && snapshot.guardianMask == 7)
			return false;
		if ((snapshot.phase == Phase::ASCENSION_CHAMBER || snapshot.phase == Phase::ASCENSION_ARTIFACT ||
				snapshot.phase == Phase::ASCENSION_REFLECTION) && snapshot.guardianMask != 7)
			return false;
	}
	if (snapshot.currentTrial == Trial::BLADE && snapshot.phase != Phase::BLADE_BATTLEMASTER && snapshot.bossActionMask != 0)
		return false;
	return true;
}

std::string encode(const Snapshot& snapshot) {
	if (!validate(snapshot))
		return std::string();
	std::ostringstream output;
	output << unsigned(snapshot.version) << ';' << snapshot.ownerID << ';' << unsigned(snapshot.completedPrefix) << ';'
			<< unsigned(snapshot.currentTrial) << ';' << unsigned(snapshot.phase) << ';'
			<< snapshot.generation << ';' << unsigned(snapshot.alignment) << ';'
			<< unsigned(snapshot.guardianMask) << ';' << unsigned(snapshot.siegePositionMask) << ';'
			<< unsigned(snapshot.hunterProfile) << ';' << unsigned(snapshot.lostBranch) << ';'
			<< unsigned(snapshot.bossActionMask) << ';' << unsigned(snapshot.failure) << ';'
			<< unsigned(snapshot.retry) << ';' << snapshot.deadline << ';'
			<< unsigned(snapshot.finalState) << ';' << unsigned(snapshot.adminIntervened);
	return output.str();
}

bool decode(const std::string& encoded, Snapshot& snapshot) {
	std::vector<std::string> fields;
	std::stringstream input(encoded);
	std::string field;
	while (std::getline(input, field, ';'))
		fields.push_back(field);
	if (fields.size() != 17 || (!encoded.empty() && encoded.back() == ';'))
		return false;
	uint64_t values[17];
	const uint64_t limits[17] = {1, ULLONG_MAX, 5, 5, static_cast<uint8_t>(Phase::ASCENSION_REFLECTION),
			ULLONG_MAX, 2, 7, 7, 3, 3, 3, static_cast<uint8_t>(FailureReason::SERVER_RESTART),
			3, ULLONG_MAX, 3, 1};
	for (int i = 0; i < 17; ++i)
		if (!parseUnsigned(fields[i], limits[i], values[i]))
			return false;
	Snapshot parsed;
	parsed.version = values[0]; parsed.ownerID = values[1]; parsed.completedPrefix = values[2];
	parsed.currentTrial = static_cast<Trial>(values[3]); parsed.phase = static_cast<Phase>(values[4]);
	parsed.generation = values[5]; parsed.alignment = static_cast<Alignment>(values[6]);
	parsed.guardianMask = values[7]; parsed.siegePositionMask = values[8];
	parsed.hunterProfile = values[9]; parsed.lostBranch = values[10]; parsed.bossActionMask = values[11];
	parsed.failure = static_cast<FailureReason>(values[12]); parsed.retry = static_cast<RetryState>(values[13]);
	parsed.deadline = values[14]; parsed.finalState = static_cast<FinalState>(values[15]);
	parsed.adminIntervened = values[16] != 0;
	if (!validate(parsed) || encode(parsed) != encoded)
		return false;
	snapshot = parsed;
	return true;
}

bool initialize(Snapshot& snapshot, uint64_t ownerID, Alignment alignment) {
	std::lock_guard<std::mutex> guard(stateMutationMutex);
	if (ownerID == 0 || (alignment != Alignment::LIGHT && alignment != Alignment::DARK))
		return false;
	Snapshot initial;
	initial.ownerID = ownerID;
	initial.alignment = alignment;
	snapshot = initial;
	return validate(snapshot);
}

bool beginAttempt(Snapshot& snapshot, uint64_t ownerID, Alignment alignment, uint64_t deadline,
		uint8_t trustedHunterProfile, std::string& opaqueGeneration) {
	std::lock_guard<std::mutex> guard(stateMutationMutex);
	if (!validate(snapshot) || snapshot.completedPrefix == 5 || snapshot.phase != Phase::NONE ||
			ownerID == 0 || snapshot.ownerID != ownerID || alignment == Alignment::NONE ||
			snapshot.alignment != alignment || snapshot.generation == ULLONG_MAX || deadline == 0 ||
			(snapshot.retry == RetryState::CLEANUP_PENDING || snapshot.retry == RetryState::BLOCKED) ||
			(snapshot.currentTrial == Trial::HUNTER ? (trustedHunterProfile < 1 || trustedHunterProfile > 3) : trustedHunterProfile != 0))
		return false;
	++snapshot.generation;
	snapshot.phase = initialPhase(snapshot.currentTrial);
	snapshot.guardianMask = 0; snapshot.siegePositionMask = snapshot.currentTrial == Trial::SIEGE ? 7 : 0;
	snapshot.hunterProfile = snapshot.currentTrial == Trial::HUNTER ? trustedHunterProfile : 0;
	snapshot.lostBranch = 0; snapshot.bossActionMask = 0;
	snapshot.failure = FailureReason::NONE; snapshot.retry = RetryState::NONE;
	snapshot.adminIntervened = false;
	snapshot.deadline = deadline;
	opaqueGeneration = std::to_string(snapshot.generation);
	return validate(snapshot);
}

bool beginFinalTransition(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, Alignment alignment) {
	std::lock_guard<std::mutex> guard(stateMutationMutex);
	if (!validate(snapshot) || snapshot.ownerID != ownerID || ownerID == 0 ||
			snapshot.generation != generation || generation == 0 ||
			snapshot.alignment != alignment || alignment == Alignment::NONE ||
			snapshot.completedPrefix != 5 || snapshot.phase != Phase::NONE)
		return false;
	if (snapshot.finalState == FinalState::BEGUN)
		return true;
	if (snapshot.finalState != FinalState::AWAITING_SHRINE)
		return false;
	snapshot.finalState = FinalState::BEGUN;
	return validate(snapshot);
}

bool completeFinalTransition(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, Alignment alignment) {
	std::lock_guard<std::mutex> guard(stateMutationMutex);
	if (!validate(snapshot) || snapshot.ownerID != ownerID || ownerID == 0 ||
			snapshot.generation != generation || generation == 0 ||
			snapshot.alignment != alignment || alignment == Alignment::NONE ||
			snapshot.completedPrefix != 5 || snapshot.phase != Phase::NONE)
		return false;
	if (snapshot.finalState == FinalState::DONE)
		return true;
	if (snapshot.finalState != FinalState::BEGUN)
		return false;
	snapshot.finalState = FinalState::DONE;
	return validate(snapshot);
}

bool invalidateAttempt(Snapshot& snapshot, uint64_t ownerID, uint64_t generation, FailureReason reason) {
	std::lock_guard<std::mutex> guard(stateMutationMutex);
	if (snapshot.ownerID != ownerID || snapshot.generation != generation || reason == FailureReason::NONE)
		return false;
	return invalidateUnlocked(snapshot, reason);
}

bool markCleanupComplete(Snapshot& snapshot, ActorRegistry& registry,
		uint64_t ownerID, uint64_t generation) {
	std::lock_guard<std::mutex> stateGuard(stateMutationMutex);
	if (!validate(snapshot) || snapshot.ownerID != ownerID || snapshot.generation != generation ||
			snapshot.phase != Phase::NONE || snapshot.retry != RetryState::CLEANUP_PENDING)
		return false;
	std::lock_guard<std::mutex> registryGuard(registry.mutex);
	auto retired = registry.retiredThroughGeneration.find(ownerID);
	if (retired == registry.retiredThroughGeneration.end() || retired->second < generation)
		return false;
	for (const auto& actor : registry.actors)
		if (actor.second.ownerID == ownerID && actor.second.generation == generation)
			return false;
	for (const auto& cohort : registry.cohorts)
		if (cohort.second.ownerID == ownerID && cohort.second.generation == generation)
			return false;
	snapshot.retry = RetryState::READY;
	return validate(snapshot);
}

bool markCleanupBlocked(Snapshot& snapshot, uint64_t ownerID, uint64_t generation) {
	std::lock_guard<std::mutex> guard(stateMutationMutex);
	if (!validate(snapshot) || snapshot.ownerID != ownerID || snapshot.generation != generation ||
			snapshot.phase != Phase::NONE || snapshot.retry != RetryState::CLEANUP_PENDING)
		return false;
	snapshot.retry = RetryState::BLOCKED;
	return validate(snapshot);
}

bool recordAdminIntervention(Snapshot& snapshot, ActorRegistry& registry,
		uint64_t actorID, uint64_t ownerID, uint64_t generation) {
	std::lock_guard<std::mutex> stateGuard(stateMutationMutex);
	if (!validate(snapshot) || snapshot.phase == Phase::NONE || snapshot.ownerID != ownerID ||
			snapshot.generation != generation)
		return false;
	std::lock_guard<std::mutex> registryGuard(registry.mutex);
	auto actor = registry.actors.find(actorID);
	if (actor == registry.actors.end() || actor->second.ownerID != ownerID ||
			actor->second.generation != generation || actor->second.trial != snapshot.currentTrial)
		return false;
	actor->second.adminIntervened = true;
	snapshot.adminIntervened = true;
	return validate(snapshot);
}

ApplyCode applyRegisteredEvent(Snapshot& snapshot, ActorRegistry& registry, const Event& event) {
	std::lock_guard<std::mutex> stateGuard(stateMutationMutex);
	if (!validate(snapshot) || snapshot.phase == Phase::NONE)
		return ApplyCode::INVALID_STATE;
	if (event.ownerID != snapshot.ownerID)
		return ApplyCode::WRONG_OBJECTIVE;
	if (event.generation != snapshot.generation)
		return ApplyCode::STALE_GENERATION;
	if (eventMask(event.type) == 0 || !eventAllowedInPhase(snapshot.currentTrial, snapshot.phase, event.type) ||
			(event.type == EventType::LOST_DIALOGUE_CHOICE && (event.variant < 1 || event.variant > 3)))
		return ApplyCode::WRONG_OBJECTIVE;
	if (snapshot.adminIntervened) {
		invalidateUnlocked(snapshot, FailureReason::ADMIN_INTERVENTION);
		return ApplyCode::ADMIN_INVALIDATED;
	}

	std::lock_guard<std::mutex> registryGuard(registry.mutex);
	auto actor = registry.actors.find(event.actorID);
	if (actor == registry.actors.end())
		return ApplyCode::UNKNOWN_ACTOR;
	ActorRecord& record = actor->second;
	const uint64_t mask = eventMask(event.type);
	const bool persistentSiegePosition = record.trial == Trial::SIEGE &&
			(record.role == Role::SIEGE_POSITION_1 || record.role == Role::SIEGE_POSITION_2 ||
			 record.role == Role::SIEGE_POSITION_3);
	if (record.ownerID != event.ownerID || record.generation != event.generation ||
			record.trial != snapshot.currentTrial || (!persistentSiegePosition && record.phase != snapshot.phase) ||
			(record.allowedEvents & mask) == 0 || !objectiveMatches(record.role, event.type))
		return ApplyCode::WRONG_OBJECTIVE;
	if ((record.consumedEvents & mask) != 0)
		return ApplyCode::DUPLICATE_EVENT;
	if (record.adminIntervened) {
		snapshot.adminIntervened = true;
		invalidateUnlocked(snapshot, FailureReason::ADMIN_INTERVENTION);
		return ApplyCode::ADMIN_INVALIDATED;
	}

	bool cohortComplete = true;
	ActorRegistry::CohortRecord* cohort = nullptr;
	if (record.role == Role::WAVE_OBJECTIVE) {
		auto foundCohort = registry.cohorts.find(record.cohortID);
		if (foundCohort == registry.cohorts.end() || !foundCohort->second.sealed ||
				foundCohort->second.ownerID != event.ownerID || foundCohort->second.generation != event.generation ||
				foundCohort->second.trial != snapshot.currentTrial || foundCohort->second.phase != snapshot.phase ||
				foundCohort->second.actorIDs.find(event.actorID) == foundCohort->second.actorIDs.end())
			return ApplyCode::WRONG_OBJECTIVE;
		cohort = &foundCohort->second;
		cohortComplete = cohort->resolvedActorIDs.size() + 1 == cohort->expectedActors;
	}

	Snapshot candidate = snapshot;
	ApplyCode result = ApplyCode::ADVANCED;
	ActorRecord* deferredSiegeCommander = nullptr;
	auto hasPendingSiegePositionDeath = [&](const Snapshot& current) {
		for (const auto& entry : registry.actors) {
			const ActorRecord& position = entry.second;
			if (position.ownerID != event.ownerID || position.generation != event.generation ||
					position.trial != Trial::SIEGE || !position.deathObserved)
				continue;
			const uint8_t bit = position.role == Role::SIEGE_POSITION_1 ? 1 :
					position.role == Role::SIEGE_POSITION_2 ? 2 :
					position.role == Role::SIEGE_POSITION_3 ? 4 : 0;
			if (bit != 0 && (current.siegePositionMask & bit) != 0 &&
					(position.consumedEvents & eventMask(EventType::SIEGE_POSITION_LOST)) == 0)
				return true;
		}
		return false;
	};
	switch (event.type) {
	case EventType::BLADE_APPROACH_REACHED: candidate.phase = Phase::BLADE_TECHNIQUE; break;
	case EventType::BLADE_TECHNIQUE_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::BLADE_CONTROL; else result = ApplyCode::UPDATED; break;
	case EventType::BLADE_CONTROL_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::BLADE_ENDURANCE; else result = ApplyCode::UPDATED; break;
	case EventType::BLADE_ENDURANCE_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::BLADE_BATTLEMASTER; else result = ApplyCode::UPDATED; break;
	case EventType::BLADE_HALF_HEALTH: candidate.bossActionMask |= 1; result = ApplyCode::UPDATED; break;
	case EventType::BLADE_QUARTER_HEALTH: candidate.bossActionMask |= 2; result = ApplyCode::UPDATED; break;
	case EventType::BLADE_BOSS_DIED: result = completeTrial(candidate); break;
	case EventType::HUNTER_APPROACH_REACHED: candidate.phase = Phase::HUNTER_WARNING; break;
	case EventType::HUNTER_WARNING_FINISHED: candidate.phase = Phase::HUNTER_MIXED; break;
	case EventType::HUNTER_MIXED_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::HUNTER_DROIDS; else result = ApplyCode::UPDATED; break;
	case EventType::HUNTER_DROIDS_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::HUNTER_HEAVY; else result = ApplyCode::UPDATED; break;
	case EventType::HUNTER_HEAVY_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::HUNTER_PAUSE; else result = ApplyCode::UPDATED; break;
	case EventType::HUNTER_PAUSE_FINISHED: candidate.phase = Phase::HUNTER_ELITE; break;
	case EventType::HUNTER_ELITE_DIED: result = completeTrial(candidate); break;
	case EventType::LOST_SEARCH_CLUE: candidate.phase = Phase::LOST_CAMP; break;
	case EventType::LOST_CAMP_CLUE: candidate.phase = Phase::LOST_RUIN; break;
	case EventType::LOST_RUIN_CLUE: candidate.phase = Phase::LOST_DIALOGUE; break;
	case EventType::LOST_DIALOGUE_CHOICE: candidate.lostBranch = event.variant; candidate.phase = Phase::LOST_BRANCH; break;
	case EventType::LOST_BRANCH_RESOLVED: if (cohortComplete) candidate.phase = Phase::LOST_GUARDIAN; else result = ApplyCode::UPDATED; break;
	case EventType::LOST_GUARDIAN_DIED: result = completeTrial(candidate); break;
	case EventType::SIEGE_DEPLOYED: candidate.phase = Phase::SIEGE_ASSAULT; break;
	case EventType::SIEGE_ASSAULT_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::SIEGE_HEAVY; else result = ApplyCode::UPDATED; break;
	case EventType::SIEGE_HEAVY_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::SIEGE_BREACH; else result = ApplyCode::UPDATED; break;
	case EventType::SIEGE_BREACH_OBJECTIVE: if (cohortComplete) candidate.phase = Phase::SIEGE_COMMANDER; else result = ApplyCode::UPDATED; break;
	case EventType::SIEGE_POSITION_LOST: {
		const uint8_t bit = record.role == Role::SIEGE_POSITION_1 ? 1 : record.role == Role::SIEGE_POSITION_2 ? 2 : 4;
		const uint8_t remaining = candidate.siegePositionMask & ~bit;
		if (remaining == 0) {
			invalidateUnlocked(candidate, FailureReason::ALL_POSITIONS_LOST);
			result = ApplyCode::ATTEMPT_FAILED;
		} else {
			candidate.siegePositionMask = remaining;
			result = ApplyCode::UPDATED;
			if (candidate.phase == Phase::SIEGE_COMMANDER) {
				for (auto& entry : registry.actors) {
					ActorRecord& pending = entry.second;
					if (pending.ownerID == event.ownerID && pending.generation == event.generation &&
							pending.trial == Trial::SIEGE && pending.phase == Phase::SIEGE_COMMANDER &&
							pending.role == Role::SIEGE_COMMANDER && pending.deathObserved &&
							pending.deathAuthorized &&
							(pending.consumedEvents & eventMask(EventType::SIEGE_COMMANDER_DIED)) == 0) {
						if (deferredSiegeCommander != nullptr)
							return ApplyCode::INVALID_STATE;
						deferredSiegeCommander = &pending;
					}
				}
				if (deferredSiegeCommander != nullptr &&
						!hasPendingSiegePositionDeath(candidate))
					result = completeTrial(candidate);
			}
		}
		break;
	}
	case EventType::SIEGE_COMMANDER_DIED: {
		if (hasPendingSiegePositionDeath(candidate))
			return ApplyCode::UPDATED;
		result = completeTrial(candidate);
		break;
	}
	case EventType::ASCENSION_APPROACH_REACHED: candidate.phase = Phase::ASCENSION_GUARDIANS; break;
	case EventType::ASCENSION_GUARDIAN_DIED: {
		const uint8_t bit = record.role == Role::ASCENSION_GUARDIAN_1 ? 1 :
				record.role == Role::ASCENSION_GUARDIAN_2 ? 2 : 4;
		candidate.guardianMask |= bit;
		if (candidate.guardianMask == 7)
			candidate.phase = Phase::ASCENSION_CHAMBER;
		else
			result = ApplyCode::UPDATED;
		break;
	}
	case EventType::ASCENSION_CHAMBER_ENTERED: candidate.phase = Phase::ASCENSION_ARTIFACT; break;
	case EventType::ASCENSION_ARTIFACT_USED: candidate.phase = Phase::ASCENSION_REFLECTION; break;
	case EventType::ASCENSION_RESOLVE_LOW_HEALTH:
	case EventType::ASCENSION_REFLECTION_HEAL: result = ApplyCode::UPDATED; break;
	case EventType::ASCENSION_REFLECTION_DIED: result = completeTrial(candidate); break;
	default: return ApplyCode::WRONG_OBJECTIVE;
	}
	if (!validate(candidate))
		return ApplyCode::INVALID_STATE;
	record.consumedEvents |= mask;
	if (deferredSiegeCommander != nullptr && result == ApplyCode::TRIAL_COMPLETED)
		deferredSiegeCommander->consumedEvents |= eventMask(EventType::SIEGE_COMMANDER_DIED);
	if (cohort != nullptr)
		cohort->resolvedActorIDs.insert(event.actorID);
	snapshot = candidate;
	return result;
}

} // namespace PersonalJediTrialState
