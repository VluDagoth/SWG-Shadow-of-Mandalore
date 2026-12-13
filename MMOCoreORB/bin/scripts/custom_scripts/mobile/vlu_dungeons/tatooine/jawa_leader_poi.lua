jawa_leader_poi = Creature:new {
	objectName = "@mob/creature_names:jawa_leader",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "jawa",
	faction = "jawa",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 25097,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,75,-1,-1,-1},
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
	creatureBitmask = PACK + STALKER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/jawa_male.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
	    {
			groups = {
				{group = "jawa_common", chance = 2000000},
				{group = "armor_all", chance = 800000},
				{group = "tailor_components", chance = 1000000},
				{group = "loot_kit_parts", chance = 1000000},
				{group = "vlu_tarkin_jawa_rare", chance = 1500000},
				{group = "vlu_tarkin_deed_voucher", chance = 1000000},
				{group = "clothing_attachments", chance = 1250000},
				{group = "clothing_attachments", chance = 1250000},
				{group = "color_crystals", chance = 200000}
			},
			lootChance = 7000000
		}
	},
	weapons = {"jawa_warlord_weapons"},
	conversationTemplate = "",
	attacks = merge(marksmanmaster,riflemannovice)
}

-- Weapon-only recipe roll: preserve its original 19/223 share of the proposed 15% roll.
table.insert(jawa_leader_poi.lootGroups, { groups = {{group = "vlu_tarkin_catalogue_schematics", chance = 10000000}}, lootChance = 127802 })

CreatureTemplates:addCreatureTemplate(jawa_leader_poi, "jawa_leader_poi")
