corsec_battle_droid = Creature:new {
  objectName = "@mob/creature_names:rebel_battle_droid",
  socialGroup = "corsec",
  faction = "corsec",
  level = 250,
  chanceHit = 10,
  damageMin = 795 * 8,
  damageMax = 1300 * 8,
  baseXp = 12612,
  baseHAM = 150000,
  baseHAMmax = 200000,
  armor = 3,
  resists = {75,75,100,75,100,75,75,85,-1},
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
  scale = 1.15,

  templates = {
    "object/mobile/battle_droid.iff"
  },
  lootGroups = {
    {
      groups = {
        {group = "vlu_dungeon_catalogue_rare", chance = 10000000}
      },
      lootChance = 750000
    },
  },
  weapons = {"battle_droid_weapons"},
  attacks = merge(pistoleermaster,carbineermaster,marksmanmaster)
}

CreatureTemplates:addCreatureTemplate(corsec_battle_droid, "corsec_battle_droid")
