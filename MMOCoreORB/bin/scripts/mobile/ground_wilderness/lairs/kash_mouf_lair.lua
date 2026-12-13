local kash_mouf_lair = Lair:new {
	mobiles = {{"vlu_wild_mouf",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_mouf.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_mouf.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_mouf.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_mouf.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_mouf.iff"},
}

addLairTemplate("vlu_wild_kash_mouf_lair", kash_mouf_lair)
