rori_meatlump_initiate = Creature:new {
	customName = "Meatlump Initiate",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "rori_meatlump",
	faction = "",
	level = 125,
	chanceHit = 18,
	damageMin = 6500,
	damageMax = 10500,
	baseXp = 30000,
	baseHAM = 225000,
	baseHAMmax = 300000,
	armor = 2,
	resists = {75,75,75,75,75,75,75,75,65},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 80,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {
		"object/mobile/dressed_cobral_mugger_human_male_01.iff",
		"object/mobile/dressed_cobral_mugger_human_female_01.iff",
		"object/mobile/dressed_criminal_thug_zabrak_male_01.iff",
		"object/mobile/dressed_criminal_thug_zabrak_female_01.iff",
		"object/mobile/dressed_hooligan_rodian_male_01.iff"
	},
	lootGroups = {
		{
			groups = {
				{group = "rarelootsystem", chance = 2500000},
				{group = "weapons_all", chance = 2500000},
				{group = "armor_attachments", chance = 2500000},
				{group = "clothing_attachments", chance = 2500000}
			},
			lootChance = 1000000
		}
	},
	weapons = {"pirate_weapons_heavy"},
	conversationTemplate = "",
	attacks = merge(brawlermid,marksmanmid,forcewielder)
}

CreatureTemplates:addCreatureTemplate(rori_meatlump_initiate, "rori_meatlump_initiate")
