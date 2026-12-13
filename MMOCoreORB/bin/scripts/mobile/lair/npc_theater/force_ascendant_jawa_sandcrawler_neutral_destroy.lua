force_ascendant_jawa_sandcrawler_neutral_destroy = Lair:new {
	mobiles = {
		{"jawa_henchman", 5}, {"jawa_thief", 3}, {"jawa_engineer", 2},
		{"jawa_protector", 3}, {"jawa_leader", 1},
	},
	spawnLimit = 14,
	buildingsVeryEasy = {"object/building/player/force_ascendant_mission_sandcrawler.iff"},
	buildingsEasy = {"object/building/player/force_ascendant_mission_sandcrawler.iff"},
	buildingsMedium = {"object/building/player/force_ascendant_mission_sandcrawler.iff"},
	buildingsHard = {"object/building/player/force_ascendant_mission_sandcrawler.iff"},
	buildingsVeryHard = {"object/building/player/force_ascendant_mission_sandcrawler.iff"},
	missionBuilding = "object/tangible/lair/base/objective_power_generator.iff",
	mobType = "npc",
	buildingType = "theater",
}
addLairTemplate("force_ascendant_jawa_sandcrawler_neutral_destroy", force_ascendant_jawa_sandcrawler_neutral_destroy)
