nightsister_elder_faction_pet = Creature:new {
	objectName = "@mob/creature_names:nightsister_elder",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "",
	faction = "",
	level = 96,
	chanceHit = 0.95,
	damageMin = 620 * 8,
	damageMax = 950 * 8,
	baseXp = 9057,
	-- The hardened faction-pet multiplier brings this to the wild Elder's
	-- 321,000-392,000 HAM range while leaving the NPC template untouched.
	baseHAM = 91714,
	baseHAMmax = 112000,
	armor = 3,
	resists = {75,25,25,200,200,200,200,200,-1},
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
	creatureBitmask = PACK + KILLER + HEALER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/dressed_dathomir_nightsister_elder.iff"},
	lootGroups = {},
	weapons = {"mixed_force_weapons"},
	conversationTemplate = "",
	attacks = merge(tkamaster,swordsmanmaster,fencermaster,pikemanmaster,brawlermaster,forcepowermaster)
}

CreatureTemplates:addCreatureTemplate(nightsister_elder_faction_pet, "nightsister_elder_faction_pet")
