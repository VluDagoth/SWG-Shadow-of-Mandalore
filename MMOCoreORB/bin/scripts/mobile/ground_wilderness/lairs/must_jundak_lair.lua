local must_jundak_lair = Lair:new {
	mobiles = {{"vlu_wild_jundak",1}},
	spawnLimit = 15,
	buildingsVeryEasy = {"object/tangible/lair/base/lair_lava_monster.iff"},
	buildingsEasy = {"object/tangible/lair/base/lair_lava_monster.iff"},
	buildingsMedium = {"object/tangible/lair/base/lair_lava_monster.iff"},
	buildingsHard = {"object/tangible/lair/base/lair_lava_monster.iff"},
	buildingsVeryHard = {"object/tangible/lair/base/lair_lava_monster.iff"},
}

addLairTemplate("vlu_wild_must_jundak_lair", must_jundak_lair)
