local must_miners = Lair:new {
	mobiles = {{"vlu_wild_mustafarian_miner", 1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_must_miners", must_miners)
