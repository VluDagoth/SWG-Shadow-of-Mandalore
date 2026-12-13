-- High-level mission only. Do not add the level-155 boss to novice Peko lairs.
vlu_naboo_peko_peko_albatross_eyrie = Lair:new {
	mobiles = {{"giant_peko_peko", 1}},
	bossMobiles = {{"peko_peko_albatross", 1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/poi_all_lair_rocks_large.iff"},
	buildingsEasy = {"object/tangible/lair/base/poi_all_lair_rocks_large.iff"},
	buildingsMedium = {"object/tangible/lair/base/poi_all_lair_rocks_large.iff"},
	buildingsHard = {"object/tangible/lair/base/poi_all_lair_rocks_large.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/poi_all_lair_rocks_large.iff"},
}

addLairTemplate("vlu_naboo_peko_peko_albatross_eyrie", vlu_naboo_peko_peko_albatross_eyrie)
