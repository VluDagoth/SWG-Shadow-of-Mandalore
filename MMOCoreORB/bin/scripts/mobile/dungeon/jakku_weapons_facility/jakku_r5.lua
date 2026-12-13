jakku_r5 = Creature:new {
	objectName = "@mob/creature_names:r5",
	customName = "a Protocol-77 Maintenance Droid",
	socialGroup = "death_watch",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 200 * 8,
	damageMax = 750 * 8,
	baseXp = 62,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,75,75,-1,-1},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
  pvpBitmask = ATTACKABLE + OVERT,
  creatureBitmask = PACK + KILLER,
  optionsBitmask = AIENABLED,
  diet = HERBIVORE,
  scale = 1.2,

	templates = {
		"object/mobile/r5.iff"
	},		
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},},
	weapons = {},
	conversationTemplate = "",
	attacks = {
	}
}

CreatureTemplates:addCreatureTemplate(jakku_r5, "jakku_r5")