rakata_fanatic_taskmaster = Creature:new {
	customName = "a Rakata Fanatic Taskmaster",
	socialGroup = "mercenary",
	faction = "",
	level = 300,
	chanceHit = 14.0,
	damageMin = 643 * 8,
	damageMax = 1011 * 8,
	baseXp = 25000,
	baseHAM = 250000,
	baseHAMmax = 350000, -- Going to sit in packs with the brawlers.
	armor = 3,
	resists = {155,155,155,75,75,75,75,75,155},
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
	scale = 1.1,

	templates = {"object/mobile/dressed_dark_side_savage.iff"}, -- Placeholder, need a new one.
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
	},
	
	primaryWeapon = "", -- Probably a massive 2H-er.
	secondaryWeapon = "",
	conversationTemplate = "",
	
	--primaryAttacks = merge(), -- Brawls/Swords.
	--secondaryAttacks = merge()
}

CreatureTemplates:addCreatureTemplate(rakata_fanatic_taskmaster, "rakata_fanatic_taskmaster")
