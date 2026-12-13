rori_meatlump_outcast = Creature:new {
	customName = "Meatlump Outcast",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "rori_meatlump",
	faction = "",
	level = 175,
	chanceHit = 28,
	damageMin = 9000,
	damageMax = 15000,
	baseXp = 45000,
	baseHAM = 425000,
	baseHAMmax = 550000,
	armor = 3,
	resists = {85,85,85,85,85,85,85,85,75},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 90,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + STALKER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {
		"object/mobile/dressed_garyn_raider_twk_female_01.iff",
		"object/mobile/dressed_garyn_raider_twk_male_01.iff",
		"object/mobile/dressed_desperado_bith_female_01.iff",
		"object/mobile/dressed_desperado_bith_male_01.iff",
		"object/mobile/dressed_cobral_thug_rodian_male_01.iff"
	},
	lootGroups = {
		{
			groups = {
				{group = "rarelootsystem", chance = 3500000},
				{group = "weapons_all", chance = 2500000},
				{group = "armor_attachments", chance = 2000000},
				{group = "clothing_attachments", chance = 2000000}
			},
			lootChance = 1500000
		}
	},
	weapons = {"pirate_weapons_heavy"},
	conversationTemplate = "",
	attacks = merge(brawlermaster,marksmanmaster,pistoleermaster,carbineermaster,forcewielder)
}

CreatureTemplates:addCreatureTemplate(rori_meatlump_outcast, "rori_meatlump_outcast")
