local must_tulrus_lair = Lair:new {
	mobiles = {{"vlu_wild_tulrus",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_tulrus.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_tulrus.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_tulrus.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_tulrus.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_tulrus.iff"},
}

addLairTemplate("vlu_wild_must_tulrus_lair", must_tulrus_lair)
