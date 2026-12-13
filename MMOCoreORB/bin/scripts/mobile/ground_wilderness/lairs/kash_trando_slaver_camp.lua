local kash_trando_slaver_camp = Lair:new {
	mobiles = {{"vlu_wild_ep3_trando_slavemaster_01",1},{"vlu_wild_ep3_trando_slavemaster_02",1},{"vlu_wild_ep3_trando_slaver",2}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/building/poi/yavin4_hutt_scavenger_camp_large2.iff"},
	buildingsEasy = {"object/building/poi/yavin4_hutt_scavenger_camp_large2.iff"},
	buildingsMedium = {"object/building/poi/yavin4_hutt_scavenger_camp_large2.iff"},
	buildingsHard = {"object/building/poi/yavin4_hutt_scavenger_camp_large2.iff"},
	buildingsVeryHard = {"object/building/poi/yavin4_hutt_scavenger_camp_large2.iff"},
	mobType = "npc",
	buildingType = "theater"
}

addLairTemplate("vlu_wild_kash_trando_slaver_camp", kash_trando_slaver_camp)
