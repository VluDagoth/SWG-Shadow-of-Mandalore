local must_xandank_lair = Lair:new {
	mobiles = {{"vlu_wild_xandank",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_xandank.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_xandank.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_xandank.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_xandank.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_xandank.iff"},
}

addLairTemplate("vlu_wild_must_xandank_lair", must_xandank_lair)
