exar_kun_open_hand = Creature:new {
    -- Core3 consumes weapons/attacks; retain the preserved encounter loadout.
    weapons = {"force_sword"},
    attacks = merge(merge(fencermid,swordsmanmid,pikemanmaster,brawlermaster,forcewielder),forcewielder),
	customName = "The Open Hand of Fate",
	randomNameTag = true,
	socialGroup = "kun",
	faction = "kun",
	level = 288,
	chanceHit = 10,
	damageMin = 869 * 8,
	damageMax = 1012 * 8,
	baseXp = 8408,
	baseHAM = 260000,
	baseHAMmax = 260000,
	armor = 3,
	resists = {75,75,75,100,100,100,75,100,75},
	meatType = "",
	meatAmount = 0,
	hideType = "",
	hideAmount = 0,
	boneType = "",
	boneAmount = 0,
	milk = 0,
	tamingChance = 0,
	ferocity = 0,
	scale = 1.2,
	pvpBitmask = ATTACKABLE + ENEMY,
	creatureBitmask = HERD,
	optionsBitmask = AIENABLED,
	diet = HERBIVORE,

	templates = {"object/mobile/exar_kun_open_hand.iff"},
	lootGroups = {
		{
			groups = {
				{group = "vlu_dungeon_catalogue_rare", chance = 10000000}
			},
			lootChance = 750000
		},
		{
			groups = {
			  {group = "crystal_kuns_blood", chance = 2000000},
			  {group = "power_crystals", chance = 2000000},
			  {group = "massassi_sith_weapons", chance = 2000000},
			  {group = "clothing_attachments", chance = 2000000},
			  {group = "armor_attachments", chance = 2000000},
			},
			lootChance = 10000000,
		  },
		  {
			groups = {
			  {group = "unstable_sabers_gen3", chance = 5000000},
			  {group = "unstable_crystal_pack", chance = 5000000},
			},
			lootChance = 1000000,
		  },
	},
	-- Primary and secondary weapon should be different types (rifle/carbine, carbine/pistol, rifle/unarmed, etc)
  -- Unarmed should be put on secondary unless the mobile doesn't use weapons, in which case "unarmed" should be put primary and "none" as secondary
  primaryWeapon = "force_sword",
  secondaryWeapon = "unarmed",
  conversationTemplate = "",

  -- primaryAttacks and secondaryAttacks should be separate skill groups specific to the weapon type listed in primaryWeapon and secondaryWeapon
  -- Use merge() to merge groups in creatureskills.lua together. If a weapon is set to "none", set the attacks variable to empty brackets
  primaryAttacks = merge(fencermid,swordsmanmid,pikemanmaster,brawlermaster,forcewielder),
  secondaryAttacks = forcewielder
}

CreatureTemplates:addCreatureTemplate(exar_kun_open_hand, "exar_kun_open_hand")
