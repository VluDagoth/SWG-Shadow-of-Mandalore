local kash_rodian_hunter_camp = Lair:new {
	mobiles = {{"vlu_wild_ep3_rryatt_lost_rodian_frantic_01",1},{"vlu_wild_ep3_rryatt_lost_rodian_deranged_01",1},{"vlu_wild_ep3_rryatt_lost_rodian_maddened_01",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/building/poi/endor_marauder_medium2.iff"},
	buildingsEasy = {"object/building/poi/endor_marauder_medium2.iff"},
	buildingsMedium = {"object/building/poi/endor_marauder_medium2.iff"},
	buildingsHard = {"object/building/poi/endor_marauder_medium2.iff"},
	buildingsVeryHard = {"object/building/poi/endor_marauder_medium2.iff"},
	mobType = "npc",
	buildingType = "theater"
}

addLairTemplate("vlu_wild_kash_rodian_hunter_camp", kash_rodian_hunter_camp)
