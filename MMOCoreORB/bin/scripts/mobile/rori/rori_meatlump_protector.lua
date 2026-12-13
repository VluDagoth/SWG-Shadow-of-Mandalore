rori_meatlump_protector = Creature:new {
	customName = "Meatlump Protector",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "rori_meatlump",
	faction = "",
	level = 525,
	chanceHit = 525,
	damageMin = 40000,
	damageMax = 60000,
	baseXp = 150000,
	baseHAM = 16000000,
	baseHAMmax = 16000000,
	armor = 3,
	resists = {99,99,99,99,99,90,99,99,99},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 100,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + STALKER + HEALER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,
	scale = 1.25,

	templates = {
		"object/mobile/dressed_black_sun_guard.iff",
		"object/mobile/dressed_black_sun_henchman.iff",
		"object/mobile/dressed_brigade_marine_trandoshan_male_01.iff"
	},
	lootGroups = {
		{
			groups = {
				{group = "power_crystals", chance = 2500000},
				{group = "rarelootsystem", chance = 2500000},
				{group = "weapons_all", chance = 2000000},
				{group = "armor_attachments", chance = 1500000},
				{group = "clothing_attachments", chance = 1500000}
			},
			lootChance = 3500000
		},
		{
			groups = {
				{group = "meatlump_protector_hammer", chance = 10000000}
			},
			lootChance = 10000000
		}
	},
	weapons = {"pirate_weapons_heavy"},
	conversationTemplate = "",
	attacks = merge(bountyhuntermaster,marksmanmaster,brawlermaster,swordsmanmaster,pistoleermaster,fencermaster,pikemanmaster,riflemanmaster,carbineermaster,forcepowermaster)
}

CreatureTemplates:addCreatureTemplate(rori_meatlump_protector, "rori_meatlump_protector")
