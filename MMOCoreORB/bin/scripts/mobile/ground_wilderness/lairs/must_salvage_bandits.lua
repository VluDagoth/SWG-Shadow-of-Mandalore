local must_salvage_bandits = Lair:new {
	mobiles = {{"vlu_wild_mustafarian_salvage_bandit", 6},{"vlu_wild_mustafarian_salvage_bandit_leader", 1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_must_salvage_bandits", must_salvage_bandits)
