-- Exactly five terminal-only contracts. This file does not register world
-- spawns or change the existing thirteen demolition scenarios.
local contracts = {
    {"force_ascendant_xwing_contraband_imperial", "rebel_colonel", "rebel_trooper", "rebel", "object/static/structure/general/xwing.iff"},
    {"force_ascendant_lambda_capture_rebel", "imperial_colonel", "stormtrooper", "imperial", "object/creature/npc/theme_park/lambda_shuttle.iff"},
    {"force_ascendant_valarian_guildhall_neutral", "valarian_swooper_leader", "valarian_swooper", "", "object/building/player/force_ascendant_mission_guildhall.iff"},
    {"force_ascendant_crime_cantina_neutral", "crimelord", "mercenary_aggro", "", "object/building/player/force_ascendant_mission_cantina.iff"},
    {"force_ascendant_research_recovery_neutral", "mercenary_aggro", "smuggler", "", "object/building/general/force_ascendant_mission_research.iff"},
}
for _, c in ipairs(contracts) do
    local contract = Lair:new {
        mobiles = {{c[2],1},{c[3],6}}, spawnLimit = 7,
        buildingsVeryEasy = {c[5]}, buildingsEasy = {c[5]}, buildingsMedium = {c[5]},
        buildingsHard = {c[5]}, buildingsVeryHard = {c[5]},
        missionBuilding = "object/tangible/lair/base/objective_banner_generic_1.iff",
        mobType = "npc", buildingType = "theater", faction = c[4],
    }
    addLairTemplate(c[1],contract)
end
