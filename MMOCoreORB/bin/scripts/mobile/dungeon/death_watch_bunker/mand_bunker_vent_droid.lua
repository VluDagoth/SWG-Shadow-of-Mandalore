mand_bunker_vent_droid = Creature:new {
	objectName = "@mob/creature_names:r2",
	socialGroup = "",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 570 * 8,
	damageMax = 850 * 8,
	baseXp = 8130,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,75,75,75,-1},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = ATTACKABLE ,
	creatureBitmask = NONE,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = { "object/mobile/r2.iff" },
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},},
	weapons = {},
	attacks = {}
}

CreatureTemplates:addCreatureTemplate(mand_bunker_vent_droid, "mand_bunker_vent_droid")