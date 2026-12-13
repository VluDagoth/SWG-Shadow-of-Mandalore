light_jedi_master = Creature:new {
	objectName = "",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	customName = "a Light Jedi Master",
	socialGroup = "light_jedi",
	faction = "",
	level = 291,
	chanceHit = 27.25,
	damageMin = 1800 * 8,
	damageMax = 3310 * 8,
	baseXp = 27849,
	baseHAM = 321000,
	baseHAMmax = 392000,
	armor = 3,
	resists = {90,90,90,90,90,90,90,90,-1},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = KILLER + STALKER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = { "light_jedi" },
	lootGroups = {
		{
			groups = {
				{group = "power_crystals", chance = 2500000},
				{group = "armor_attachments", chance = 1500000},
				{group = "clothing_attachments", chance = 3800000},
				{group = "named_color_crystals", chance = 200000},
				{group = "dark_jedi_common", chance = 2000000}
			},
			lootChance = 10000000
		},
		{
			-- The server's 3x global loot multiplier turns this 2 percent base
			-- chance into an effective 6 percent Quintessence drop chance.
			groups = {
				{group = "quintessence_color_crystal", chance = 10000000}
			},
			lootChance = 200000
		}
	},
	weapons = {"light_jedi_weapons"},
	conversationTemplate = "",
	attacks = merge(lightsabermaster,forcepowermaster)
}

CreatureTemplates:addCreatureTemplate(light_jedi_master, "light_jedi_master")
