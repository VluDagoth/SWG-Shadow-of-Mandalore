local kash_webweaver_stalker_lair = Lair:new {
	mobiles = {{"vlu_wild_webweaver_stalker",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_web.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_web.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_web.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_web.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_web.iff"},
}

addLairTemplate("vlu_wild_kash_webweaver_stalker_lair", kash_webweaver_stalker_lair)
