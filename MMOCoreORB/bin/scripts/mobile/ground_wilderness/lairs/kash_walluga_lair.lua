local kash_walluga_lair = Lair:new {
	mobiles = {{"vlu_wild_walluga",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_walluga.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_walluga.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_walluga.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_walluga.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_walluga.iff"},
}

addLairTemplate("vlu_wild_kash_walluga_lair", kash_walluga_lair)
