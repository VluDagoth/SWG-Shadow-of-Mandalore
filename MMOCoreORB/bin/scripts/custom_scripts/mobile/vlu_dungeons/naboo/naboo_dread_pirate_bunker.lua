naboo_dread_pirate_bunker = Creature:new {
	objectName = "@mob/creature_names:naboo_dread_pirate",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "naboo_pirate",
	faction = "naboo_pirate",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 25097,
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

	templates = { "object/mobile/dressed_criminal_pirate_human_male_01.iff" },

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
			lootChance = 7000000
		},
		{
			groups = {
				{group = "vlu_tarkin_pirate_bunker_rare", chance = 10000000}
			},
			lootChance = 1800000

		},
		{
			groups = {
				{group = "vlu_tarkin_deed_voucher", chance = 6000000},
				{group = "vlu_tarkin_smuggled_bantha_ivory", chance = 2000000},
				{group = "vlu_tarkin_smuggled_bantha_ivory_projectile", chance = 2000000}
			},
			lootChance = 500000

		},
	},
	weapons = {"vlu_tarkin_weapon_pirate_bunker_heavy"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/slang",
	attacks = merge(commandomaster,marksmanmaster,tkamaster)
}

-- Weapon-only recipe roll: preserve its original 19/223 share of the proposed 15% roll.
table.insert(naboo_dread_pirate_bunker.lootGroups, { groups = {{group = "vlu_tarkin_catalogue_schematics", chance = 10000000}}, lootChance = 127802 })

CreatureTemplates:addCreatureTemplate(naboo_dread_pirate_bunker, "naboo_dread_pirate_bunker")
