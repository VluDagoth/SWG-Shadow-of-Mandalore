warren_agro_droid = Creature:new {
	objectName = "@mob/creature_names:warren_agro_droid_s01",
	socialGroup = "warren_imperial",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 400 * 8,
	damageMax = 600 * 8,
	baseXp = 4000,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,-1,75,-1,-1,-1},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = ATTACKABLE + AGGRESSIVE + ENEMY,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {	"object/mobile/warren_agro_droid_s01.iff", --droideka
					"object/mobile/warren_agro_droid_s02.iff", --probot
					"object/mobile/warren_agro_droid_s03.iff", --ig assassin
					"object/mobile/warren_agro_droid_s04.iff"  --dz70 fugitive tracker droid
				},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},},
	conversationTemplate = "",
	defaultAttack = "attack",
	defaultWeapon = "object/weapon/ranged/droid/droid_droideka_ranged.iff"
}

CreatureTemplates:addCreatureTemplate(warren_agro_droid, "warren_agro_droid")
