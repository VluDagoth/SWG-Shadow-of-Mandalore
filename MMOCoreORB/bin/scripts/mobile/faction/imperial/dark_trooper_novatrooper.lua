dark_trooper_novatrooper = Creature:new {
	objectName = "@mob/creature_names:stormtrooper_dark_trooper_novatrooper",
	socialGroup = "imperial",
	faction = "imperial",
	level = 250,
	chanceHit = 18,
	damageMin = 1270 * 8,
	damageMax = 2250 * 8,
	baseXp = 21700,
	baseHAM = 208000,
	baseHAMmax = 254000,
	armor = 3,
	resists = {95,85,80,75,75,75,75,75,-1},--kinetic,energy,blast,heat,cold,electric,acid,stun,ls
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
	diet = NONE,
	scale = 1.3,

	templates = {"object/mobile/dressed_stormtrooper_black_black.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},},
	weapons = {"dark_trooper_weapons"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/stormtrooper",
	attacks = merge(riflemanmaster,marksmanmaster,fencermaster,brawlermaster)
}

CreatureTemplates:addCreatureTemplate(dark_trooper_novatrooper, "dark_trooper_novatrooper")

fbase_dark_trooper_novatrooper = dark_trooper_novatrooper:new {}

CreatureTemplates:addCreatureTemplate(fbase_dark_trooper_novatrooper, "fbase_dark_trooper_novatrooper")
