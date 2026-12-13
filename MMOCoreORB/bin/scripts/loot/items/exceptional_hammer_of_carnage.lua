exceptional_hammer_of_carnage = {
	minimumLevel = 0,
	maximumLevel = -1,
	customObjectName = "The Exceptional Hammer of Carnage",
	directObjectTemplate = "object/weapon/melee/2h_sword/exceptional_hammer_of_carnage.iff",
	craftingValues = {
		{"mindamage",8000,8000,0},
		{"maxdamage",19000,19000,0},
		{"attackspeed",0.9,0.7,1},
		{"woundchance",80,100,0},
		{"hitpoints",225000,300000,0},
		{"zerorangemod",110,135,0},
		{"maxrangemod",110,135,0},
		{"midrange",3,3,0},
		{"midrangemod",110,135,0},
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

addLootItemTemplate("exceptional_hammer_of_carnage", exceptional_hammer_of_carnage)
