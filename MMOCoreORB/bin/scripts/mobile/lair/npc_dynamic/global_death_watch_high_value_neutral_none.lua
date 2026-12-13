global_death_watch_high_value_neutral_none = Lair:new {
	mobiles = {
		{"mission_death_watch_bloodguard", 1},
		{"mission_death_watch_ghost", 1},
		{"mission_death_watch_wraith", 2},
		{"mission_death_watch_s_battle_droid", 2}
	},
	spawnLimit = 10,
	buildingsVeryEasy = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsEasy = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsMedium = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsHard = {"object/tangible/lair/base/objective_power_generator.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/objective_power_generator.iff"},
	mobType = "npc"
}

addLairTemplate("global_death_watch_high_value_neutral_none", global_death_watch_high_value_neutral_none)
