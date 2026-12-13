local kash_uller_lair = Lair:new {
	mobiles = {{"vlu_wild_uller",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_uller.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_uller.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_uller.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_uller.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_uller.iff"},
}

addLairTemplate("vlu_wild_kash_uller_lair", kash_uller_lair)
