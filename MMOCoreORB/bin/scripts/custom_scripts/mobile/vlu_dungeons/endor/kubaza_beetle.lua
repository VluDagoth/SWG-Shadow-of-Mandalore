kubaza_beetle = Creature:new {
	customName = "a kubaza beetle",
	socialGroup = "korga_tribe",
	faction = "korga_tribe",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 1257,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,-1,75,75,85,75,-1},
	meatType = "meat_insect",
	meatAmount = 60,
	hideType = "hide_scaley",
	hideAmount = 60,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + STALKER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,

	templates = {"object/mobile/som/kubaza_beetle.iff"},
	controlDeviceTemplate = "object/intangible/pet/kubaza_beetle.iff",

	lootGroups = {

		{

			groups = {

				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}

			},

			lootChance = 750000

		},
		{
			groups = {
				{group = "vlu_tarkin_korga_cave_kubaza_beetle", chance = 10000000},
			},
			lootChance = 500000
		}
	},
	weapons = {},
	conversationTemplate = "",
	attacks = {
		{"",""},
		{"mediumpoison",""}
	}
}

CreatureTemplates:addCreatureTemplate(kubaza_beetle, "kubaza_beetle")
