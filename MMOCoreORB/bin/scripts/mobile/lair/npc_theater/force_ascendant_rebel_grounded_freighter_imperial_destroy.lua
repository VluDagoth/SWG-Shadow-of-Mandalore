force_ascendant_rebel_grounded_freighter_imperial_destroy = Lair:new {
	mobiles = {
		{"rebel_colonel", 1},
		{"rebel_commando", 2},
		{"rebel_trooper", 4},
	},
	spawnLimit = 7,
	buildingsVeryEasy = {"object/building/player/force_ascendant_mission_yt1300.iff"},
	buildingsEasy = {"object/building/player/force_ascendant_mission_yt1300.iff"},
	buildingsMedium = {"object/building/player/force_ascendant_mission_yt1300.iff"},
	buildingsHard = {"object/building/player/force_ascendant_mission_yt1300.iff"},
	buildingsVeryHard = {"object/building/player/force_ascendant_mission_yt1300.iff"},
	missionBuilding = "object/tangible/lair/base/objective_banner_rebel.iff",
	mobType = "npc",
	buildingType = "theater",
	faction = "rebel",
}

addLairTemplate("force_ascendant_rebel_grounded_freighter_imperial_destroy", force_ascendant_rebel_grounded_freighter_imperial_destroy)
