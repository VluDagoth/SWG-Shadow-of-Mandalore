mandalore_death_watch_wilderness = {
	lairSpawns = {
		{
			lairTemplateName = "mandalore_death_watch_patrol",
			spawnLimit = 24,
			minDifficulty = 350, maxDifficulty = 350,
			numberToSpawn = 0,
			-- World areas compete by total weight: 30 versus nine existing.
			weighting = 30,
			size = 25,
		},
	},
}
addSpawnGroup("mandalore_death_watch_wilderness", mandalore_death_watch_wilderness)
