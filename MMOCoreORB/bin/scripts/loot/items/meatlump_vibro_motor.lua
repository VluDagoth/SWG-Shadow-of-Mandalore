meatlump_vibro_motor = {
	minimumLevel = 0,
	maximumLevel = -1,
	customObjectName = "Meatlump Vibro Motor",
	directObjectTemplate = "object/tangible/component/weapon/vibro_unit_nightsister.iff",
	craftingValues = {
		{"mindamage",1500,2000,0},
		{"maxdamage",2500,3500,0},
		{"attackspeed",-5,-4,1},
		{"woundchance",50,75,0},
		{"hitpoints",100000,150000,0},
		{"useCount",1,1,0}
	},
	customizationStringNames = {},
	customizationValues = {}
}

addLootItemTemplate("meatlump_vibro_motor", meatlump_vibro_motor)
