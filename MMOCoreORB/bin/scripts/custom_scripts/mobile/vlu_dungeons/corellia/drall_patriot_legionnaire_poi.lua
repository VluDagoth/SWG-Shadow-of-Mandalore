drall_patriot_legionnaire_poi = Creature:new {
	objectName = "@mob/creature_names:drall_patriot_legionnare",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "drall",
	faction = "drall",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 12174,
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
	pvpBitmask = ATTACKABLE,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {
		"object/mobile/drall_male.iff",
		"object/mobile/drall_female.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "vlu_tarkin_drall_patriot_poi_common", chance = 1400000},
				{group = "vlu_tarkin_generic_tech", chance = 1300000},
				{group = "color_crystals", chance = 1000000},
				{group = "vlu_tarkin_generic_consoles", chance = 1300000},
				{group = "vlu_tarkin_misc_decoloot_schemes", chance = 1600000},
				{group = "tailor_components", chance = 1600000},
				{group = "loot_kit_parts", chance = 750000},
				{group = "printer_parts", chance = 750000},
				{group = "vlu_tarkin_cu_nge_pistols", chance = 100000},
				{group = "vlu_tarkin_cu_nge_carbines", chance = 100000},
				{group = "vlu_tarkin_cu_nge_rifles", chance = 100000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "clothing_attachments", chance = 5000000},
				{group = "armor_attachments", chance = 5000000}
			},
			lootChance = 300000
		},
		{
			groups = {
				{group = "vlu_drall_other_rare", chance = 10000000}
			},
			lootChance = 270000
		},

	},
	weapons = {"vlu_tarkin_weapon_drall_ranged_weapons"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/military",
	attacks = merge(pistoleermaster,carbineermaster,riflemanmaster)
}

-- Account for the live 3x global loot multiplier: 5% schematic chance per kill.
table.insert(drall_patriot_legionnaire_poi.lootGroups, { groups = {{group = "vlu_magnaguard_schematic", chance = 10000000}}, lootChance = 166666 })

CreatureTemplates:addCreatureTemplate(drall_patriot_legionnaire_poi, "drall_patriot_legionnaire_poi")
