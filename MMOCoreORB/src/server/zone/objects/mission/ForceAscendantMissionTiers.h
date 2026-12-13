#ifndef FORCEASCENDANTMISSIONTIERS_H_
#define FORCEASCENDANTMISSIONTIERS_H_

// Exact allowlist; no prefix matching or reinterpretation of legacy contracts.
namespace ForceAscendantMissionTiers {
struct Definition {
    const char* name;
    const char* base;
    const char* key;
    const char* label;
    const char* roster;
    int tier;
};
inline const Definition* find(const String& name) {
    static const Definition entries[] = {
        {"force_ascendant_rebel_grounded_freighter_imperial_destroy_medium", "force_ascendant_rebel_grounded_freighter_imperial_destroy", "yt1300_medium", "Veteran Rebel YT-1300", "fa_tier_yt1300_medium", 1},
        {"force_ascendant_rebel_grounded_freighter_imperial_destroy_high", "force_ascendant_rebel_grounded_freighter_imperial_destroy", "yt1300_high", "Elite Rebel YT-1300", "fa_tier_yt1300_high", 2},
        {"force_ascendant_imperial_atat_rebel_destroy_medium", "force_ascendant_imperial_atat_rebel_destroy", "atat_medium", "Veteran Imperial AT-AT", "fa_tier_atat_medium", 1},
        {"force_ascendant_imperial_atat_rebel_destroy_high", "force_ascendant_imperial_atat_rebel_destroy", "atat_high", "Elite Imperial AT-AT", "fa_tier_atat_high", 2},
        {"force_ascendant_xwing_contraband_imperial_medium", "force_ascendant_xwing_contraband_imperial", "xwing_contraband_medium", "Veteran Rebel Contraband X-wing", "fa_tier_xwing_medium", 1},
        {"force_ascendant_xwing_contraband_imperial_high", "force_ascendant_xwing_contraband_imperial", "xwing_contraband_high", "Elite Rebel Contraband X-wing", "fa_tier_xwing_high", 2},
        {"force_ascendant_lambda_capture_rebel_medium", "force_ascendant_lambda_capture_rebel", "lambda_capture_medium", "Veteran Imperial Lambda Shuttle", "fa_tier_lambda_medium", 1},
        {"force_ascendant_lambda_capture_rebel_high", "force_ascendant_lambda_capture_rebel", "lambda_capture_high", "Elite Imperial Lambda Shuttle", "fa_tier_lambda_high", 2},
        {"force_ascendant_jawa_sandcrawler_neutral_medium", "force_ascendant_jawa_warband_sandcrawler_neutral_destroy", "jawa_sandcrawler_medium", "Jawa Salvage Cartel Sandcrawler", "fa_tier_jawa_medium", 1},
        {"force_ascendant_jawa_sandcrawler_neutral_high", "force_ascendant_jawa_warband_sandcrawler_neutral_destroy", "jawa_sandcrawler_high", "Jawa War Machine Sandcrawler", "fa_tier_jawa_high", 2},
        {"force_ascendant_valarian_guildhall_neutral_medium", "force_ascendant_valarian_guildhall_neutral", "valarian_guildhall_medium", "Veteran Valarian Swooper Guild Hall", "fa_tier_guildhall_medium", 1},
        {"force_ascendant_valarian_guildhall_neutral_high", "force_ascendant_valarian_guildhall_neutral", "valarian_guildhall_high", "Valarian Warlord Guild Hall", "fa_tier_guildhall_high", 2},
        {"force_ascendant_crime_cantina_neutral_medium", "force_ascendant_crime_cantina_neutral", "crime_cantina_medium", "Syndicate Enforcer Cantina", "fa_tier_cantina_medium", 1},
        {"force_ascendant_crime_cantina_neutral_high", "force_ascendant_crime_cantina_neutral", "crime_cantina_high", "Shadow Council Cantina", "fa_tier_cantina_high", 2},
        {"force_ascendant_research_recovery_neutral_medium", "force_ascendant_research_recovery_neutral", "research_recovery_medium", "Restricted Research Bunker", "fa_tier_research_medium", 1},
        {"force_ascendant_research_recovery_neutral_high", "force_ascendant_research_recovery_neutral", "research_recovery_high", "Forbidden Research Bunker", "fa_tier_research_high", 2},

        {"global_hutt_expeditionary_force_high_value_neutral_none_low", "global_hutt_expeditionary_force_high_value_neutral_none", "fa_tier_hutt_low_offer", "Hutt Expeditionary Barge (Low)", "fa_tier_hutt_low", 0},
        {"global_hutt_expeditionary_force_high_value_neutral_none_medium", "global_hutt_expeditionary_force_high_value_neutral_none", "fa_tier_hutt_medium_offer", "Hutt Expeditionary Barge (Medium)", "fa_tier_hutt_medium", 1},
        {"global_hutt_expeditionary_force_high_value_neutral_none_hard", "global_hutt_expeditionary_force_high_value_neutral_none", "fa_tier_hutt_hard_offer", "Hutt Expeditionary Barge (Hard)", "fa_tier_hutt_hard", 2},
        {"global_black_sun_high_value_neutral_none_low", "global_black_sun_high_value_neutral_none", "fa_tier_black_sun_low_offer", "Black Sun Supply Bunker (Low)", "fa_tier_black_sun_low", 0},
        {"global_black_sun_high_value_neutral_none_medium", "global_black_sun_high_value_neutral_none", "fa_tier_black_sun_medium_offer", "Black Sun Supply Bunker (Medium)", "fa_tier_black_sun_medium", 1},
        {"global_black_sun_high_value_neutral_none_hard", "global_black_sun_high_value_neutral_none", "fa_tier_black_sun_hard_offer", "Black Sun Supply Bunker (Hard)", "fa_tier_black_sun_hard", 2},
        {"global_death_watch_high_value_neutral_none_low", "global_death_watch_high_value_neutral_none", "fa_tier_death_watch_low_offer", "Death Watch Operations Bunker (Low)", "fa_tier_death_watch_low", 0},
        {"global_death_watch_high_value_neutral_none_medium", "global_death_watch_high_value_neutral_none", "fa_tier_death_watch_medium_offer", "Death Watch Operations Bunker (Medium)", "fa_tier_death_watch_medium", 1},
        {"global_death_watch_high_value_neutral_none_hard", "global_death_watch_high_value_neutral_none", "fa_tier_death_watch_hard_offer", "Death Watch Operations Bunker (Hard)", "fa_tier_death_watch_hard", 2},    };
    for (const auto& entry : entries) if (name == entry.name) return &entry;
    return nullptr;
}
inline String baseName(const String& name) {
    auto entry = find(name);
    return entry == nullptr ? name : String(entry->base);
}
inline String mobile(const Definition& entry, int ordinaryIndex, bool leader) {
    return String(entry.roster) + "_" + String::valueOf(leader ? 5 : ordinaryIndex % 4 + 1);
}
}
#endif
