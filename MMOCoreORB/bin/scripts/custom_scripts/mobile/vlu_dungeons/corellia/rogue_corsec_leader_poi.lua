rogue_corsec_leader_poi = Creature:new {
	customName = "Rogue Corsec Leader",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "rogue_corsec",
	faction = "rogue_corsec",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 30000,
	baseHAM = 250000,
	baseHAMmax = 263000,
	armor = 3,
	resists = {80,80,80,80,80,80,80,80,75},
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
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {
		"object/mobile/corsec_druno_kener.iff",
		"object/mobile/corsec_lieutenant_varias.iff",
		"object/mobile/corsec_sgt_hirka.iff",
		"object/mobile/corsec_sgt_mener.iff"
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
				{group = "vlu_tarkin_rogue_corsec_base_common", chance = 1600000},
				{group = "vlu_tarkin_generic_tech", chance = 1300000},
				{group = "color_crystals", chance = 1000000},
				{group = "vlu_tarkin_generic_consoles", chance = 1300000},
				{group = "corsec_weapons", chance = 1600000},
				{group = "vlu_tarkin_misc_decoloot_schemes", chance = 1600000},
				{group = "tailor_components", chance = 1600000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "clothing_attachments", chance = 5000000},
				{group = "armor_attachments", chance = 5000000}
			},
			lootChance = 7000000
		},
		{
			groups = {
				{group = "vlu_tarkin_rogue_corsec_base_rare", chance = 10000000}
			},
			lootChance = 1500000
		},

	},
	weapons = {"vlu_tarkin_weapon_rogue_corsec_heavy_weapons"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/slang",
	attacks = merge(commandomaster,marksmanmaster,tkamaster)
}

-- Weapon-only recipe roll: preserve its original 19/223 share of the proposed 15% roll.
table.insert(rogue_corsec_leader_poi.lootGroups, { groups = {{group = "vlu_tarkin_catalogue_schematics", chance = 10000000}}, lootChance = 127802 })

CreatureTemplates:addCreatureTemplate(rogue_corsec_leader_poi, "rogue_corsec_leader_poi")
