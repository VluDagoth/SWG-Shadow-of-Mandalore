rakata_enslaved_varactyl = Creature:new {
	objectName = "",
	customName = "A Rakata Enslaved Varactyl",
	socialGroup = "exar",
	faction = "exar",
	mobType = MOB_CARNIVORE,
	level = 300,
	chanceHit = 10,
	damageMin = 512 * 8,
	damageMax = 657 * 8,
	baseXp = 62880,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,85,85,200,75,75,75},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 11,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,

	templates = {"object/mobile/varactyl.iff"},
	scale = 0.7,
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},},

	primaryWeapon = "unarmed",
	secondaryWeapon = "none",
	conversationTemplate = "",
	
	primaryAttacks = { {"creatureareadisease",""}, {"dizzyattack",""} },
	secondaryAttacks = { }
}

CreatureTemplates:addCreatureTemplate(rakata_enslaved_varactyl, "rakata_enslaved_varactyl")
