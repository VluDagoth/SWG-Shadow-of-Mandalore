-- Dedicated area caps bound these packs; native per-template counters do not.
addSpawnGroup("vlu_hoth_wilderness", {
	lairSpawns = {
		{lairTemplateName = "vlu_hoth_wampa_pack", spawnLimit = -1,
		 minDifficulty = 1, maxDifficulty = 1, numberToSpawn = 0, weighting = 35, size = 25},
		{lairTemplateName = "vlu_hoth_tauntaun_herd", spawnLimit = -1,
		 minDifficulty = 1, maxDifficulty = 1, numberToSpawn = 0, weighting = 45, size = 25},
		{lairTemplateName = "vlu_hoth_smuggler_party", spawnLimit = -1,
		 minDifficulty = 1, maxDifficulty = 1, numberToSpawn = 0, weighting = 20, size = 25},
	},
})
