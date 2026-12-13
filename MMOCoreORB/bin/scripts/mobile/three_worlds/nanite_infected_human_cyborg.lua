local nanite_infected_human_cyborg = Creature:new {
    customName = "a Nanite Infected Human Cyborg",
  --randomNameType = NAME_GENERIC,
    --randomNameTag = true,
    socialGroup = "",
    faction = "",
    mobType = MOB_NPC,
    level = 75,
    chanceHit = 0.24,
    damageMin = 140,
    damageMax = 900,
    baseXp = 62,
    baseHAM = 7500,
    baseHAMmax = 11800,
    armor = 0,
    resists = {15,15,40,15,15,15,15,-1,-1},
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
  diet = CARNIVORE,

    templates = {"object/mobile/outbreak_undead_boss_m_hum_02.iff"},
    lootGroups = {
    {
      groups = {
        {group = "vlu_ground_clone_war_weapons", chance = 2500000}    -- 25% * 35% = 8.75%
      },
      lootChance = 10000000    -- 25% chance of this group
    },
    },
    weapons = {},
    conversationTemplate = "",
    attacks = {
    }
}

addTemplate("nanite_infected_human_cyborg_vlu_ground", nanite_infected_human_cyborg)
