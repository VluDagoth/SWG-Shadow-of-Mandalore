local must_tanray_lair = Lair:new {
	mobiles = {{"vlu_wild_tanray",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_lava_lizard.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_lava_lizard.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_lava_lizard.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_lava_lizard.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_lava_lizard.iff"},
}

addLairTemplate("vlu_wild_must_tanray_lair", must_tanray_lair)
