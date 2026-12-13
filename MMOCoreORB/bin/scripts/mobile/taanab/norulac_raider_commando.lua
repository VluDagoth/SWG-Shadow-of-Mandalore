-- Archived Taanab port; provenance/license and reviewed fixes:
-- tre-overlay/vlu-taanab-20260922/SOURCE_ATTRIBUTION.md
norulac_raider_commando = Creature:new {
	objectName = "@mob/creature_names:norulac_raider_commando",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "norulac",
	faction = "norulac_raiders",
	level = 225,
	chanceHit = 0.95,
	damageMin = 1600,
	damageMax = 2500,
	baseXp = 9057,
	baseHAM = 140000,
	baseHAMmax = 180000,
	armor = 2,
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
	creatureBitmask = KILLER + PACK,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

		templates = {"object/mobile/dressed_commando_trainer_human_male_01.iff"
	},

	lootGroups = {},

	weapons = {"st_bombardier_weapons"},
	conversationTemplate = "",
	attacks = merge(bountyhuntermaster,marksmanmaster,brawlermaster)
}

CreatureTemplates:addCreatureTemplate(norulac_raider_commando, "norulac_raider_commando")
