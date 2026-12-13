nightsister_ascendant = Creature:new {
	customName = "a Nightsister Ascendant",
	socialGroup = "mercenary",
	faction = "",
	level = 300,
	chanceHit = 14.0,
	damageMin = 643 * 8,
	damageMax = 1011 * 8,
	baseXp = 25000,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {165,145,165,75,75,75,75,75,165},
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
	creatureBitmask = PACK + KILLER + STALKER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,
	scale = 1.1,

	templates = {"object/mobile/dressed_dathomir_nightsister_protector.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
	},
	
	primaryWeapon = "light_jedi_weapons",
	secondaryWeapon = "light_jedi_weapons",
	weapons = {"light_jedi_weapons"},
	conversationTemplate = "",
	
	primaryAttacks = merge(lightsabermaster,forcepowermaster),
	secondaryAttacks = merge(lightsabermaster,forcepowermaster),
	attacks = merge(lightsabermaster,forcepowermaster)
}

CreatureTemplates:addCreatureTemplate(nightsister_ascendant, "nightsister_ascendant")
