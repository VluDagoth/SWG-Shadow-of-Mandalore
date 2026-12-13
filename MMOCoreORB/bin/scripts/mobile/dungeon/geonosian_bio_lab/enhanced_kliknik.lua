enhanced_kliknik = Creature:new {
	objectName = "@mob/creature_names:geonosian_kliknik_force_strong",
	socialGroup = "geonosian_creature",
	faction = "",
	level = 250,
	chanceHit = 10,
	damageMin = 675 * 8,
	damageMax = 1060 * 8,
	baseXp = 10360,
	baseHAM = 150000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {75,75,75,195,75,110,110,75,-1},
	meatType = "meat_carnivore",
	meatAmount = 45,
	hideType = "hide_scaley",
	hideAmount = 40,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 15,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	optionsBitmask = AIENABLED,
	diet = CARNIVORE,

	templates = {"object/mobile/kliknik.iff"},
	scale = 1.4,
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			   groups = {
				   {group = "geo_kliknik", chance = 7000000},
				   {group = "clothing_attachments", chance = 1500000},
				   {group = "armor_attachments", chance = 1500000},
			   },
			   lootChance = 5000000
		   }
	   },
	weapons = {"creature_spit_heavy_flame"},
	conversationTemplate = "",
	attacks = {
		{"stunattack",""},
		{"creatureareaattack",""}
	}
}

CreatureTemplates:addCreatureTemplate(enhanced_kliknik, "enhanced_kliknik")
