force_ascendant_imperial_atat_rebel_destroy = Lair:new {
	mobiles = {
		{"imperial_colonel", 1},
		{"stormtrooper_commando", 2},
		{"stormtrooper", 4},
	},
	spawnLimit = 7,
	buildingsVeryEasy = {"object/building/player/force_ascendant_mission_atat.iff"},
	buildingsEasy = {"object/building/player/force_ascendant_mission_atat.iff"},
	buildingsMedium = {"object/building/player/force_ascendant_mission_atat.iff"},
	buildingsHard = {"object/building/player/force_ascendant_mission_atat.iff"},
	buildingsVeryHard = {"object/building/player/force_ascendant_mission_atat.iff"},
	missionBuilding = "object/tangible/lair/base/objective_banner_imperial.iff",
	mobType = "npc",
	buildingType = "theater",
	faction = "imperial",
}

addLairTemplate("force_ascendant_imperial_atat_rebel_destroy", force_ascendant_imperial_atat_rebel_destroy)
