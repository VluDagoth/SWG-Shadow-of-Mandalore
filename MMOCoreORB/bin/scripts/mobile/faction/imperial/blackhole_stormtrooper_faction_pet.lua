blackhole_stormtrooper_faction_pet = Creature:new {
	-- Control devices require a valid STF-backed object identity. The custom
	-- name below still supplies the visible Blackhole Stormtrooper name.
	objectName = "@mob/creature_names:stormtrooper",
	randomNameType = NAME_STORMTROOPER,
	randomNameTag = true,
	customName = "a Blackhole Stormtrooper",
	socialGroup = "imperial",
	faction = "imperial",
	level = 100,
	chanceHit = 0.85,
	damageMin = 2500,
	damageMax = 4500,
	baseXp = 0,
	-- Player faction-pet scaling doubles the template HAM to 200,000.
	baseHAM = 100000,
	baseHAMmax = 100000,
	armor = 2,
	resists = {60,60,60,60,60,60,60,60,30},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = ATTACKABLE,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,
	scale = 1.05,
	templates = {"object/mobile/dressed_stormtrooper_black_black.iff"},
	lootGroups = {},
	weapons = {"stormtrooper_weapons"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/stormtrooper",
	personalityStf = "@hireling/hireling_stormtrooper",
	attacks = merge(riflemanmaster,carbineermaster,brawlermaster)
}

CreatureTemplates:addCreatureTemplate(blackhole_stormtrooper_faction_pet, "blackhole_stormtrooper_faction_pet")
