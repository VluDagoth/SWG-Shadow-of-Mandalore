-- These contracts use the native16-defender demolition roster. The ordinary
-- Master preview is metadata; native placement adds exactly one random commander.
vlu_jedi_master_assault_light_imperial_destroy=Lair:new {
    mobiles={{"force_ascendant_mission_light_jedi_master",15}},spawnLimit=16,
    buildingsVeryEasy={},buildingsEasy={},buildingsMedium={},buildingsHard={},buildingsVeryHard={},
    missionBuilding="object/building/general/bunker_rebel_01.iff",mobType="npc",buildingType="none",
}
addLairTemplate("vlu_jedi_master_assault_light_imperial_destroy",vlu_jedi_master_assault_light_imperial_destroy)
vlu_jedi_master_assault_dark_rebel_destroy=Lair:new {
    mobiles={{"force_ascendant_mission_dark_jedi_master",15}},spawnLimit=16,
    buildingsVeryEasy={},buildingsEasy={},buildingsMedium={},buildingsHard={},buildingsVeryHard={},
    missionBuilding="object/building/general/bunker_imperial_01.iff",mobType="npc",buildingType="none",
}
addLairTemplate("vlu_jedi_master_assault_dark_rebel_destroy",vlu_jedi_master_assault_dark_rebel_destroy)

-- Explicit mission-only copies. Original world/regular lairs remain unchanged.
force_ascendant_faction_light_jedi_master_neutral_none = Lair:new {
    mobiles = {{"force_ascendant_mission_light_jedi_master", 3}},
    spawnLimit = 3,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/tangible/jedi/power_shrine.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_light_jedi_master_neutral_none", force_ascendant_faction_light_jedi_master_neutral_none)

force_ascendant_faction_light_jedi_knight_neutral_none = Lair:new {
    mobiles = {{"light_jedi_knight", 3}},
    spawnLimit = 3,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/tangible/jedi/power_shrine.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_light_jedi_knight_neutral_none", force_ascendant_faction_light_jedi_knight_neutral_none)

force_ascendant_faction_rebel_resistance_dissident_camp_rebel_small_theater = Lair:new {
    mobiles = {{"rebel_resistance_dissident", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_resistance_dissident_camp_rebel_small_theater", force_ascendant_faction_rebel_resistance_dissident_camp_rebel_small_theater)

force_ascendant_faction_rebel_resistance_agitator_camp_rebel_small_theater = Lair:new {
    mobiles = {{"rebel_resistance_agitator", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_resistance_agitator_camp_rebel_small_theater", force_ascendant_faction_rebel_resistance_agitator_camp_rebel_small_theater)

force_ascendant_faction_rebel_creature_handler_novice_gurrcat_camp_rebel_small_theater = Lair:new {
    mobiles = {{"tamed_gurrcat", 6}, {"novice_creature_handler", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_creature_handler_novice_gurrcat_camp_rebel_small_theater", force_ascendant_faction_rebel_creature_handler_novice_gurrcat_camp_rebel_small_theater)

force_ascendant_faction_rebel_creature_handler_novice_slice_hound_camp_rebel_small_theater = Lair:new {
    mobiles = {{"tamed_slice_hound", 6}, {"novice_creature_handler", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_creature_handler_novice_slice_hound_camp_rebel_small_theater", force_ascendant_faction_rebel_creature_handler_novice_slice_hound_camp_rebel_small_theater)

force_ascendant_faction_rebel_resistance_seperatist_camp_rebel_small_theater = Lair:new {
    mobiles = {{"rebel_resistance_separatist", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_resistance_seperatist_camp_rebel_small_theater", force_ascendant_faction_rebel_resistance_seperatist_camp_rebel_small_theater)

force_ascendant_faction_rebel_resistance_anarchist_camp_rebel_small_theater = Lair:new {
    mobiles = {{"rebel_resistance_anarchist", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_resistance_anarchist_camp_rebel_small_theater", force_ascendant_faction_rebel_resistance_anarchist_camp_rebel_small_theater)

force_ascendant_faction_rebel_resistance_leader_camp_rebel_small_theater = Lair:new {
    mobiles = {{"rebel_resistance_leader", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_resistance_leader_camp_rebel_small_theater", force_ascendant_faction_rebel_resistance_leader_camp_rebel_small_theater)

force_ascendant_faction_rebel_creature_handler_apprentice_huurton_camp_rebel_small_theater = Lair:new {
    mobiles = {{"tamed_huurton", 6}, {"apprentice_creature_handler", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_creature_handler_apprentice_huurton_camp_rebel_small_theater", force_ascendant_faction_rebel_creature_handler_apprentice_huurton_camp_rebel_small_theater)

force_ascendant_faction_rebel_creature_handler_apprentice_razor_cat_camp_rebel_small_theater = Lair:new {
    mobiles = {{"tamed_razor_cat", 6}, {"apprentice_creature_handler", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_creature_handler_apprentice_razor_cat_camp_rebel_small_theater", force_ascendant_faction_rebel_creature_handler_apprentice_razor_cat_camp_rebel_small_theater)

force_ascendant_faction_rebel_network_leader_camp_rebel_medium_theater = Lair:new {
    mobiles = {{"rebel_network_leader", 12}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_network_leader_camp_rebel_medium_theater", force_ascendant_faction_rebel_network_leader_camp_rebel_medium_theater)

force_ascendant_faction_rebel_patrol_camp_rebel_small_theater = Lair:new {
    mobiles = {{"rebel_scout", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_patrol_camp_rebel_small_theater", force_ascendant_faction_rebel_patrol_camp_rebel_small_theater)

force_ascendant_faction_rebel_specforce_base2_rebel_large_theater = Lair:new {
    mobiles = {{"specforce_procurement_specialist", 5}, {"specforce_marine", 5}, {"specforce_technician", 5}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_rebel_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_specforce_base2_rebel_large_theater", force_ascendant_faction_rebel_specforce_base2_rebel_large_theater)

force_ascendant_faction_rebel_base3_rebel_large_theater = Lair:new {
    mobiles = {{"rebel_sergeant", 5}, {"rebel_corporal", 3}, {"rebel_trooper", 4}, {"rebel_sergeant_major", 3}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_rebel_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_base3_rebel_large_theater", force_ascendant_faction_rebel_base3_rebel_large_theater)

force_ascendant_faction_rebel_patrol_camp3_rebel_small_theater = Lair:new {
    mobiles = {{"rebel_trooper", 6}, {"rebel_sergeant", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_patrol_camp3_rebel_small_theater", force_ascendant_faction_rebel_patrol_camp3_rebel_small_theater)

force_ascendant_faction_rebel_sgt_major_camp_rebel_medium_theater = Lair:new {
    mobiles = {{"rebel_sergeant", 4}, {"rebel_corporal", 5}, {"rebel_sergeant_major", 3}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_sgt_major_camp_rebel_medium_theater", force_ascendant_faction_rebel_sgt_major_camp_rebel_medium_theater)

force_ascendant_faction_rebel_base2_rebel_large_theater = Lair:new {
    mobiles = {{"rebel_corporal", 5}, {"rebel_trooper", 5}, {"rebel_medic", 2}, {"rebel_second_lieutenant", 3}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_rebel_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_base2_rebel_large_theater", force_ascendant_faction_rebel_base2_rebel_large_theater)

force_ascendant_faction_rebel_army_captain_camp_rebel_medium_theater = Lair:new {
    mobiles = {{"rebel_first_lieutenant", 3}, {"rebel_sergeant", 3}, {"rebel_trooper", 4}, {"rebel_army_captain", 2}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_army_captain_camp_rebel_medium_theater", force_ascendant_faction_rebel_army_captain_camp_rebel_medium_theater)

force_ascendant_faction_rebel_base_rebel_large_theater = Lair:new {
    mobiles = {{"rebel_first_lieutenant", 4}, {"rebel_sergeant", 3}, {"rebel_trooper", 5}, {"rebel_major", 3}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_rebel_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_base_rebel_large_theater", force_ascendant_faction_rebel_base_rebel_large_theater)

force_ascendant_faction_rebel_specforce_camp_rebel_large_theater = Lair:new {
    mobiles = {{"rebel_specforce_pathfinder", 5}, {"senior_specforce_pathfinder", 10}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_rebel_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_specforce_camp_rebel_large_theater", force_ascendant_faction_rebel_specforce_camp_rebel_large_theater)

force_ascendant_faction_rebel_specforce_camp_rebel_small_theater = Lair:new {
    mobiles = {{"specforce_wilderness_operative", 5}, {"senior_specforce_wilderness_fighter", 2}, {"senior_specforce_wilderness_scout", 2}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_specforce_camp_rebel_small_theater", force_ascendant_faction_rebel_specforce_camp_rebel_small_theater)

force_ascendant_faction_rebel_specforce_camp2_rebel_large_theater = Lair:new {
    mobiles = {{"specforce_marine", 8}, {"specforce_heavy_weapons_specialist", 3}, {"senior_specforce_marine", 2}, {"senior_specforce_heavy_weapons_specialist", 2}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_rebel_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_specforce_camp2_rebel_large_theater", force_ascendant_faction_rebel_specforce_camp2_rebel_large_theater)

force_ascendant_faction_rebel_specforce_camp2_rebel_small_theater = Lair:new {
    mobiles = {{"specforce_infiltrator", 7}, {"senior_specforce_infiltrator", 2}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_rebel_specforce_camp2_rebel_small_theater", force_ascendant_faction_rebel_specforce_camp2_rebel_small_theater)

force_ascendant_faction_dark_jedi_master_neutral_none = Lair:new {
    mobiles = {{"force_ascendant_mission_dark_jedi_master", 3}},
    spawnLimit = 3,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/tangible/jedi/power_shrine.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_dark_jedi_master_neutral_none", force_ascendant_faction_dark_jedi_master_neutral_none)

force_ascendant_faction_dark_jedi_knight_neutral_none = Lair:new {
    mobiles = {{"dark_jedi_knight", 3}},
    spawnLimit = 3,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/tangible/jedi/power_shrine.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_dark_jedi_knight_neutral_none", force_ascendant_faction_dark_jedi_knight_neutral_none)

force_ascendant_faction_imperial_civil_patrolman_camp_imperial_small_theater = Lair:new {
    mobiles = {{"civilian_patrolman", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_civil_patrolman_camp_imperial_small_theater", force_ascendant_faction_imperial_civil_patrolman_camp_imperial_small_theater)

force_ascendant_faction_imperial_civil_patrol_sergeant_camp_imperial_small_theater = Lair:new {
    mobiles = {{"civil_patrol_corporal", 6}, {"civil_patrol_sergeant", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_civil_patrol_sergeant_camp_imperial_small_theater", force_ascendant_faction_imperial_civil_patrol_sergeant_camp_imperial_small_theater)

force_ascendant_faction_imperial_civil_patrol_captain_camp_imperial_small_theater = Lair:new {
    mobiles = {{"civil_patrol_sergeant", 3}, {"civil_patrol_corporal", 4}, {"civil_patrol_captain", 2}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_civil_patrol_captain_camp_imperial_small_theater", force_ascendant_faction_imperial_civil_patrol_captain_camp_imperial_small_theater)

force_ascendant_faction_imperial_civil_patrol_commander_camp_imperial_small_theater = Lair:new {
    mobiles = {{"civil_patrol_sergeant", 3}, {"civil_patrol_corporal", 4}, {"civil_patrol_commander", 2}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_civil_patrol_commander_camp_imperial_small_theater", force_ascendant_faction_imperial_civil_patrol_commander_camp_imperial_small_theater)

force_ascendant_faction_imperial_cadet_camp_imperial_small_theater = Lair:new {
    mobiles = {{"imperial_cadet", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_cadet_camp_imperial_small_theater", force_ascendant_faction_imperial_cadet_camp_imperial_small_theater)

force_ascendant_faction_imperial_cadet_senior_camp_imperial_small_theater = Lair:new {
    mobiles = {{"imperial_senior_cadet", 12}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_cadet_senior_camp_imperial_small_theater", force_ascendant_faction_imperial_cadet_senior_camp_imperial_small_theater)

force_ascendant_faction_imperial_cadet_squadleader_camp_imperial_small_theater = Lair:new {
    mobiles = {{"imperial_senior_cadet", 5}, {"imperial_cadet", 5}, {"imperial_cadet_squadleader", 5}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_imperial_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_cadet_squadleader_camp_imperial_small_theater", force_ascendant_faction_imperial_cadet_squadleader_camp_imperial_small_theater)

force_ascendant_faction_imperial_probot_handler_drone_camp_imperial_small_theater = Lair:new {
    mobiles = {{"imperial_probe_drone", 6}, {"droid_corps_junior_technician", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_probot_handler_drone_camp_imperial_small_theater", force_ascendant_faction_imperial_probot_handler_drone_camp_imperial_small_theater)

force_ascendant_faction_imperial_spec_non_com_camp_imperial_small_theater = Lair:new {
    mobiles = {{"specialist_noncom", 9}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_spec_non_com_camp_imperial_small_theater", force_ascendant_faction_imperial_spec_non_com_camp_imperial_small_theater)

force_ascendant_faction_imperial_command_security_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"command_security_guard", 12}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_command_security_camp_imperial_medium_theater", force_ascendant_faction_imperial_command_security_camp_imperial_medium_theater)

force_ascendant_faction_imperial_small_base_imperial_small_theater = Lair:new {
    mobiles = {{"imperial_noncom", 5}, {"imperial_trooper", 4}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_small_base_imperial_small_theater", force_ascendant_faction_imperial_small_base_imperial_small_theater)

force_ascendant_faction_imperial_large2_base_imperial_large_theater = Lair:new {
    mobiles = {{"imperial_trooper", 6}, {"imperial_private", 5}, {"imperial_sergeant", 4}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_imperial_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_large2_base_imperial_large_theater", force_ascendant_faction_imperial_large2_base_imperial_large_theater)

force_ascendant_faction_imperial_mission_engineer_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"special_missions_engineer", 12}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_mission_engineer_camp_imperial_medium_theater", force_ascendant_faction_imperial_mission_engineer_camp_imperial_medium_theater)

force_ascendant_faction_imperial_sergeant_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"imperial_corporal", 5}, {"imperial_trooper", 4}, {"imperial_sergeant", 3}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_sergeant_camp_imperial_medium_theater", force_ascendant_faction_imperial_sergeant_camp_imperial_medium_theater)

force_ascendant_faction_imperial_large_base_imperial_small_theater = Lair:new {
    mobiles = {{"imperial_sergeant", 3}, {"imperial_corporal", 4}, {"imperial_master_sergeant", 2}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_large_base_imperial_small_theater", force_ascendant_faction_imperial_large_base_imperial_small_theater)

force_ascendant_faction_imperial_staff_cpl_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"imperial_staff_corporal", 12}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_staff_cpl_camp_imperial_medium_theater", force_ascendant_faction_imperial_staff_cpl_camp_imperial_medium_theater)

force_ascendant_faction_imperial_staff_sergeant_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"imperial_staff_sergeant", 12}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_staff_sergeant_camp_imperial_medium_theater", force_ascendant_faction_imperial_staff_sergeant_camp_imperial_medium_theater)

force_ascendant_faction_imperial_sgt_major_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"imperial_sergeant", 3}, {"imperial_corporal", 4}, {"imperial_trooper", 3}, {"imperial_sergeant_major", 2}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_sgt_major_camp_imperial_medium_theater", force_ascendant_faction_imperial_sgt_major_camp_imperial_medium_theater)

force_ascendant_faction_imperial_1st_lieutenant_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"imperial_sergeant", 5}, {"imperial_trooper", 4}, {"imperial_first_lieutenant", 3}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_1st_lieutenant_camp_imperial_medium_theater", force_ascendant_faction_imperial_1st_lieutenant_camp_imperial_medium_theater)

force_ascendant_faction_imperial_outpost_imperial_large_theater = Lair:new {
    mobiles = {{"imperial_second_lieutenant", 5}, {"imperial_private", 7}, {"imperial_first_lieutenant", 3}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_imperial_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_outpost_imperial_large_theater", force_ascendant_faction_imperial_outpost_imperial_large_theater)

force_ascendant_faction_imperial_outpost_imperial_small_theater = Lair:new {
    mobiles = {{"imperial_private", 5}, {"imperial_second_lieutenant", 4}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_outpost_imperial_small_theater", force_ascendant_faction_imperial_outpost_imperial_small_theater)

force_ascendant_faction_imperial_major_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"imperial_first_lieutenant", 3}, {"imperial_sergeant", 3}, {"imperial_corporal", 3}, {"imperial_major", 3}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_major_camp_imperial_medium_theater", force_ascendant_faction_imperial_major_camp_imperial_medium_theater)

force_ascendant_faction_imperial_warrant_officer_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"imperial_warrant_officer_ii", 7}, {"imperial_warrant_officer_i", 5}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_warrant_officer_camp_imperial_medium_theater", force_ascendant_faction_imperial_warrant_officer_camp_imperial_medium_theater)

force_ascendant_faction_imperial_compforce_trooper_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"compforce_trooper", 9}, {"veteran_compforce_trooper", 3}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_compforce_trooper_camp_imperial_medium_theater", force_ascendant_faction_imperial_compforce_trooper_camp_imperial_medium_theater)

force_ascendant_faction_imperial_scout_trooper_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"scout_trooper", 12}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_scout_trooper_camp_imperial_medium_theater", force_ascendant_faction_imperial_scout_trooper_camp_imperial_medium_theater)

force_ascendant_faction_imperial_stormtrooper_camp_imperial_medium_theater = Lair:new {
    mobiles = {{"stormtrooper_rifleman", 3}, {"stormtrooper_bombardier", 4}, {"stormtrooper", 5}},
    spawnLimit = 12,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_stormtrooper_camp_imperial_medium_theater", force_ascendant_faction_imperial_stormtrooper_camp_imperial_medium_theater)

force_ascendant_faction_imperial_stormtrooper_camp_imperial_small_theater = Lair:new {
    mobiles = {{"stormtrooper", 6}, {"stormtrooper_squad_leader", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_stormtrooper_camp_imperial_small_theater", force_ascendant_faction_imperial_stormtrooper_camp_imperial_small_theater)

force_ascendant_faction_imperial_stormtrooper_camp2_imperial_small_theater = Lair:new {
    mobiles = {{"stormtrooper_sniper", 3}, {"stormtrooper", 3}, {"stormtrooper_commando", 3}},
    spawnLimit = 9,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/military/pirate_warehouse.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_stormtrooper_camp2_imperial_small_theater", force_ascendant_faction_imperial_stormtrooper_camp2_imperial_small_theater)

force_ascendant_faction_imperial_stormtrooper_camp_imperial_large_theater = Lair:new {
    mobiles = {{"stormtrooper_colonel", 3}, {"stormtrooper_groupleader", 4}, {"stormtrooper", 5}, {"stormtrooper_captain", 3}},
    spawnLimit = 15,
    buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
    missionBuilding = "object/building/general/bunker_imperial_01.iff",
    mobType = "npc", buildingType = "none"
}
addLairTemplate("force_ascendant_faction_imperial_stormtrooper_camp_imperial_large_theater", force_ascendant_faction_imperial_stormtrooper_camp_imperial_large_theater)
