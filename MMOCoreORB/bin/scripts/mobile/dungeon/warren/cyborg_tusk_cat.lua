cyborg_tusk_cat = Creature:new {
	objectName = "@mob/creature_names:warren_cyborg_tuskcat",
	socialGroup = "warren_cyborg",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 290 * 8,
	damageMax = 3000,
	baseXp = 3005,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,135,135,-1,-1,-1,-1},
	meatType = "meat_wild",
	meatAmount = 80,
	hideType = "hide_leathery",
	hideAmount = 50,
	boneType = "bone_mammal",
	boneAmount = 45,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = KILLER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,

	templates = {"object/mobile/warren_cyborg_tuskcat.iff"},
	hues = { 0, 1, 2, 3, 4, 5, 6, 7 },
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

CreatureTemplates:addCreatureTemplate(cyborg_tusk_cat, "cyborg_tusk_cat")
