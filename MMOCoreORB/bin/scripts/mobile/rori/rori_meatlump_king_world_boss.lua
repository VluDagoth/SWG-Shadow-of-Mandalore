rori_meatlump_king_world_boss = Creature:new {
	customName = "The Meatlump King",
	socialGroup = "rori_meatlump",
	faction = "",
	level = 600,
	chanceHit = 600,
	damageMin = 50000,
	damageMax = 75000,
	baseXp = 250000,
	baseHAM = 25000000,
	baseHAMmax = 25000000,
	armor = 3,
	-- Electricity is the sole vulnerability; every other damage type is immune.
	resists = {100,100,100,100,100,0,100,100,100},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 100,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER + STALKER + HEALER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,
	scale = 1.5,

	templates = {"object/mobile/dressed_cobral_overlord_human_male_01.iff"},
	lootGroups = {
		{
			groups = {
				{group = "rarelootsystem", chance = 4000000},
				{group = "weapons_all", chance = 2000000},
				{group = "armor_attachments", chance = 1500000},
				{group = "clothing_attachments", chance = 1500000},
				{group = "holocron_group", chance = 1000000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "meatlump_king_vibro_motor", chance = 10000000}
			},
			lootChance = 10000000
		},
		{
			groups = {
				{group = "meatlump_king_energy_wood_staff", chance = 10000000}
			},
			lootChance = 10000000
		}
	},
	weapons = {"pirate_weapons_heavy"},
	conversationTemplate = "",
	attacks = merge(bountyhuntermaster,marksmanmaster,brawlermaster,swordsmanmaster,pistoleermaster,fencermaster,pikemanmaster,riflemanmaster,carbineermaster,forcepowermaster)
}

CreatureTemplates:addCreatureTemplate(rori_meatlump_king_world_boss, "rori_meatlump_king_world_boss")
