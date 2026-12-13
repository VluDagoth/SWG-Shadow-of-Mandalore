force_ascendant_imperial_command_bunker_rebel_destroy = Lair:new {
	mobiles = {
		{"imperial_colonel", 1},
		{"stormtrooper_squad_leader", 3},
		{"stormtrooper", 16},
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

addLairTemplate("force_ascendant_imperial_command_bunker_rebel_destroy", force_ascendant_imperial_command_bunker_rebel_destroy)
