lord_nyax_poi = Creature:new {
	objectName = "@mob/creature_names:lord_nyax",
	socialGroup = "followers_of_lord_nyax",
	faction = "followers_of_lord_nyax",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 15235,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {80,75,75,75,75,90,75,75,75},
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

	templates = {"object/mobile/dressed_lord_nyax.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
		groups = {
				{group = "nyax", chance = 5000000},
				{group = "power_crystals", chance = 5000000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "armor_attachments", chance = 5000000},
                        {group = "clothing_attachments", chance = 5000000}
			},
			lootChance = 7000000
		},
		{
			groups = {
				{group = "power_crystals", chance = 5000000},
				{group = "vlu_tarkin_nyax_minions", chance = 4000000},
				{group = "theme_park_loot_rebel_pirate_holocron", chance = 1000000}
			},
			lootChance = 1500000
		}
	},
	weapons = {"nyaxs_weapons"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/fancy",
	attacks = merge(swordsmanmaster)
}

-- Weapon-only recipe roll: preserve its original 19/223 share of the proposed 15% roll.
table.insert(lord_nyax_poi.lootGroups, { groups = {{group = "vlu_tarkin_catalogue_schematics", chance = 10000000}}, lootChance = 127802 })

CreatureTemplates:addCreatureTemplate(lord_nyax_poi, "lord_nyax_poi")
