tukata = Creature:new {
	customName = "a Tuk'ata",
	socialGroup = "townsperson",
	faction = "",
	mobType = MOB_NPC,
	level = 70,
	chanceHit = 0.27,
	damageMin = 550 * 8,
	damageMax = 1800 * 8,
	baseXp = 235,
	baseHAM = 36000,
	baseHAMmax = 39000,
	armor = 0,
	resists = {0,0,0,0,0,0,0,-1,-1},
	meatType = "meat_carnivore",
	meatAmount = 65,
	hideType = "hide_leathery",
	hideAmount = 50,
	boneType = "bone_mammal",
	boneAmount = 35,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + STALKER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,

	templates = {"object/mobile/som/xandank.iff"},
	lootGroups = {
		{
			groups = {},
			lootChance = 2100000
		}
	},
	weapons = {},
	conversationTemplate = "",
	attacks = {
    {"creatureareableeding",""},
    {"creatureareacombo",""}
  }
}

CreatureTemplates:addCreatureTemplate(tukata, "tukata")
