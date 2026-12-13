korga_battlelord_poi = Creature:new {
	objectName = "@mob/creature_names:korga_battlelord",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "korga_tribe",
	faction = "korga_tribe",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 18424,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,-1,75,75,80,75,75,-1},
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
	creatureBitmask = PACK,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {
		"object/mobile/dulok_male.iff",
		"object/mobile/dulok_female.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "junk", chance = 3000000},
				{group = "loot_kit_parts", chance = 1750000},
				{group = "vlu_tarkin_wookiee_loot_common", chance = 1750000},
				{group = "ewok", chance = 1750000},
				{group = "vlu_tarkin_korga_cave_common", chance = 1750000}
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
				{group = "vlu_tarkin_korga_cave_rare", chance = 9888889},
				{group = "vlu_tarkin_deed_voucher", chance = 111111}
			},
			lootChance = 500000
		},
	},
	weapons = {"vlu_tarkin_weapon_korga_2h_weapons"},
	conversationTemplate = "",
	attacks = merge(swordsmanmaster,brawlermaster)
}

CreatureTemplates:addCreatureTemplate(korga_battlelord_poi, "korga_battlelord_poi")
