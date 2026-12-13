vlus_beast_item = {
	minimumLevel = 0,
	maximumLevel = 0,
	customObjectName = "Nasty's Beast",
	directObjectTemplate = "object/weapon/ranged/rifle/rifle_lightning.iff",
	craftingValues = {
		{"mindamage",1000000,1000000,0},
		{"maxdamage",2000000,2000000,0},
		{"attackspeed",0.1,0.1,1},
		{"woundchance",100,100,0},
		{"hitpoints",1000000,1000000,0},
		{"zerorangemod",100,100,0},
		{"maxrangemod",100,100,0},
		{"midrange",30,30,0},
		{"midrangemod",100,100,0},
		{"maxrange",64,64,0},
		{"attackhealthcost",0,0,0},
		{"attackactioncost",0,0,0},
		{"attackmindcost",0,0,0},
	},
	customizationStringNames = {},
	customizationValues = {},
	randomDotChance = 1000000000,
	junkDealerTypeNeeded = JUNKARMS,
	junkMinValue = 60,
	junkMaxValue = 60
}

addLootItemTemplate("vlus_beast_item", vlus_beast_item)
