global_black_sun_high_value_neutral_none = Lair:new {
	mobiles = {
		{"mission_black_sun_assassin", 1},
		{"mission_black_sun_guard", 2},
		{"mission_black_sun_henchman", 2},
		{"mission_black_sun_thug", 3}
	},
	spawnLimit = 12,
	buildingsVeryEasy = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsEasy = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsMedium = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsHard = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/objective_power_generator.iff"},
	mobType = "npc"
}

addLairTemplate("global_black_sun_high_value_neutral_none", global_black_sun_high_value_neutral_none)
