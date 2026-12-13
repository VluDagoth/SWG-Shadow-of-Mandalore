-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
taanab_grassland_nerf_herd = Lair:new {
	mobiles = {{"nerf_grassland",1},{"nerf_female",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	buildingType = "none",
}

addLairTemplate("taanab_grassland_nerf_herd", taanab_grassland_nerf_herd)
