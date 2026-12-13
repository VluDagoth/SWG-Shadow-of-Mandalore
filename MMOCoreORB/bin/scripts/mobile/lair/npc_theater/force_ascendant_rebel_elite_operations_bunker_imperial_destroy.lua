force_ascendant_rebel_elite_operations_bunker_imperial_destroy = Lair:new {
	mobiles = {
		{"fbase_rebel_soldier_extreme", 4},
		{"fbase_rebel_rifleman_extreme", 2},
		{"fbase_rebel_army_captain_extreme", 2},
		{"fbase_rebel_commando_extreme", 3},
		{"fbase_rebel_elite_heavy_trooper_extreme", 2},
		{"fbase_rebel_grenadier_extreme", 2},
		{"sith_hunter_trooper", 2},
		{"force_ascendant_rebel_elite_high_general", 1},
		{"light_jedi_knight", 2},
	},
	spawnLimit = 20,
	buildingsVeryEasy = {"object/building/general/bunker_rebel_01.iff"},
	buildingsEasy = {"object/building/general/bunker_rebel_01.iff"},
	buildingsMedium = {"object/building/general/bunker_rebel_01.iff"},
	buildingsHard = {"object/building/general/bunker_rebel_01.iff"},
	buildingsVeryHard = {"object/building/general/bunker_rebel_01.iff"},
	missionBuilding = "object/tangible/lair/base/objective_banner_rebel.iff",
	mobType = "npc",
	buildingType = "theater",
	faction = "rebel",
}

addLairTemplate("force_ascendant_rebel_elite_operations_bunker_imperial_destroy", force_ascendant_rebel_elite_operations_bunker_imperial_destroy)
