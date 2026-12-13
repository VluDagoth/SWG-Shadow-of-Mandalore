nilyahin_old_guard = Creature:new {
	customName = "Ni'lyahin Old Guard",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "nilyahin_smugglers",
	faction = "",
	level = 250,
	chanceHit = 12.25,
	damageMin = 1500,
	damageMax = 3000,
	baseXp = 16794,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {80,95,80,80,75,75,75,80,185},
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
	creatureBitmask = KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,
	scale = 1.15,

	templates = {"object/mobile/dressed_grassland_blood_marauder.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "blacksun_rare", chance = 500000},
				{group = "tfa_paintings", chance = 100000},
				{group = "dath_schems", chance = 2000000},
				{group = "skill_buffs", chance = 3700000},
				{group = "weapon_components", chance = 2200000},
				{group = "junk", chance = 1500000}

			},
			lootChance = 6000000
		}
	},
	weapons = {"pirate_weapons_heavy"},
	conversationTemplate = "",
	attacks = merge(bountyhuntermaster,marksmanmaster,brawlermaster,swordsmanmaster,pistoleermaster,fencermaster,pikemanmaster,riflemanmaster)
}

CreatureTemplates:addCreatureTemplate(nilyahin_old_guard, "nilyahin_old_guard")
