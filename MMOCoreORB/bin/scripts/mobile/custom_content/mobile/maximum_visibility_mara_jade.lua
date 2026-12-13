maximum_visibility_mara_jade = Creature:new {
	customName = "Mara Jade, Emperor's Hand", socialGroup = "maximum_visibility_hunter", faction = "",
	level = 500, chanceHit = 500, damageMin = 21000, damageMax = 36000,
	baseXp = 100000, baseHAM = 13000000, baseHAMmax = 13000000,
	armor = 3, resists = {99,99,99,99,99,99,99,99,99},
	meatType = "", meatAmount = 0, hideType = "", hideAmount = 0, boneType = "", boneAmount = 0, milk = 0,
	tamingChance = 0, ferocity = 100, pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + HEALER, optionsBitmask = AIENABLED, diet = HERBIVORE,
	templates = {"object/mobile/mara_jade.iff"}, lootGroups = {}, weapons = {"dark_jedi_weapons_gen2"}, outfit = "mara_jade_outfit",
	conversationTemplate = "", attacks = merge(lightsabermaster,forcepowermaster,bountyhuntermaster)
}
CreatureTemplates:addCreatureTemplate(maximum_visibility_mara_jade, "maximum_visibility_mara_jade")
