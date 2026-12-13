som_lance_obsidian_generic = {
    minimumLevel = 0, maximumLevel = -1,
    customObjectName = "Obsidian Lance",
    directObjectTemplate = "object/weapon/melee/polearm/som_lance_obsidian_generic.iff",
    craftingValues = {
        {"mindamage", 49, 91, 0},
        {"maxdamage", 196, 364, 0},
        {"attackspeed", 6.5, 4.5, 0},
        {"woundchance", 23, 43, 0},
        {"hitpoints", 750, 1500, 0},
        {"zerorangemod", -45, -20, 0},
        {"maxrangemod", -40, -20, 0},
        {"midrange", 3, 3, 0},
        {"midrangemod", -45, -20, 0},
        {"maxrange", 7, 7, 0},
        {"attackhealthcost", 78, 45, 0},
        {"attackactioncost", 65, 35, 0},
        {"attackmindcost", 29, 15, 0},
    },
    customizationStringNames = {}, customizationValues = {}
}
addLootItemTemplate("som_lance_obsidian_generic", som_lance_obsidian_generic)
