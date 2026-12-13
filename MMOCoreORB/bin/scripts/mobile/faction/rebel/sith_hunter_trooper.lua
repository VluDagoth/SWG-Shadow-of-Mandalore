sith_hunter_trooper = Creature:new {
	customName = "Sith Hunter Trooper",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "rebel",
	faction = "rebel",
	level = 175,
	chanceHit = 8.5,
	damageMin = 750 * 8,
	damageMax = 1050 * 8,
	baseXp = 18000,
	baseHAM = 45000,
	baseHAMmax = 60000,
	armor = 2,
	resists = {70,70,65,65,70,65,65,65,25},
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
	creatureBitmask = KILLER + STALKER,
	optionsBitmask = AIENABLED + FACTIONAGGRO,
	diet = HERBIVORE,

	templates = {
		-- The dressed templates guarantee a complete visible RIS suit even for
		-- headquarters defenders restored from an existing base.  The outfit
		-- group below overlays the requested black-and-red palette.
		"object/mobile/dressed_rebel_ris_01.iff",
		"object/mobile/dressed_rebel_ris_02.iff",
		"object/mobile/dressed_rebel_ris_03.iff",
		"object/mobile/dressed_rebel_ris_04.iff"
	},
	lootGroups = {},
	weapons = {"rebel_weapons_heavy"},
	outfit = "sith_hunter_trooper_outfit",
	conversationTemplate = "",
	reactionStf = "@npc_reaction/military",
	personalityStf = "@hireling/hireling_military",
	attacks = merge(brawlermaster, marksmanmaster)
}

CreatureTemplates:addCreatureTemplate(sith_hunter_trooper, "sith_hunter_trooper")

fbase_sith_hunter_trooper = sith_hunter_trooper:new {}

CreatureTemplates:addCreatureTemplate(fbase_sith_hunter_trooper, "fbase_sith_hunter_trooper")
