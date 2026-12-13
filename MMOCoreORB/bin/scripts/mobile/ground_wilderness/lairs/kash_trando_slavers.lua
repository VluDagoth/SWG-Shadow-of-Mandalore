local kash_trando_slavers = Lair:new {
	mobiles = {{"vlu_wild_ep3_trando_slavemaster_01",1},{"vlu_wild_ep3_trando_slavemaster_02",1},{"vlu_wild_ep3_trando_slaver",2}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_kash_trando_slavers", kash_trando_slavers)
