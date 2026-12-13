-- A deliberately low-weight, tightly capped selection of the galaxy's rarest
-- natural encounters. Region no-spawn rules still take precedence.
global_rare_mobs = {
	lairSpawns = {
		{lairTemplateName = "endor_gorax_neutral_none", spawnLimit = 1, minDifficulty = 131, maxDifficulty = 300, numberToSpawn = 0, weighting = 1, size = 35},
		{lairTemplateName = "tatooine_giant_canyon_krayt_dragon_pack_neutral_none", spawnLimit = 1, minDifficulty = 120, maxDifficulty = 180, numberToSpawn = 0, weighting = 1, size = 40},
		{lairTemplateName = "dathomir_rancor_ancient_bull_pack_neutral_none", spawnLimit = 1, minDifficulty = 90, maxDifficulty = 140, numberToSpawn = 0, weighting = 1, size = 35},
		{lairTemplateName = "dantooine_graul_ancient_pack_neutral_none", spawnLimit = 1, minDifficulty = 85, maxDifficulty = 130, numberToSpawn = 0, weighting = 1, size = 30},
		{lairTemplateName = "endor_arachne_queen_lair_neutral_small", spawnLimit = 1, minDifficulty = 63, maxDifficulty = 110, numberToSpawn = 0, weighting = 1, size = 25},
		{lairTemplateName = "lok_kimogilla_giant_dune_neutral_none", spawnLimit = 1, minDifficulty = 80, maxDifficulty = 130, numberToSpawn = 0, weighting = 1, size = 35}
	}
}
addSpawnGroup("global_rare_mobs", global_rare_mobs)
