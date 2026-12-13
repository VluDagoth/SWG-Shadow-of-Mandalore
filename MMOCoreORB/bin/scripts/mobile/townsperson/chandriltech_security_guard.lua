chandriltech_security_guard = Creature:new {
	objectName = "@mob/creature_names:detention_security_guard",
	customName = "a ChandrilTech Security Guard",
	socialGroup = "geonosian",
	level = 250,
	chanceHit = 10,
	damageMin = 1500,
	damageMax = 670 * 8,
	baseXp = 831,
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
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
  creatureBitmask = KILLER,
  optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/dressed_royal_security_human_male_01.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "chandriltech_weapons", chance = 250000},	
				{group = "armor_attachments", chance = 100000},
				{group = "clothing_attachments", chance = 100000},
				{group = "wearables_common", chance = 100000}
			}
		}
	},
	weapons = {"imperial_weapons_light"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/military",
	personalityStf = "@hireling/hireling_military",
	attacks = merge(brawlermid,marksmanmid)
}

CreatureTemplates:addCreatureTemplate(chandriltech_security_guard, "chandriltech_security_guard")
