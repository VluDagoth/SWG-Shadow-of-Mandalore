local kash_chiss_poachers = Lair:new {
	mobiles = {{"vlu_wild_ep3_etyyy_chiss_poacher_hunter",1},{"vlu_wild_ep3_etyyy_chiss_poacher_smuggler",1},{"vlu_wild_ep3_etyyy_chiss_poacher_defender",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {},
	buildingsEasy = {},
	buildingsMedium = {},
	buildingsHard = {},
	buildingsVeryHard = {},
	mobType = "npc",
	buildingType = "none"
}

addLairTemplate("vlu_wild_kash_chiss_poachers", kash_chiss_poachers)
