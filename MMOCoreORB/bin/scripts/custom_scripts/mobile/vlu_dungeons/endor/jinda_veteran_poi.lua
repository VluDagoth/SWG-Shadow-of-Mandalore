jinda_veteran_poi = Creature:new {
	objectName = "@mob/creature_names:jinda_veteran",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "jinda_tribe",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 18424,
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
		"object/mobile/jinda_male.iff",
		"object/mobile/jinda_male_01.iff",
		"object/mobile/jinda_female.iff",
		"object/mobile/jinda_female_01.iff"},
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
				{group = "vlu_tarkin_jinda_cave_common", chance = 1750000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "clothing_attachments", chance = 5000000},
				{group = "armor_attachments", chance = 5000000}
			},
			lootChance = 500000
		},
		{
			groups = {
				{group = "vlu_tarkin_jinda_cave_rare", chance = 10000000}
			},
			lootChance = 500000
		},
	},
	weapons = {"vlu_tarkin_weapon_jinda_pistol_weapons"},
	conversationTemplate = "",
	attacks = merge(pistoleermaster,marksmanmaster)
}

-- Weapon-only recipe roll: preserve its original 19/223 share of the proposed 15% roll.
table.insert(jinda_veteran_poi.lootGroups, { groups = {{group = "vlu_tarkin_catalogue_schematics", chance = 10000000}}, lootChance = 127802 })

CreatureTemplates:addCreatureTemplate(jinda_veteran_poi, "jinda_veteran_poi")
