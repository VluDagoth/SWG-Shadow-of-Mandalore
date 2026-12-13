meatlump_energy_wood_staff = {
	minimumLevel = 0,
	maximumLevel = -1,
	customObjectName = "Meatlump Energy Wood Staff",
	directObjectTemplate = "object/weapon/melee/polearm/meatlump_energy_wood_staff.iff",
	craftingValues = {
		{"mindamage",9000,9000,0},
		{"maxdamage",21000,21000,0},
		{"attackspeed",0.85,0.65,1},
		{"woundchance",75,100,0},
		{"hitpoints",200000,250000,0},
		{"zerorangemod",100,125,0},
		{"maxrangemod",100,125,0},
		{"midrange",3,3,0},
		{"midrangemod",100,125,0},
		{"maxrange",7,7,0},
		{"attackhealthcost",5,1,0},
		{"attackactioncost",5,1,0},
		{"attackmindcost",5,1,0}
	},
	customizationStringNames = {},
	customizationValues = {},
	randomDotChance = -1,
	junkDealerTypeNeeded = JUNKNOTSELLABLE
}

addLootItemTemplate("meatlump_energy_wood_staff", meatlump_energy_wood_staff)
