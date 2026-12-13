-- Sixteen tier contracts. Counts mirror the native fixed rosters.
local contracts = {
    {"yt1300", "force_ascendant_rebel_grounded_freighter_imperial_destroy", "rebel", "object/building/player/force_ascendant_mission_yt1300.iff", 13, {5,3,2,3}},
    {"atat", "force_ascendant_imperial_atat_rebel_destroy", "imperial", "object/building/player/force_ascendant_mission_atat.iff", 13, {5,3,2,3}},
    {"xwing", "force_ascendant_xwing_contraband_imperial", "rebel", "object/static/structure/general/xwing.iff", 6},
    {"lambda", "force_ascendant_lambda_capture_rebel", "imperial", "object/creature/npc/theme_park/lambda_shuttle.iff", 6},
    {"jawa", "force_ascendant_jawa_sandcrawler_neutral", "", "object/building/player/force_ascendant_mission_sandcrawler.iff", 13},
    {"guildhall", "force_ascendant_valarian_guildhall_neutral", "", "object/building/player/force_ascendant_mission_guildhall.iff", 12},
    {"cantina", "force_ascendant_crime_cantina_neutral", "", "object/building/player/force_ascendant_mission_cantina.iff", 8},
    {"research", "force_ascendant_research_recovery_neutral", "", "object/building/general/force_ascendant_mission_research.iff", 11},
}
for _, c in ipairs(contracts) do
    for _, tier in ipairs({"medium","high"}) do
        local prefix = "fa_tier_" .. c[1] .. "_" .. tier .. "_"
        local mobiles = {}
        for role = 1, 4 do
            mobiles[role] = {prefix .. role, c[6] and c[6][role] or math.floor((c[5] + 4 - role) / 4)}
        end
        mobiles[5] = {prefix .. "5",1}
        addLairTemplate(c[2] .. "_" .. tier, Lair:new {
            mobiles = mobiles, spawnLimit = c[5] + 1,
            buildingsVeryEasy = {c[4]}, buildingsEasy = {c[4]}, buildingsMedium = {c[4]},
            buildingsHard = {c[4]}, buildingsVeryHard = {c[4]},
            missionBuilding = "object/tangible/lair/base/objective_banner_generic_1.iff",
            mobType = "npc", buildingType = "theater", faction = c[3],
        })
    end
end
