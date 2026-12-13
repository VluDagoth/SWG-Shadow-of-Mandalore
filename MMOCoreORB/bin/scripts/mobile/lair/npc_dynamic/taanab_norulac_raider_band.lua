-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
taanab_norulac_raider_band = Lair:new {
	mobiles = {{"norulac_raider", 1},{"norulac_raider_captain", 1},{"norulac_raider_commando", 1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("taanab_norulac_raider_band", taanab_norulac_raider_band)
