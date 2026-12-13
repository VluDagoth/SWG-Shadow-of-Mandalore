webweaver = Creature:new {
	customName = "a webweaver",
	socialGroup = "spider_nightsister",
	faction = "spider_nightsister",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 19000,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,75,75,75,-1},
	meatType = "meat_insect",
	meatAmount = 400,
	hideType = "hide_scaley",
	hideAmount = 300,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 10,
	pvpBitmask = AGGRESSIVE + ENEMY + ATTACKABLE,
	creatureBitmask = PACK + HERD + KILLER + STALKER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,

	templates = {"object/mobile/webweaver.iff"},
	controlDeviceTemplate = "object/intangible/beast/bm_webweaver.iff",

	lootGroups = {

		{

			groups = {

				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}

			},

			lootChance = 750000

		},
		{
			groups = {
				{group = "vlu_tarkin_spiderclan_poi_webweaver", chance = 10000000},
			},
			lootChance = 2500000
		}
	},
	weapons = {},
	conversationTemplate = "",
	attacks = {
		{"creatureareableeding",""},
		{"mediumpoison",""},
		{"creatureareacombo",""}
	}
}

CreatureTemplates:addCreatureTemplate(webweaver, "webweaver")
