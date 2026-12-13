local kash_feral_wookiee_camp = Lair:new {
	mobiles = {{"vlu_wild_ep3_rryatt_feral_wookiee_01",2},{"vlu_wild_ep3_rryatt_feral_wookiee_02",2},{"vlu_wild_ep3_rryatt_feral_wookiee_03",2},{"vlu_wild_ep3_rryatt_feral_wookiee_04",2}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/building/poi/endor_dulok_large3.iff"},
	buildingsEasy = {"object/building/poi/endor_dulok_large3.iff"},
	buildingsMedium = {"object/building/poi/endor_dulok_large3.iff"},
	buildingsHard = {"object/building/poi/endor_dulok_large3.iff"},
	buildingsVeryHard = {"object/building/poi/endor_dulok_large3.iff"},
	mobType = "npc",
	buildingType = "theater"
}

addLairTemplate("vlu_wild_kash_feral_wookiee_camp", kash_feral_wookiee_camp)
