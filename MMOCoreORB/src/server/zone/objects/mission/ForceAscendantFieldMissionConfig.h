#ifndef FORCEASCENDANTFIELDMISSIONCONFIG_H_
#define FORCEASCENDANTFIELDMISSIONCONFIG_H_

#include "ForceAscendantMissionTiers.h"
#include "ForceAscendantFactionScenario.h"
#include "ForceAscendantRegularScenario.h"

// Pure, testable contract identity. Never match prefixes or generic lair names.
namespace ForceAscendantFieldMission {
enum Kind { NONE, XWING, LAMBDA, GUILDHALL, CANTINA, RESEARCH, FACTION_OPERATION, REGULAR_OPERATION };
enum Phase { INACTIVE = -1, DEFENDERS, LANDING_START, LANDING, RECOVERY, BOARDING,
             DEPARTING, CLEARING, RENDEZVOUS, FINISHED };
inline int kind(const String& contractName) {
    if (ForceAscendantFactionScenario::find(contractName)) return FACTION_OPERATION;
    if (auto entry=ForceAscendantRegularScenario::find(contractName)) return entry->style==ForceAscendantFactionScenario::DEMOLITION ? NONE : REGULAR_OPERATION;
    const String name = ForceAscendantMissionTiers::baseName(contractName);
    if (name == "force_ascendant_xwing_contraband_imperial") return XWING;
    if (name == "force_ascendant_lambda_capture_rebel") return LAMBDA;
    if (name == "force_ascendant_valarian_guildhall_neutral") return GUILDHALL;
    if (name == "force_ascendant_crime_cantina_neutral") return CANTINA;
    if (name == "force_ascendant_research_recovery_neutral") return RESEARCH;
    return NONE;
}
inline bool isTrackedOperation(int type) { return type==FACTION_OPERATION || type==REGULAR_OPERATION; }
inline bool needsKey(int type) { return type == XWING || type == LAMBDA; }
inline bool killOnly(int type) { return type == GUILDHALL || type == CANTINA; }
inline bool canStartUplink(int type, int phase, int defenders, bool hasAttemptKey) {
    return phase == DEFENDERS && defenders == 0 &&
        ((needsKey(type) && hasAttemptKey) || type == RESEARCH);
}
constexpr int LANDING_SECONDS = 18;
constexpr int TAKEOFF_SECONDS = 17;
constexpr int LOOT_SECONDS = 15;
}
#endif
