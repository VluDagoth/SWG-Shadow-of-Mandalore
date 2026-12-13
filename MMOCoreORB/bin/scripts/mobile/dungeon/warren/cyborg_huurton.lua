cyborg_huurton = Creature:new {
	objectName = "@mob/creature_names:warren_cyborg_huurton",
	socialGroup = "warren_cyborg",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 420 * 8,
	damageMax = 550 * 8,
	baseXp = 5555,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {145,145,75,75,75,-1,75,75,-1},
	meatType = "meat_wild",
	meatAmount = 70,
	hideType = "hide_leathery",
	hideAmount = 70,
	boneType = "bone_mammal",
	boneAmount = 70,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = KILLER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,

	templates = {"object/mobile/warren_cyborg_huurton.iff"},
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
		{"stunattack",""},
		{"intimidationattack",""}
	}
}

CreatureTemplates:addCreatureTemplate(cyborg_huurton, "cyborg_huurton")
