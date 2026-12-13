maximum_visibility_boba_fett = Creature:new {
	customName = "Boba Fett, Legendary Jedi Hunter", socialGroup = "maximum_visibility_hunter", faction = "",
	level = 500, chanceHit = 500, damageMin = 20000, damageMax = 35000,
	baseXp = 100000, baseHAM = 12000000, baseHAMmax = 12000000,
	armor = 3, resists = {99,99,99,99,99,99,99,99,99},
	meatType = "", meatAmount = 0, hideType = "", hideAmount = 0, boneType = "", boneAmount = 0, milk = 0,
	tamingChance = 0, ferocity = 100, pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + HEALER, optionsBitmask = AIENABLED, diet = HERBIVORE,
	templates = {"object/mobile/boba_fett.iff"}, lootGroups = {}, weapons = {"pirate_weapons_heavy"},
	conversationTemplate = "", attacks = merge(bountyhuntermaster,marksmanmaster,brawlermaster,swordsmanmaster,pistoleermaster,fencermaster,pikemanmaster,riflemanmaster,carbineermaster)
}
CreatureTemplates:addCreatureTemplate(maximum_visibility_boba_fett, "maximum_visibility_boba_fett")
