vlu_talus_frontline_dispatch = {
	minimumLevel = 0,
	maximumLevel = -1,
	customObjectName = "Talus Frontline Dispatch",
	directObjectTemplate = "object/tangible/furniture/wod_themepark/data_cache.iff",
	craftingValues = {},
	customizationStringNames = {},
	customizationValues = {},
	skillMods = {}
}
addLootItemTemplate("vlu_talus_frontline_dispatch", vlu_talus_frontline_dispatch)

vlu_talus_battlefield_supplies = {
	description = "Talus battlefield supplies and recovered frontline intelligence.",
	minimumLevel = 0,
	maximumLevel = 0,
	lootItems = {
		{itemTemplate = "vlu_talus_frontline_dispatch", weight = 2000000},
		{itemTemplate = "vlu_tarkin_energy_coil", weight = 2000000},
		{itemTemplate = "vlu_tarkin_blast_controller", weight = 2000000},
		{itemTemplate = "vlu_tarkin_coil_rifle_dc15", weight = 2000000},
		{itemTemplate = "vlu_tarkin_phrik_shard", weight = 2000000}
	}
}
addLootGroupTemplate("vlu_talus_battlefield_supplies", vlu_talus_battlefield_supplies)

vlu_talus_battlefield_relics = {
	description = "Rare materiel recovered from the Talus battlefield command line.",
	minimumLevel = 0,
	maximumLevel = 0,
	lootItems = {
		{itemTemplate = "vlu_tarkin_rifle_dc15_schematic", weight = 2000000},
		{itemTemplate = "vlu_tarkin_carbine_dc15_schematic", weight = 2000000},
		{itemTemplate = "vlu_tarkin_pistol_crusader_schematic", weight = 2000000},
		{itemTemplate = "vlu_tarkin_carbine_crusader_schematic", weight = 2000000},
		{itemTemplate = "vlu_tarkin_rifle_crusader_schematic", weight = 2000000}
	}
}
addLootGroupTemplate("vlu_talus_battlefield_relics", vlu_talus_battlefield_relics)
