-- At fixed difficulty350 the native dynamic pack algorithm produces six NPCs:
-- spawnLimit21 / 3 plus (difficultyTier0 - 2) / 2 = 6.
mandalore_death_watch_patrol = Lair:new {
	mobiles = {
		{"mandalore_death_watch_bloodguard", 1},
		{"mandalore_death_watch_wraith", 2},
		{"mandalore_death_watch_ghost", 3},
	},
	spawnLimit = 21,
	buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {},
	buildingsHard = {}, buildingsVeryHard = {},
	mobType = "npc", buildingType = "none",
}
addLairTemplate("mandalore_death_watch_patrol", mandalore_death_watch_patrol)
