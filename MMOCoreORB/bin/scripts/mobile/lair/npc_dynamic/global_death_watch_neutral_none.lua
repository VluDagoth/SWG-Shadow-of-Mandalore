global_death_watch_neutral_none = Lair:new {
	mobiles = {
		{"death_watch_bloodguard", 1},
		{"death_watch_wraith", 1},
		{"death_watch_ghost", 2},
		{"death_watch_battle_droid", 2}
	},
	spawnLimit = 9,
	buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {}, buildingsHard = {}, buildingsVeryHard = {},
	mobType = "npc", buildingType = "none"
}
addLairTemplate("global_death_watch_neutral_none", global_death_watch_neutral_none)
