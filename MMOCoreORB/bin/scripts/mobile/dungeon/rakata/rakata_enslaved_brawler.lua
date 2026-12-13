rakata_enslaved_brawler = Creature:new {
	customName = "an Enslaved Brawler",
	socialGroup = "mercenary",
	faction = "",
	level = 300,
	chanceHit = 14.0,
	damageMin = 368 * 8,
	damageMax = 525 * 8,
	baseXp = 25000,
	baseHAM = 150000,
	baseHAMmax = 200000, -- Reduced, "Filler Mob"
	armor = 3,
	resists = {135,135,135,75,75,75,75,75,135},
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
	
	primaryWeapon = "", -- Brawler - Probably Pikes.
	secondaryWeapon = "",
	conversationTemplate = "",
	
	--primaryAttacks = merge(), -- Brawls/Pikes.
	--secondaryAttacks = merge()
}

CreatureTemplates:addCreatureTemplate(rakata_enslaved_brawler, "rakata_enslaved_brawler")
