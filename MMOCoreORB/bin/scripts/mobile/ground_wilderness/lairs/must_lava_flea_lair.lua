local must_lava_flea_lair = Lair:new {
	mobiles = {{"vlu_wild_lava_flea",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_lava_flea.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_lava_flea.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_lava_flea.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_lava_flea.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_lava_flea.iff"},
}

addLairTemplate("vlu_wild_must_lava_flea_lair", must_lava_flea_lair)
