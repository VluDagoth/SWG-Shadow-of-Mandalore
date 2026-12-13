force_ascendant_imperial_elite_operations_bunker_rebel_destroy = Lair:new {
	mobiles = {
		{"fbase_stormtrooper_rifleman_extreme", 5},
		{"fbase_stormtrooper_sniper_extreme", 2},
		{"fbase_stormtrooper_captain_extreme", 3},
		{"fbase_storm_commando_extreme", 3},
		{"fbase_elite_dark_trooper_extreme", 2},
		{"fbase_stormtrooper_medic_extreme", 2},
		{"force_ascendant_imperial_elite_high_general", 1},
		{"force_ascendant_imperial_bunker_dark_jedi_knight", 2},
	},
	spawnLimit = 20,
	buildingsVeryEasy = {"object/building/general/bunker_imperial_01.iff"},
	buildingsEasy = {"object/building/general/bunker_imperial_01.iff"},
	buildingsMedium = {"object/building/general/bunker_imperial_01.iff"},
	buildingsHard = {"object/building/general/bunker_imperial_01.iff"},
	buildingsVeryHard = {"object/building/general/bunker_imperial_01.iff"},
	missionBuilding = "object/tangible/lair/base/objective_banner_imperial.iff",
	mobType = "npc",
	buildingType = "theater",
	faction = "imperial",
}

addLairTemplate("force_ascendant_imperial_elite_operations_bunker_rebel_destroy", force_ascendant_imperial_elite_operations_bunker_rebel_destroy)
