rebel_commandant = Creature:new {
	objectName = "@mob/creature_names:corvette_rebel_commandant",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "rebel",
	faction = "rebel",
	level = 250,
	chanceHit = 10,
	damageMin = 895 * 8,
	damageMax = 1500 * 8,
	baseXp = 14314,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,75,80,75,-1},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/dressed_rebel_general_human_female_02.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "color_crystals", chance = 300000},
				{group = "junk", chance = 4150000},
				{group = "clothing_attachments", chance = 1300000},
				{group = "armor_attachments", chance = 1300000},
				{group = "rebel_officer_common", chance = 1450000},
				{group = "wearables_rare", chance = 1500000}
			}
		}
	},
	weapons = {"rebel_weapons_heavy"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/military",
	attacks = merge(commandomaster,marksmanmaster,brawlermaster,pistoleermaster)
}

CreatureTemplates:addCreatureTemplate(rebel_commandant, "rebel_commandant")
