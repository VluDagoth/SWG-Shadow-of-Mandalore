maximum_visibility_darth_vader = Creature:new {
	customName = "Darth Vader, Fist of the Empire", socialGroup = "maximum_visibility_hunter", faction = "",
	level = 500, chanceHit = 500, damageMin = 22000, damageMax = 38000,
	baseXp = 100000, baseHAM = 14000000, baseHAMmax = 14000000,
	armor = 3, resists = {99,99,99,99,99,99,99,99,99},
	meatType = "", meatAmount = 0, hideType = "", hideAmount = 0, boneType = "", boneAmount = 0, milk = 0,
	tamingChance = 0, ferocity = 100, pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + HEALER, optionsBitmask = AIENABLED, diet = HERBIVORE,
	templates = {"object/mobile/darth_vader.iff"}, lootGroups = {}, weapons = {"darth_vader_weapons"},
	conversationTemplate = "", attacks = merge(lightsabermaster,forcepowermaster)
}
CreatureTemplates:addCreatureTemplate(maximum_visibility_darth_vader, "maximum_visibility_darth_vader")
