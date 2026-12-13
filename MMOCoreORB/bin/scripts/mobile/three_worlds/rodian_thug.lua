local rodian_thug = Creature:new {
    objectName = "@mob/creature_names:rodian_thug",
    randomNameType = NAME_GENERIC,
    randomNameTag = true,
    mobType = MOB_NPC,
    socialGroup = "thug",
    faction = "thug",
    level = 3,
    chanceHit = 0.23,
    damageMin = 35,
    damageMax = 45,
    baseXp = 62,
    baseHAM = 90,
    baseHAMmax = 110,
    armor = 0,
    resists = {0,0,0,0,0,0,0,-1,-1},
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
    creatureBitmask = PACK,
    optionsBitmask = AIENABLED,
    diet = HERBIVORE,

    templates = {"object/mobile/dressed_criminal_thug_rodian_female_01.iff"},
    lootGroups = {
        {
            groups = {
                {group = "vlu_ground_junk", chance = 3500000},
                {group = "wearables_common", chance = 2000000},
                {group = "vlu_ground_armor_all", chance = 500000},
                {group = "vlu_ground_rifles", chance = 1000000},
                {group = "vlu_ground_pistols", chance = 1000000},
                {group = "vlu_ground_melee_weapons", chance = 1000000},
                {group = "vlu_ground_carbines", chance = 1000000},
            }
        }
    },

    -- Primary and secondary weapon should be different types (rifle/carbine, carbine/pistol, rifle/unarmed, etc)
    -- Unarmed should be put on secondary unless the mobile doesn't use weapons, in which case "unarmed" should be put primary and "none" as secondary
    primaryWeapon = "pirate_weapons_light",
    secondaryWeapon = "unarmed",
    conversationTemplate = "",
    reactionStf = "@npc_reaction/slang",

    -- primaryAttacks and secondaryAttacks should be separate skill groups specific to the weapon type listed in primaryWeapon and secondaryWeapon
    -- Use merge() to merge groups in creatureskills.lua together. If a weapon is set to "none", set the attacks variable to empty brackets
    primaryAttacks = merge(marksmannovice,brawlernovice),
    secondaryAttacks = { }
}

addTemplate("rodian_thug_vlu_ground", rodian_thug)
