kimo_tissue_common = {
	minimumLevel = 0,
	maximumLevel = -1,
	customObjectName = "Kimogila Tissue",
	directObjectTemplate = "object/tangible/component/weapon/blaster_power_handler_enhancement_krayt.iff",
	craftingValues = {
		{"maxdamage",28,40,0},
		{"attackspeed",0,-1.2,1},
		{"useCount",1,13,0},
	},
	customizationStringNames = {},
	customizationValues = {}
}

addLootItemTemplate("kimo_tissue_common", kimo_tissue_common)
