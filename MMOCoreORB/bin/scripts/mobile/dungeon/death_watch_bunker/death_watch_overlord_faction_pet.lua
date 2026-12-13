death_watch_overlord_faction_pet = Creature:new {
	objectName = "@mob/creature_names:mand_bunker_dthwatch_gold",
	socialGroup = "death_watch",
	faction = "death_watch",
	level = 250,
	chanceHit = 19,
	damageMin = 1245 * 8,
	damageMax = 2200 * 8,
	baseXp = 20948,
	baseHAM = 350000,
	baseHAMmax = 350000,
	armor = 3,
	resists = {80,80,90,80,75,75,100,75,-1},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = ATTACKABLE,
	creatureBitmask = KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,
	scale = 1.15,

	templates = {"object/mobile/dressed_death_watch_gold.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},},
	weapons = {"dark_trooper_weapons"},
	conversationTemplate = "",
	attacks = merge(riflemanmaster, fencermaster, marksmanmaster, brawlermaster)
}

CreatureTemplates:addCreatureTemplate(death_watch_overlord_faction_pet, "death_watch_overlord_faction_pet")
