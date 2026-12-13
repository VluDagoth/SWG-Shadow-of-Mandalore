local kash_rodian_hunters = Lair:new {
	mobiles = {{"vlu_wild_ep3_rryatt_lost_rodian_frantic_01",1},{"vlu_wild_ep3_rryatt_lost_rodian_deranged_01",1},{"vlu_wild_ep3_rryatt_lost_rodian_maddened_01",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_kash_rodian_hunters", kash_rodian_hunters)
