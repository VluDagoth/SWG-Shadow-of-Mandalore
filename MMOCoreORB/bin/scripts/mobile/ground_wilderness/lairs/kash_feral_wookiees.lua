local kash_feral_wookiees = Lair:new {
	mobiles = {{"vlu_wild_ep3_rryatt_feral_wookiee_01",2},{"vlu_wild_ep3_rryatt_feral_wookiee_02",2},{"vlu_wild_ep3_rryatt_feral_wookiee_03",2},{"vlu_wild_ep3_rryatt_feral_wookiee_04",2}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_kash_feral_wookiees", kash_feral_wookiees)
