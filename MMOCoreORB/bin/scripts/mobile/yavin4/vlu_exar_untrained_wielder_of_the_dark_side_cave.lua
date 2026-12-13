vlu_exar_untrained_wielder_of_the_dark_side_cave = Creature:new {
	objectName = "@mob/creature_names:untrained_wielder_of_the_dark_side",
	customName = "an Untrained Force Wielder",
	socialGroup = "kun",
	faction = "",
	level = 350,
	chanceHit = 0.6,
	damageMin = 10000,
	damageMax = 20000,
	baseXp = 6288,
	baseHAM = 200000,
	baseHAMmax = 250000,
	armor = 3,
	resists = {85,85,65,65,65,65,65,65,40},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = ATTACKABLE,
	creatureBitmask = PACK,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/dressed_untrained_wielder_of_the_darkside.iff"},
	lootGroups = {
		{
			groups = {
				{group = "junk", chance = 2500000},
				{group = "vlu_exar_crystal_hunter_common", chance = 2000000},
				{group = "printer_parts", chance = 1000000},
				{group = "power_crystals", chance = 1000000},
				{group = "color_crystals", chance = 3000000},
				{group = "vlu_exar_wearables_goggles", chance = 100000},
				{group = "vlu_exar_broken_lightsabers", chance = 100000},
				{group = "theme_park_loot_rebel_pirate_holocron", chance = 100000},
				{group = "holocron_dark", chance = 100000},
				{group = "holocron_light", chance = 100000}
			},
			lootChance = 10000000
		},
		{	
			groups = {
				{group = "clothing_attachments", chance = 5000000},
				{group = "armor_attachments", chance = 5000000}
			},
			lootChance = 50000
		},
		{	
			groups = {
				{group = "vlu_exar_crystal_hunter_rare", chance = 10000000}
			},
			lootChance = 50000
		},
			
	},
	weapons = {"vlu_exar_crystal_hunter_weapons"},
	conversationTemplate = "",
	attacks = merge(pikemanmaster,brawlermaster,fencermaster,forcewielder)
}

CreatureTemplates:addCreatureTemplate(vlu_exar_untrained_wielder_of_the_dark_side_cave, "vlu_exar_untrained_wielder_of_the_dark_side_cave")
