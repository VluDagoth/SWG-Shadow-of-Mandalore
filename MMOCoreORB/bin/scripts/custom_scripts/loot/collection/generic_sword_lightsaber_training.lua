generic_sword_lightsaber_training = {
    minimumLevel = 0, maximumLevel = -1,
    customObjectName = "Training Lightsaber",
    directObjectTemplate = "object/weapon/melee/sword/crafted_saber/generic_sword_lightsaber_training.iff",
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
addLootItemTemplate("generic_sword_lightsaber_training", generic_sword_lightsaber_training)
