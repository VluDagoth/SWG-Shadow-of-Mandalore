death_watch_overlord_armor_reward_set = {
	description = "Guaranteed full Death Watch Mandalorian armor quest reward",
	minimumLevel = 0,
	maximumLevel = 0,
	lootItems = {
		-- LootGroupTemplate stores entries in key order. The alphabetically first
		-- template carries the weight so createLootSet starts at index zero and
		-- grants all ten armor pieces exactly once.
		{itemTemplate = "death_watch_looted_mandalorian_helmet", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_chest_plate", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_leggings", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_shoes", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_gloves", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_belt", weight = 10000000},
		{itemTemplate = "death_watch_looted_mandalorian_bicep_l", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_bicep_r", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_bracer_l", weight = 0},
		{itemTemplate = "death_watch_looted_mandalorian_bracer_r", weight = 0},
	}
}

addLootGroupTemplate("death_watch_overlord_armor_reward_set", death_watch_overlord_armor_reward_set)
