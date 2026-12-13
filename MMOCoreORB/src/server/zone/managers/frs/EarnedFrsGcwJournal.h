#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace EarnedFrsEvents {

constexpr uint32_t MAX_GCW_OBLIGATION_XP = 2147483647U;

enum class GcwJournalState : uint8_t { ACTIVE = 1, COMPLETED = 2 };
struct GcwObligation { uint64_t playerID = 0; uint32_t xp = 0; bool paid = false; };
struct GcwJournalEvent {
	std::string site;
	uint64_t eventID = 0;
	GcwJournalState state = GcwJournalState::ACTIVE;
	uint8_t winner = 0;
	std::vector<GcwObligation> obligations;
};
struct GcwJournal {
	uint64_t nextEventID = 1;
	std::map<std::string, uint64_t> tombstones;
	std::vector<GcwJournalEvent> events;
};

bool isGcwSiteAllowed(const std::string& site);
bool decodeGcwJournal(const std::string& encoded, GcwJournal& journal);
std::string encodeGcwJournal(const GcwJournal& journal);
bool beginGcwJournalEvent(GcwJournal& journal, const std::string& site, uint64_t& eventID);
bool cancelGcwJournalEvent(GcwJournal& journal, const std::string& site, uint64_t eventID);
bool completeGcwJournalEvent(GcwJournal& journal, const std::string& site,
		uint64_t eventID, uint8_t winner, const std::vector<GcwObligation>& obligations);
bool markGcwObligationPaid(GcwJournal& journal, const std::string& site,
		uint64_t eventID, uint64_t playerID);

}
