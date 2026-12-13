-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
taanab_ambrian_staga_pack = Lair:new {
	mobiles = {{"ambrian_staga_male",1},{"ambrian_staga_female",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	buildingType = "none",
}

addLairTemplate("taanab_ambrian_staga_pack", taanab_ambrian_staga_pack)
