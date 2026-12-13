local kash_chiss_poacher_camp = Lair:new {
	mobiles = {{"vlu_wild_ep3_etyyy_chiss_poacher_hunter",1},{"vlu_wild_ep3_etyyy_chiss_poacher_smuggler",1},{"vlu_wild_ep3_etyyy_chiss_poacher_defender",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/building/poi/endor_marauder_large1.iff"},
	buildingsEasy = {"object/building/poi/endor_marauder_large1.iff"},
	buildingsMedium = {"object/building/poi/endor_marauder_large1.iff"},
	buildingsHard = {"object/building/poi/endor_marauder_large1.iff"},
	buildingsVeryHard = {"object/building/poi/endor_marauder_large1.iff"},
	mobType = "npc",
	buildingType = "theater"
}

addLairTemplate("vlu_wild_kash_chiss_poacher_camp", kash_chiss_poacher_camp)
