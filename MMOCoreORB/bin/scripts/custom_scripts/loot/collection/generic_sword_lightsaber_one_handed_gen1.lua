generic_sword_lightsaber_one_handed_gen1 = {
    minimumLevel = 0, maximumLevel = -1,
    customObjectName = "Standard Lightsaber (Generation 1)",
    directObjectTemplate = "object/weapon/melee/sword/crafted_saber/generic_sword_lightsaber_one_handed_gen1.iff",
    craftingValues = {
        {"mindamage", 70, 90, 0},
        {"maxdamage", 160, 200, 0},
        {"attackspeed", 4.5, 4.2, 1},
        {"woundchance", 10, 20, 0},
        {"forcecost", 15, 12, 0},
        {"attackhealthcost", 20, 15, 0},
        {"attackactioncost", 35, 25, 0},
        {"attackmindcost", 40, 25, 0},
    },
    customizationStringNames = {}, customizationValues = {}
}
addLootItemTemplate("generic_sword_lightsaber_one_handed_gen1", generic_sword_lightsaber_one_handed_gen1)
