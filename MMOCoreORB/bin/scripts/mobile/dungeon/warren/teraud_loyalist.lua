teraud_loyalist = Creature:new {
	objectName = "@mob/creature_names:warren_teraud_loyalist",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "warren_teraud",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 670 * 8,
	damageMax = 1050 * 8,
	baseXp = 10081,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,75,75,80,75,75,-1},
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

	templates = {
		"object/mobile/warren_teraud_loyalist_s01.iff",
		"object/mobile/warren_teraud_loyalist_s02.iff",
		"object/mobile/warren_teraud_loyalist_s03.iff",
		"object/mobile/warren_teraud_loyalist_s04.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "junk", chance = 4500000},
				{group = "tailor_components", chance = 1000000},
				{group = "loot_kit_parts", chance = 2000000},
				{group = "armor_attachments", chance = 500000},
				{group = "clothing_attachments", chance = 500000},
				{group = "wearables_common", chance = 1500000}
			}
		}
	},
	weapons = {"pirate_weapons_medium"},
	conversationTemplate = "",
	attacks = merge(brawlermaster,marksmanmaster,carbineermaster)
}

CreatureTemplates:addCreatureTemplate(teraud_loyalist, "teraud_loyalist")
