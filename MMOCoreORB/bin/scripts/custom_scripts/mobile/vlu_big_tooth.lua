vlu_big_tooth = Creature:new {
	customName = "Big Tooth",
	socialGroup = "rancor",
	faction = "",
	level = 500,
	chanceHit = 75,
	damageMin = 18000,
	damageMax = 32000,
	specialDamageMult = 10.0,
	baseXp = 250000,
	baseHAM = 12000000,
	baseHAMmax = 12000000,
	armor = 3,
	resists = {95,95,95,95,95,95,95,95,95},
	meatType = "meat_carnivore",
	meatAmount = 5000,
	hideType = "hide_leathery",
	hideAmount = 5000,
	boneType = "bone_mammal",
	boneAmount = 5000,
	milk = 0,
	tamingChance = 0,
	ferocity = 100,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + STALKER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,
	templates = {"object/mobile/bull_rancor.iff"},
	hues = {16, 17, 18, 19, 20, 21, 22, 23},
	scale = 3.5,
	lootGroups = {
		{
			groups = {{group = "vlu_big_tooth_bile", chance = 10000000}},
			lootChance = 10000000
		}
	},
	weapons = {},
	conversationTemplate = "",
	attacks = {
		{"creatureareaknockdown", "knockdownChance=95"},
		{"creatureareableeding", "stateAccuracyBonus=150"},
		{"creatureareacombo", "stateAccuracyBonus=150"},
		{"dizzyattack", "stateAccuracyBonus=150"}
	}
}

CreatureTemplates:addCreatureTemplate(vlu_big_tooth, "vlu_big_tooth")
