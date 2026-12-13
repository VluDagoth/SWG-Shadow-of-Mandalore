local dark_jedi_voice = Creature:new {
    objectName = "@mob/creature_names:dark_jedi_knight",
    --randomNameType = NAME_GENERIC,
    --randomNameTag = true,
    customName = "Varyn Kai - Voice of the Sith Emperor",
    socialGroup = "dark_jedi",
    mobType = MOB_NPC,
    faction = "",
    level = 265,
    chanceHit = 23.5,
    damageMin = 1645,
    damageMax = 3000,
    baseXp = 25266,
    baseHAM = 30000,
    baseHAMmax = 30000,
    armor = 1,
    resists = {90,90,90,90,90,90,90,90,50},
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
    creatureBitmask = KILLER + STALKER,
    optionsBitmask = AIENABLED,
    diet = HERBIVORE,

    templates = {"object/mobile/mara_jade.iff"},

    lootGroups = {
        {
            groups = {
                {group = "holocron_dark", chance = 600000},
                {group = "holocron_light", chance = 600000},
                {group = "power_crystals", chance = 600000},
                {group = "vlu_ground_rifles", chance = 1300000},
                {group = "vlu_ground_pistols", chance = 1300000},
                {group = "vlu_ground_melee_weapons", chance = 1300000},
                {group = "armor_attachments", chance = 1100000},
                {group = "clothing_attachments", chance = 1100000},
                {group = "vlu_ground_carbines", chance = 1300000},
                {group = "vlu_ground_dark_jedi_common", chance = 800000}
            }
        }
    },


    outfit = "prophet_outfit",
    reactionStf = "@npc_reaction/sith_shadow",
     -- Primary and secondary weapon should be different types (rifle/carbine, carbine/pistol, rifle/unarmed, etc)
  -- Unarmed should be put on secondary unless the mobile doesn't use weapons, in which case "unarmed" should be put primary and "none" as secondary
  primaryWeapon = "dark_jedi_weapons_gen4",
  secondaryWeapon = "unarmed",
  conversationTemplate = "",

  -- primaryAttacks and secondaryAttacks should be separate skill groups specific to the weapon type listed in primaryWeapon and secondaryWeapon
  -- Use merge() to merge groups in creatureskills.lua together. If a weapon is set to "none", set the attacks variable to empty brackets
  primaryAttacks = lightsabermaster,
  secondaryAttacks = forcepowermaster
}

addTemplate("dark_jedi_voice_vlu_ground", dark_jedi_voice)
