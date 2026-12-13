nym_protector_bunker = Creature:new {
	customName = "Force-wielding Nym's Protector",
	randomNameType = NAME_GENERIC,
	randomNameTag = true,
	socialGroup = "nym",
	level = 250,
	chanceHit = 10,
	damageMin = 770 * 8,
	damageMax = 1250 * 8,
	baseXp = 12424,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,200,75,200,200,200,200,200,-1},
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

	templates = {"object/mobile/dressed_nym_patrol_strong_hum_f.iff",
		"object/mobile/dressed_nym_patrol_strong_rod_m.iff",
		"object/mobile/dressed_nym_patrol_strong_nikto_m.iff",
		"object/mobile/dressed_nym_patrol_strong_hum_m.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
				{group = "junk", chance = 3500000},
				{group = "nyms_common", chance = 1000000},
				{group = "armor_attachments", chance = 2500000},
				{group = "clothing_attachments", chance = 2500000},
				{group = "tailor_components", chance = 500000}
			},
			lootChance = 4500000
		}
	},
	weapons = {"mixed_force_weapons"},
	conversationTemplate = "",
	reactionStf = "@npc_reaction/slang",
	attacks = merge(fencermaster,swordsmanmaster,tkamid,brawlermaster,pikemanmaster,forcewielder)
}

CreatureTemplates:addCreatureTemplate(nym_protector_bunker, "nym_protector_bunker")
