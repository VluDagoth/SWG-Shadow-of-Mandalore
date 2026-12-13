-- Reuse registered, client-supported lairs for Mandalore's ordinary
-- neutral destroy missions. The selected wildlife already appears in the
-- planet's frontier encounter pools; this does not alter those world spawns.
mandalore_destroy_missions = {
	minLevelCeiling = 20,
	lairSpawns = {
		{
			lairTemplateName = "tatooine_dewback_lesser_lair_neutral_small",
			minDifficulty = 5,
			maxDifficulty = 12,
			size = 25,
		},
		{
			lairTemplateName = "lok_gurk_lair_neutral_small",
			minDifficulty = 10,
			maxDifficulty = 18,
			size = 25,
		},
		{
			lairTemplateName = "dantooine_voritor_lair_neutral_medium",
			minDifficulty = 20,
			maxDifficulty = 24,
			size = 25,
		},
		{
			lairTemplateName = "dantooine_piket_longhorn_lair_neutral_medium",
			minDifficulty = 30,
			maxDifficulty = 37,
			size = 30,
		},
		{
			lairTemplateName = "dantooine_graul_lair_neutral_medium",
			minDifficulty = 28,
			maxDifficulty = 32,
			size = 35,
		},
	},
}

addDestroyMissionGroup("mandalore_destroy_missions", mandalore_destroy_missions)
