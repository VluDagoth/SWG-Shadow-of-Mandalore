local must_blistmok_lair = Lair:new {
	mobiles = {{"vlu_wild_blistmok",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_blistmok.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_blistmok.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_blistmok.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_blistmok.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_blistmok.iff"},
}

addLairTemplate("vlu_wild_must_blistmok_lair", must_blistmok_lair)
