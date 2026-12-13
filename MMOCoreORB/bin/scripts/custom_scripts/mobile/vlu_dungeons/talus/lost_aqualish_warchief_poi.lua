lost_aqualish_warchief_poi = Creature:new {
	objectName = "@mob/creature_names:lost_aqualish_warchief",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "lost_aqualish",
	faction = "lost_aqualish",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 18424,
	baseHAM = 250000,
	baseHAMmax = 263000,
	armor = 3,
	resists = {75,75,75,75,75,75,95,75,75},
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
	creatureBitmask = PACK + HERD + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {
		"object/mobile/dressed_lost_aqualish_warchief_female_01.iff",
		"object/mobile/dressed_lost_aqualish_warchief_male_01.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "vlu_tarkin_lost_aqualish_poi_common", chance = 3000000},
				{group = "pistols", chance = 1800000},
				{group = "vlu_tarkin_misc_decoloot_schemes", chance = 2200000},
				{group = "printer_parts", chance = 1600000},
				{group = "loot_kit_parts", chance = 1000000},
				{group = "binayre_common", chance = 400000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "clothing_attachments", chance = 5000000},
				{group = "armor_attachments", chance = 5000000}
			},
			lootChance = 4000000
		},
		{
			groups = {
				{group = "vlu_tarkin_lost_aqualish_poi_rare", chance = 10000000},
			},
			lootChance = 1800000
		},
	},
	weapons = {"vlu_tarkin_weapon_aqualish_pistol_weapons"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/military",
	attacks = merge(brawlermaster,marksmanmaster,pistoleermaster)
}

-- Weapon-only recipe roll: preserve its original 19/223 share of the proposed 15% roll.
table.insert(lost_aqualish_warchief_poi.lootGroups, { groups = {{group = "vlu_tarkin_catalogue_schematics", chance = 10000000}}, lootChance = 127802 })

CreatureTemplates:addCreatureTemplate(lost_aqualish_warchief_poi, "lost_aqualish_warchief_poi")
