local must_phantom_bandits = Lair:new {
	mobiles = {{"vlu_wild_mustafarian_phantom_bandit", 1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_must_phantom_bandits", must_phantom_bandits)
