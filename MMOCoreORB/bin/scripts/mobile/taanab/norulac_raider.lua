-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
norulac_raider = Creature:new {
	objectName = "@mob/creature_names:norulac_raider",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "norulac",
	faction = "norulac_raiders",
	level = 200,
	chanceHit = 0.85,
	damageMin = 1400,
	damageMax = 2200,
	baseXp = 8130,
	baseHAM = 100000,
	baseHAMmax = 140000,
	armor = 1,
	resists = {40,40,60,35,55,70,35,40,-1},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0.0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/dressed_mercenary_destroyer_hum_m.iff",
		"object/mobile/dressed_mercenary_destroyer_hum_f.iff"
	},

	lootGroups = {},
	weapons = {"ranged_weapons"},
	conversationTemplate = "",
	attacks = merge(bountyhuntermaster,marksmanmaster,brawlermaster)
}

CreatureTemplates:addCreatureTemplate(norulac_raider, "norulac_raider")
