sword_lightsaber_two_handed_pvp_bf = {
    minimumLevel = 0, maximumLevel = -1,
    customObjectName = "Battlefield Two-Handed Lightsaber",
    directObjectTemplate = "object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_pvp_bf.iff",
    craftingValues = {
        {"mindamage", 325, 335, 0},
        {"maxdamage", 405, 425, 0},
        {"attackspeed", 5.1, 4.8, 1},
        {"woundchance", 25, 50, 0},
        {"forcecost", 64, 59, 1},
        {"attackhealthcost", 60, 45, 0},
        {"attackactioncost", 95, 65, 0},
        {"attackmindcost", 45, 40, 0},
    },
    customizationStringNames = {}, customizationValues = {}
}
addLootItemTemplate("sword_lightsaber_two_handed_pvp_bf", sword_lightsaber_two_handed_pvp_bf)
