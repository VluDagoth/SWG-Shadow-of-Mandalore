de_s_battle_droid_boss = Creature:new {
	objectName = "@mob/creature_names:mand_bunker_super_battle_droid",
	customName = "Modified Super Battle Droid",
	socialGroup = "geonosian",
	faction = "",
	level = 250,
	chanceHit = 11.0,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 19000,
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
	diet = NONE,
	scale = 1.2,

	templates = {
		"object/mobile/death_watch_s_battle_droid.iff",
		"object/mobile/death_watch_s_battle_droid_02.iff",
		"object/mobile/death_watch_s_battle_droid_03.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "vlu_tarkin_av_21_pp", chance = 1000000},
				{group = "vlu_tarkin_av_21_scheme", chance = 2000000},
				{group = "vlu_tarkin_deed_voucher", chance = 1500000},
				{group = "vlu_tarkin_droid_cave", chance = 5500000}
			},
			lootChance = 1500000
		},
		{
			groups = {
				{group = "vlu_tarkin_droid_loot", chance = 5000000},
				{group = "vlu_tarkin_droid_cave_common", chance = 5000000}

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
},
	conversationTemplate = "",
	defaultWeapon = "object/weapon/ranged/droid/droid_droideka_ranged.iff",
	defaultAttack = "creaturerangedattack",
}

-- Weapon-only recipe roll: preserve its original 19/223 share of the proposed 15% roll.
table.insert(de_s_battle_droid_boss.lootGroups, { groups = {{group = "vlu_tarkin_catalogue_schematics", chance = 10000000}}, lootChance = 127802 })

CreatureTemplates:addCreatureTemplate(de_s_battle_droid_boss, "de_s_battle_droid_boss")
