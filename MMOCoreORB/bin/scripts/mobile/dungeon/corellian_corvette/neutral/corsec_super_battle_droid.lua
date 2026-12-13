corsec_super_battle_droid = Creature:new {
  objectName = "@mob/creature_names:rebel_super_battle_droid",
  socialGroup = "corsec",
  faction = "corsec",
  level = 300,
  chanceHit = 18,
  damageMin = 1200 * 8,
  damageMax = 2300 * 8,
  baseXp = 19000,
  baseHAM = 230000,
  baseHAMmax = 230000,
  armor = 3,
  resists = {85,95,100,75,100,75,75,85,-1},--kinetic,energy,blast,heat,cold,electric,acid,stun,ls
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
  diet = NONE,
  scale = 1.40,

  templates = {
    "object/mobile/super_battle_droid.iff",
  },
  lootGroups = {
    {
      groups = {
        {group = "vlu_dungeon_catalogue_rare", chance = 10000000}
      },
      lootChance = 750000
    },
    {
      groups = {
        {group = "armor_attachments", chance = 5000000},
        {group = "clothing_attachments", chance = 5000000}

      },
      lootChance = 4000000
    }
  },
  conversationTemplate = "",
  defaultWeapon = "object/weapon/ranged/droid/droid_droideka_ranged.iff",
  defaultAttack = "creaturerangedattack"
}

CreatureTemplates:addCreatureTemplate(corsec_super_battle_droid, "corsec_super_battle_droid")
