-- Direct rewards instead of a non-opening crate shell.

eventplayercrate = {
	description = "",
	minimumLevel = 0,
	maximumLevel = 0,
	lootItems = {
		{groupTemplate = "lootcollectiontierthree", weight = 1388889},
		{groupTemplate = "lootcollectiontierdiamond", weight = 1000000},
		{groupTemplate = "weapon_component_advanced", weight = 3000000},
		{groupTemplate = "chemistry_component_advanced", weight = 3000000},
		{groupTemplate = "g_named_crystals", weight = 666667},
		{groupTemplate = "krayt_pearls", weight = 555555},
		{groupTemplate = "wearables_all", weight = 388889},
	}
}

addLootGroupTemplate("eventplayercrate", eventplayercrate)
