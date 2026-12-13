jakku_probot = Creature:new {
	objectName = "@mob/creature_names:imperial_probot_drone",
	customName = "a Protocol-77 Probot",
	socialGroup = "death_watch",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 750 * 8,
	damageMax = 800 * 8,
	baseXp = 710,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,75,75,75,75},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask =  AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/probot.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},},
	conversationTemplate = "",
	weapons = {"droid_probot_ranged"},
	defaultAttack = "attack",

}

CreatureTemplates:addCreatureTemplate(jakku_probot, "jakku_probot")
