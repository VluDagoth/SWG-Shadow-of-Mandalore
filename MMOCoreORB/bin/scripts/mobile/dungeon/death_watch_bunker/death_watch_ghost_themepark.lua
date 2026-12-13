death_watch_ghost_themepark = Creature:new {
	objectName = "@mob/creature_names:mand_bunker_dthwatch_grey",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "death_watch",
	faction = "death_watch",
	level = 282,
	chanceHit = 10,
	damageMin = 222 * 8,
	damageMax = 3000,
	baseXp = 84314,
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
	milk = 2 * 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,
	scale = 1.15,

	templates = {"object/mobile/dressed_death_watch_grey.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{groups = {{group = "death_watch_looted_mandalorian_armor", chance = 10000000}}, lootChance = 10000000},
		{
			groups = {
				{group = "death_watch_bunker_commoners",   chance = 6500000},
				{group = "death_watch_bunker_lieutenants", chance = 3500000},
			},
			lootChance = 4000000
		},
		{
			groups = {
				{group = "death_watch_bunker_commoners",   chance = 6500000},
				{group = "death_watch_bunker_lieutenants", chance = 3500000},
			},
			lootChance = 4000000
		},
		{
			groups = {
				{group = "clothing_attachments", chance = 10000000},
			},
			lootChance = 500000
		},
		{
			groups = {
				{group = "armor_attachments", chance = 10000000},
			},
			lootChance = 1000000
		},
		{
			groups =
			{
				{group = "power_crystals", chance = 10000000},
			},
			lootChance = 400000,
		},
	},
	weapons = {"death_watch_weapons"},
	conversationTemplate = "",
	attacks = {}, --(bountyhuntermaster,marksmanmaster,brawlermaster,pikemanmaster,fencermaster,swordsmanmaster)
}

CreatureTemplates:addCreatureTemplate(death_watch_ghost_themepark, "death_watch_ghost_themepark")
