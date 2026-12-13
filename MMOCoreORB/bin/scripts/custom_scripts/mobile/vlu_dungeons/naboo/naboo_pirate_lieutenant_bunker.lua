naboo_pirate_lieutenant_bunker = Creature:new {
	objectName = "@mob/creature_names:naboo_pirate_lieutenant",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "naboo_pirate",
	faction = "naboo_pirate",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 10100,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,75,75,75,-1},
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
	creatureBitmask = PACK + STALKER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {
		"object/mobile/dressed_criminal_assassin_human_female_01.iff",
		"object/mobile/dressed_criminal_slicer_human_male_01.iff",
		"object/mobile/dressed_criminal_smuggler_human_male_01.iff",
		"object/mobile/dressed_criminal_smuggler_human_female_01.iff",
		"object/mobile/dressed_criminal_thug_aqualish_female_02.iff",
		"object/mobile/dressed_criminal_thug_aqualish_male_01.iff",
		"object/mobile/dressed_robber_twk_female_01.iff"
	},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "vlu_tarkin_pirate_bunker_common", chance = 2000000},
				{group = "vlu_tarkin_generic_tech", chance = 2000000},
				{group = "vlu_tarkin_generic_consoles", chance = 2000000},
				{group = "loot_kit_parts", chance = 2000000},
				{group = "printer_parts", chance = 2000000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "clothing_attachments", chance = 5000000},
				{group = "armor_attachments", chance = 5000000}
			},
			lootChance = 200000
		},
		{
			groups = {
				{group = "vlu_tarkin_pirate_bunker_rare", chance = 10000000}
			},
			lootChance = 500000
		},
		{
			groups = {
				{group = "vlu_tarkin_deed_voucher", chance = 6000000},
				{group = "vlu_tarkin_smuggled_bantha_ivory", chance = 2000000},
				{group = "vlu_tarkin_smuggled_bantha_ivory_projectile", chance = 2000000}
			},
			lootChance = 50000

		},
	},
	weapons = {"vlu_tarkin_weapon_pirate_bunker_pistols"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/slang",
	attacks = merge(commandomaster,pistoleermaster,bountyhuntermaster)
}

CreatureTemplates:addCreatureTemplate(naboo_pirate_lieutenant_bunker, "naboo_pirate_lieutenant_bunker")
