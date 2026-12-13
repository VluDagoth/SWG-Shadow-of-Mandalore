sword_lightsaber_mandalorian = {
    minimumLevel = 0, maximumLevel = -1,
    customObjectName = "Mandalorian Lightsaber",
    directObjectTemplate = "object/weapon/melee/sword/crafted_saber/sword_lightsaber_mandalorian.iff",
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
addLootItemTemplate("sword_lightsaber_mandalorian", sword_lightsaber_mandalorian)
