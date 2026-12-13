force_ascendant_rebel_command_bunker_imperial_destroy = Lair:new {
	mobiles = {
		{"rebel_colonel", 1},
		{"rebel_sergeant", 3},
		{"rebel_trooper", 16},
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

addLairTemplate("force_ascendant_rebel_command_bunker_imperial_destroy", force_ascendant_rebel_command_bunker_imperial_destroy)
