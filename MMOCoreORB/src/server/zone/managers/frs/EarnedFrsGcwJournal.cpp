#include "EarnedFrsGcwJournal.h"

#include <algorithm>
#include <climits>
#include <set>
#include <sstream>

namespace EarnedFrsEvents {
namespace {
const char* const SITES[] = {
	"corellia_agrilat", "corellia_riverside", "corellia_mountain", "corellia_southern",
	"naboo_northern", "naboo_lake", "naboo_southern", "tatooine_eastern",
	"tatooine_northern", "tatooine_central", "tatooine_western", "dathomir",
	"yavin_temple", "yavin_highlands", "talus_northern", "talus_rebel",
	"talus_southern", "rori_northern", "rori_eastern", "rori_southern", "endor"
};
constexpr size_t MAX_EVENTS = 64;
constexpr size_t MAX_RECIPIENTS = 256;
constexpr size_t MAX_ENCODED_BYTES = 1024 * 1024;

bool number(const std::string& value, uint64_t& output, bool zero = false) {
	if (value.empty()) return false;
	output = 0;
	for (char c : value) {
		if (c < '0' || c > '9') return false;
		const uint64_t digit = c - '0';
		if (output > (UINT64_MAX - digit) / 10) return false;
		output = output * 10 + digit;
	}
	return (zero || output != 0) && std::to_string(output) == value;
}

std::vector<std::string> split(const std::string& value, char delimiter) {
	std::vector<std::string> fields; std::stringstream stream(value); std::string field;
	while (std::getline(stream, field, delimiter)) fields.push_back(field);
	return fields;
}

bool valid(const GcwJournal& journal) {
	if (journal.nextEventID == 0 || journal.events.size() > MAX_EVENTS ||
			journal.tombstones.size() > sizeof(SITES) / sizeof(SITES[0])) return false;
	std::set<uint64_t> ids; std::set<std::string> activeSites;
	for (const auto& tombstone : journal.tombstones)
		if (!isGcwSiteAllowed(tombstone.first) || tombstone.second == 0 ||
				tombstone.second >= journal.nextEventID) return false;
	for (const auto& event : journal.events) {
		if (!isGcwSiteAllowed(event.site) || event.eventID == 0 ||
				event.eventID >= journal.nextEventID || !ids.insert(event.eventID).second ||
				event.obligations.size() > MAX_RECIPIENTS) return false;
		if (event.state == GcwJournalState::ACTIVE) {
			if (event.winner != 0 || !event.obligations.empty() ||
					!activeSites.insert(event.site).second) return false;
		} else if (event.state != GcwJournalState::COMPLETED ||
				(event.winner != 1 && event.winner != 2)) return false;
		std::set<uint64_t> players;
		for (const auto& obligation : event.obligations)
			if (obligation.playerID == 0 || obligation.xp == 0 ||
					obligation.xp > MAX_GCW_OBLIGATION_XP ||
					!players.insert(obligation.playerID).second) return false;
	}
	return true;
}
}

bool isGcwSiteAllowed(const std::string& site) {
	for (const char* allowed : SITES) if (site == allowed) return true;
	return false;
}

std::string encodeGcwJournal(const GcwJournal& journal) {
	if (!valid(journal)) return {};
	std::ostringstream out; out << "G1\nN " << journal.nextEventID << '\n';
	for (const auto& tombstone : journal.tombstones)
		out << "T " << tombstone.first << ' ' << tombstone.second << '\n';
	for (const auto& event : journal.events) {
		out << "E " << event.site << ' ' << event.eventID << ' '
			<< (event.state == GcwJournalState::ACTIVE ? 'A' : 'C') << ' '
			<< unsigned(event.winner) << ' ' << event.obligations.size() << '\n';
		for (const auto& obligation : event.obligations)
			out << "O " << obligation.playerID << ' ' << obligation.xp << ' '
				<< (obligation.paid ? 1 : 0) << '\n';
	}
	const std::string encoded = out.str();
	return encoded.size() <= MAX_ENCODED_BYTES ? encoded : std::string();
}

bool decodeGcwJournal(const std::string& encoded, GcwJournal& journal) {
	if (encoded.empty()) { journal = {}; return true; }
	if (encoded.size() > MAX_ENCODED_BYTES || encoded.back() != '\n') return false;
	auto lines = split(encoded.substr(0, encoded.size() - 1), '\n');
	if (lines.size() < 2 || lines[0] != "G1") return false;
	GcwJournal decoded; auto next = split(lines[1], ' '); uint64_t value = 0;
	if (next.size() != 2 || next[0] != "N" || !number(next[1], value)) return false;
	decoded.nextEventID = value; GcwJournalEvent* current = nullptr; size_t remaining = 0;
	for (size_t i = 2; i < lines.size(); ++i) {
		auto fields = split(lines[i], ' ');
		if (remaining != 0) {
			uint64_t player = 0, xp = 0, paid = 0;
			if (fields.size() != 4 || fields[0] != "O" || !number(fields[1], player) ||
					!number(fields[2], xp) || xp > MAX_GCW_OBLIGATION_XP ||
					!number(fields[3], paid, true) || paid > 1) return false;
			current->obligations.push_back({player, static_cast<uint32_t>(xp), paid == 1}); --remaining; continue;
		}
		if (fields.size() == 3 && fields[0] == "T") {
			if (!number(fields[2], value) || decoded.tombstones.count(fields[1])) return false;
			decoded.tombstones[fields[1]] = value; current = nullptr; continue;
		}
		uint64_t id = 0, winner = 0, count = 0;
		if (fields.size() != 6 || fields[0] != "E" || !number(fields[2], id) ||
				(fields[3] != "A" && fields[3] != "C") || !number(fields[4], winner, true) || winner > 2 ||
				!number(fields[5], count, true) || count > MAX_RECIPIENTS) return false;
		GcwJournalEvent event; event.site = fields[1]; event.eventID = id;
		event.state = fields[3] == "A" ? GcwJournalState::ACTIVE : GcwJournalState::COMPLETED;
		event.winner = static_cast<uint8_t>(winner); decoded.events.push_back(event);
		current = &decoded.events.back(); remaining = static_cast<size_t>(count);
	}
	if (remaining != 0 || !valid(decoded) || encodeGcwJournal(decoded) != encoded) return false;
	journal = decoded; return true;
}

bool beginGcwJournalEvent(GcwJournal& journal, const std::string& site, uint64_t& eventID) {
	if (!valid(journal) || !isGcwSiteAllowed(site) || journal.events.size() >= MAX_EVENTS ||
			journal.nextEventID == UINT64_MAX) return false;
	for (const auto& event : journal.events)
		if (event.site == site && event.state == GcwJournalState::ACTIVE) return false;
	eventID = journal.nextEventID++;
	GcwJournalEvent event;
	event.site = site;
	event.eventID = eventID;
	journal.events.push_back(event);
	return true;
}

bool cancelGcwJournalEvent(GcwJournal& journal, const std::string& site, uint64_t eventID) {
	for (auto it = journal.events.begin(); it != journal.events.end(); ++it) {
		if (it->site != site || it->eventID != eventID || it->state != GcwJournalState::ACTIVE) continue;
		journal.tombstones[site] = std::max(journal.tombstones[site], eventID);
		journal.events.erase(it); return valid(journal);
	}
	return false;
}

bool completeGcwJournalEvent(GcwJournal& journal, const std::string& site, uint64_t eventID,
		uint8_t winner, const std::vector<GcwObligation>& obligations) {
	if (winner != 1 && winner != 2) return false;
	for (auto event = journal.events.begin(); event != journal.events.end(); ++event) if (event->site == site && event->eventID == eventID && event->state == GcwJournalState::ACTIVE) {
		if (obligations.empty()) {
			journal.tombstones[site] = std::max(journal.tombstones[site], eventID);
			journal.events.erase(event); return valid(journal);
		}
		event->state = GcwJournalState::COMPLETED; event->winner = winner; event->obligations = obligations; return valid(journal);
	}
	return false;
}

bool markGcwObligationPaid(GcwJournal& journal, const std::string& site, uint64_t eventID, uint64_t playerID) {
	for (auto event = journal.events.begin(); event != journal.events.end(); ++event) {
		if (event->site != site || event->eventID != eventID || event->state != GcwJournalState::COMPLETED) continue;
		for (auto& obligation : event->obligations) if (obligation.playerID == playerID) {
			if (obligation.paid)
				return true;
			obligation.paid = true;
			const bool done = std::all_of(event->obligations.begin(), event->obligations.end(), [](const GcwObligation& value) { return value.paid; });
			if (done) { journal.tombstones[event->site] = std::max(journal.tombstones[event->site], eventID); journal.events.erase(event); }
			return valid(journal);
		}
	}
	return false;
}
}
