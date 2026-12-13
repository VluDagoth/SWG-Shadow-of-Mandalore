#include "KnightRaidState.h"

#include <cerrno>
#include <climits>
#include <cstdlib>
#include <sstream>
#include <vector>

namespace KnightRaids {
namespace {

bool addTime(uint64_t now, uint64_t delay, uint64_t& result) {
	if (now == 0 || delay == 0 || now > ULLONG_MAX - delay)
		return false;
	result = now + delay;
	return true;
}

bool parseUnsigned(const std::string& value, uint64_t& result) {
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

bool isPlayerFailure(Termination termination) {
	return termination == Termination::OWNER_DEFEATED ||
			termination == Termination::ABANDONED ||
			termination == Termination::ACTIVE_LOGOUT;
}

} // namespace

std::string rewardKey(uint64_t ownerID, uint64_t generation, Kind kind) {
	if (ownerID == 0 || generation == 0 || (kind != Kind::NORMAL && kind != Kind::SIGNATURE))
		return std::string();
	return "raid:" + std::to_string(ownerID) + ":" + std::to_string(generation) + ":" +
			std::to_string(static_cast<unsigned int>(kind));
}

bool validate(const Snapshot& snapshot) {
	if (snapshot.ownerID == 0 || snapshot.generation == ULLONG_MAX ||
			snapshot.normalWins > 4 || snapshot.nextAppointment == ULLONG_MAX ||
			snapshot.warningDeadline == ULLONG_MAX ||
			snapshot.warningExpiry == ULLONG_MAX ||
			snapshot.activeDeadline == ULLONG_MAX ||
			snapshot.lastResolvedGeneration == ULLONG_MAX ||
			static_cast<uint8_t>(snapshot.phase) >
					static_cast<uint8_t>(Phase::CLEANUP) ||
			(static_cast<uint8_t>(snapshot.kind) < static_cast<uint8_t>(Kind::NORMAL) ||
			 static_cast<uint8_t>(snapshot.kind) > static_cast<uint8_t>(Kind::SIGNATURE)) ||
			static_cast<uint8_t>(snapshot.pendingTermination) >
					static_cast<uint8_t>(Termination::SERVER_CANCEL))
		return false;
	if ((snapshot.phase == Phase::CLEANUP &&
			snapshot.pendingTermination == Termination::VICTORY) !=
			(snapshot.frozenRewardBudget != 0) || snapshot.frozenRewardBudget > INT_MAX)
		return false;
	if ((snapshot.pendingRewardGeneration == 0 &&
			(snapshot.pendingRewardBudget != 0 || !snapshot.pendingRewardKey.empty())) ||
		(snapshot.pendingRewardGeneration != 0 &&
			(snapshot.pendingRewardGeneration > snapshot.lastResolvedGeneration ||
			 snapshot.pendingRewardBudget == 0 || snapshot.pendingRewardBudget > INT_MAX ||
			 snapshot.pendingRewardKey != rewardKey(snapshot.ownerID,
					snapshot.pendingRewardGeneration, snapshot.pendingRewardKind))))
		return false;
	if (snapshot.kind == Kind::SIGNATURE && snapshot.normalWins != 4)
		return false;
	if (snapshot.kind == Kind::NORMAL && snapshot.normalWins == 4 &&
			snapshot.phase != Phase::ACTIVE && snapshot.phase != Phase::CLEANUP)
		return false;
	if (snapshot.phase == Phase::BETWEEN)
		return snapshot.generation == 0 && snapshot.nextAppointment != 0 &&
			snapshot.warningDeadline == 0 && snapshot.warningExpiry == 0 &&
			snapshot.activeDeadline == 0 &&
			snapshot.pendingTermination == Termination::NONE;
	if (snapshot.generation == 0 || snapshot.generation <= snapshot.lastResolvedGeneration ||
			snapshot.nextAppointment != 0)
		return false;
	if (snapshot.phase == Phase::WARNING)
		return snapshot.warningDeadline != 0 &&
			snapshot.warningExpiry >= snapshot.warningDeadline &&
			snapshot.activeDeadline == 0 &&
			snapshot.pendingTermination == Termination::NONE;
	if (snapshot.phase == Phase::ACTIVE)
		return snapshot.warningDeadline == 0 && snapshot.warningExpiry == 0 &&
			snapshot.activeDeadline != 0 &&
			snapshot.pendingTermination == Termination::NONE;
	return snapshot.warningDeadline == 0 && snapshot.warningExpiry == 0 &&
			snapshot.activeDeadline == 0 &&
			snapshot.pendingTermination != Termination::NONE;
}

std::string encode(const Snapshot& snapshot) {
	if (!validate(snapshot))
		return std::string();
	std::ostringstream value;
	value << "4;" << snapshot.ownerID << ';' << snapshot.generation << ';'
			<< static_cast<unsigned int>(snapshot.phase) << ';'
			<< static_cast<unsigned int>(snapshot.kind) << ';'
			<< static_cast<unsigned int>(snapshot.normalWins) << ';'
			<< snapshot.nextAppointment << ';' << snapshot.warningDeadline << ';'
			<< snapshot.warningExpiry << ';' << snapshot.activeDeadline << ';'
			<< static_cast<unsigned int>(snapshot.pendingTermination) << ';'
			<< snapshot.frozenRewardBudget << ';'
			<< snapshot.lastResolvedGeneration << ';' << snapshot.pendingRewardGeneration << ';'
			<< static_cast<unsigned int>(snapshot.pendingRewardKind) << ';' << snapshot.pendingRewardBudget << ';'
			<< (snapshot.pendingRewardKey.empty() ? "0" : snapshot.pendingRewardKey);
	return value.str();
}

bool decode(const std::string& encoded, Snapshot& snapshot) {
	if (encoded.empty() || encoded.back() == ';')
		return false;
	std::stringstream stream(encoded);
	std::vector<std::string> fields;
	std::string field;
	while (std::getline(stream, field, ';'))
		fields.push_back(field);
	uint64_t phase = 0, kind = 0, wins = 0, termination = 0, frozenBudget = 0,
			rewardKind = 0, rewardBudgetValue = 0;
	Snapshot decoded;
	const bool legacy = fields.size() == 16 && fields[0] == "3";
	const bool current = fields.size() == 17 && fields[0] == "4";
	const size_t offset = current ? 1 : 0;
	if ((!legacy && !current) ||
			!parseUnsigned(fields[1], decoded.ownerID) ||
			!parseUnsigned(fields[2], decoded.generation) ||
			!parseUnsigned(fields[3], phase) || !parseUnsigned(fields[4], kind) ||
			!parseUnsigned(fields[5], wins) ||
			!parseUnsigned(fields[6], decoded.nextAppointment) ||
			!parseUnsigned(fields[7], decoded.warningDeadline) ||
			!parseUnsigned(fields[8], decoded.warningExpiry) ||
			!parseUnsigned(fields[9], decoded.activeDeadline) ||
			!parseUnsigned(fields[10], termination) ||
			(current && !parseUnsigned(fields[11], frozenBudget)) ||
			!parseUnsigned(fields[11 + offset], decoded.lastResolvedGeneration) ||
			!parseUnsigned(fields[12 + offset], decoded.pendingRewardGeneration) ||
			!parseUnsigned(fields[13 + offset], rewardKind) ||
			!parseUnsigned(fields[14 + offset], rewardBudgetValue) ||
			phase > static_cast<uint64_t>(Phase::CLEANUP) ||
			kind < static_cast<uint64_t>(Kind::NORMAL) ||
			kind > static_cast<uint64_t>(Kind::SIGNATURE) || wins > 4 ||
			termination > static_cast<uint64_t>(Termination::SERVER_CANCEL))
		return false;
	decoded.phase = static_cast<Phase>(phase);
	decoded.kind = static_cast<Kind>(kind);
	decoded.normalWins = static_cast<uint8_t>(wins);
	decoded.pendingTermination = static_cast<Termination>(termination);
	if (frozenBudget > INT_MAX || rewardKind < static_cast<uint64_t>(Kind::NORMAL) ||
			rewardKind > static_cast<uint64_t>(Kind::SIGNATURE) || rewardBudgetValue > INT_MAX)
		return false;
	decoded.frozenRewardBudget = static_cast<uint32_t>(frozenBudget);
	if (legacy && decoded.phase == Phase::CLEANUP &&
			decoded.pendingTermination == Termination::VICTORY)
		decoded.frozenRewardBudget = decoded.kind == Kind::NORMAL ? 3000 : 12000;
	decoded.pendingRewardKind = static_cast<Kind>(rewardKind);
	decoded.pendingRewardBudget = static_cast<uint32_t>(rewardBudgetValue);
	decoded.pendingRewardKey = fields[15 + offset] == "0" ? std::string() : fields[15 + offset];
	if (!validate(decoded))
		return false;
	if (current && encode(decoded) != encoded)
		return false;
	if (legacy) {
		std::ostringstream canonical;
		canonical << "3;" << decoded.ownerID << ';' << decoded.generation << ';'
				<< static_cast<unsigned int>(decoded.phase) << ';'
				<< static_cast<unsigned int>(decoded.kind) << ';'
				<< static_cast<unsigned int>(decoded.normalWins) << ';'
				<< decoded.nextAppointment << ';' << decoded.warningDeadline << ';'
				<< decoded.warningExpiry << ';' << decoded.activeDeadline << ';'
				<< static_cast<unsigned int>(decoded.pendingTermination) << ';'
				<< decoded.lastResolvedGeneration << ';' << decoded.pendingRewardGeneration << ';'
				<< static_cast<unsigned int>(decoded.pendingRewardKind) << ';'
				<< decoded.pendingRewardBudget << ';'
				<< (decoded.pendingRewardKey.empty() ? "0" : decoded.pendingRewardKey);
		if (canonical.str() != encoded)
			return false;
	}
	snapshot = decoded;
	return true;
}

ApplyCode beginWarning(Snapshot& snapshot, uint64_t ownerID, uint64_t now,
		uint64_t warningLead, uint64_t warningWindow) {
	if (!validate(snapshot) || snapshot.ownerID != ownerID ||
			snapshot.phase != Phase::BETWEEN || snapshot.pendingRewardGeneration != 0 ||
			now < snapshot.nextAppointment)
		return ApplyCode::STALE;
	uint64_t deadline = 0;
	uint64_t expiry = 0;
	if (!addTime(now, warningLead, deadline) ||
			!addTime(deadline, warningWindow, expiry) ||
			snapshot.lastResolvedGeneration == ULLONG_MAX)
		return ApplyCode::INVALID;
	snapshot.generation = snapshot.lastResolvedGeneration + 1;
	snapshot.phase = Phase::WARNING;
	snapshot.kind = snapshot.normalWins == 4 ? Kind::SIGNATURE : Kind::NORMAL;
	snapshot.nextAppointment = 0;
	snapshot.warningDeadline = deadline;
	snapshot.warningExpiry = expiry;
	return validate(snapshot) ? ApplyCode::UPDATED : ApplyCode::INVALID;
}

ApplyCode armRaid(Snapshot& snapshot, uint64_t ownerID, uint64_t generation,
		uint64_t now, uint64_t activeDuration) {
	if (!validate(snapshot) || snapshot.ownerID != ownerID ||
			snapshot.generation != generation || snapshot.phase != Phase::WARNING)
		return ApplyCode::STALE;
	if (now < snapshot.warningDeadline || now > snapshot.warningExpiry)
		return ApplyCode::STALE;
	uint64_t deadline = 0;
	if (!addTime(now, activeDuration, deadline))
		return ApplyCode::INVALID;
	snapshot.phase = Phase::ACTIVE;
	snapshot.warningDeadline = 0;
	snapshot.warningExpiry = 0;
	snapshot.activeDeadline = deadline;
	return validate(snapshot) ? ApplyCode::UPDATED : ApplyCode::INVALID;
}

ApplyCode beginCleanup(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, Termination termination, uint32_t victoryBudget) {
	if (!validate(snapshot) || snapshot.ownerID != ownerID ||
			snapshot.generation != generation)
		return generation != 0 && generation == snapshot.lastResolvedGeneration ?
				ApplyCode::DUPLICATE : ApplyCode::STALE;
	if (snapshot.phase == Phase::CLEANUP)
		return snapshot.pendingTermination == termination ? ApplyCode::DUPLICATE :
				ApplyCode::STALE;
	const bool warningCancellation = snapshot.phase == Phase::WARNING &&
			(termination == Termination::UNSAFE_WARNING ||
			 termination == Termination::SERVER_CANCEL);
	const bool activeTermination = snapshot.phase == Phase::ACTIVE &&
			(termination == Termination::VICTORY || isPlayerFailure(termination) ||
			 termination == Termination::SERVER_CANCEL);
	if (!warningCancellation && !activeTermination)
		return ApplyCode::INVALID;
	if ((termination == Termination::VICTORY) != (victoryBudget != 0) ||
			victoryBudget > INT_MAX)
		return ApplyCode::INVALID;
	snapshot.phase = Phase::CLEANUP;
	snapshot.warningDeadline = 0;
	snapshot.warningExpiry = 0;
	snapshot.activeDeadline = 0;
	snapshot.pendingTermination = termination;
	snapshot.frozenRewardBudget = victoryBudget;
	return validate(snapshot) ? ApplyCode::UPDATED : ApplyCode::INVALID;
}

ApplyCode completeCleanup(Snapshot& snapshot, uint64_t ownerID,
		uint64_t generation, uint64_t now, uint64_t fullCooldown,
		uint64_t safeRetryDelay) {
	if (!validate(snapshot) || snapshot.ownerID != ownerID)
		return ApplyCode::INVALID;
	if (snapshot.lastResolvedGeneration == generation &&
			snapshot.phase == Phase::BETWEEN)
		return ApplyCode::DUPLICATE;
	if (snapshot.phase != Phase::CLEANUP || snapshot.generation != generation)
		return ApplyCode::STALE;
	Snapshot candidate = snapshot;
	const Termination termination = candidate.pendingTermination;
	uint64_t next = 0;
	const uint64_t delay = termination == Termination::UNSAFE_WARNING ?
			safeRetryDelay : fullCooldown;
	if (!addTime(now, delay, next))
		return ApplyCode::INVALID;
	if (termination == Termination::VICTORY) {
		if (candidate.kind == Kind::SIGNATURE)
			candidate.normalWins = 0;
		else if (candidate.normalWins < 4)
			++candidate.normalWins;
	} else if (isPlayerFailure(termination)) {
		candidate.normalWins = 0;
	}
	candidate.lastResolvedGeneration = generation;
	if (termination == Termination::VICTORY) {
		candidate.pendingRewardGeneration = generation;
		candidate.pendingRewardKind = candidate.kind;
		candidate.pendingRewardBudget = candidate.frozenRewardBudget;
		candidate.pendingRewardKey = rewardKey(candidate.ownerID, generation, candidate.kind);
	}
	candidate.generation = 0;
	candidate.phase = Phase::BETWEEN;
	candidate.kind = candidate.normalWins == 4 ? Kind::SIGNATURE : Kind::NORMAL;
	candidate.nextAppointment = next;
	candidate.warningDeadline = 0;
	candidate.warningExpiry = 0;
	candidate.activeDeadline = 0;
	candidate.pendingTermination = Termination::NONE;
	candidate.frozenRewardBudget = 0;
	if (!validate(candidate))
		return ApplyCode::INVALID;
	snapshot = candidate;
	return ApplyCode::UPDATED;
}

ApplyCode recoverAfterRestart(Snapshot& snapshot, uint64_t ownerID,
		uint64_t now, uint64_t fullCooldown) {
	if (!validate(snapshot) || snapshot.ownerID != ownerID)
		return ApplyCode::INVALID;
	if (snapshot.phase == Phase::BETWEEN)
		return ApplyCode::DUPLICATE;
	if (snapshot.generation == 0)
		return ApplyCode::INVALID;
	if (snapshot.phase == Phase::CLEANUP)
		return completeCleanup(snapshot, ownerID, snapshot.generation, now,
				fullCooldown, fullCooldown);
	uint64_t next = 0;
	if (!addTime(now, fullCooldown, next))
		return ApplyCode::INVALID;
	snapshot.lastResolvedGeneration = snapshot.generation;
	snapshot.generation = 0;
	snapshot.phase = Phase::BETWEEN;
	snapshot.kind = snapshot.normalWins == 4 ? Kind::SIGNATURE : Kind::NORMAL;
	snapshot.nextAppointment = next;
	snapshot.warningDeadline = 0;
	snapshot.warningExpiry = 0;
	snapshot.activeDeadline = 0;
	snapshot.pendingTermination = Termination::NONE;
	snapshot.frozenRewardBudget = 0;
	return validate(snapshot) ? ApplyCode::UPDATED : ApplyCode::INVALID;
}

} // namespace KnightRaids
