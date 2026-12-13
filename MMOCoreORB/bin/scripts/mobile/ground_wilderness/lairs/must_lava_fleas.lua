local must_lava_fleas = Lair:new {
	mobiles = {{"vlu_wild_lava_flea",2},{"vlu_wild_minor_lava_flea",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	buildingType = "none",
}

addLairTemplate("vlu_wild_must_lava_fleas", must_lava_fleas)
