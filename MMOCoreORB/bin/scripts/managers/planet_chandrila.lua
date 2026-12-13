-- Paired with the archived Vlu Chandrila terrain and world snapshot.
chandrila = {
	weatherEnabled = 0,
	gcwEnabled = 1,
	outpostRegionNames = {},
	planetTravelPoints = {
		{name = "Hanna City", x = 237, z = 6, y = -2937, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
		{name = "Nayli Outpost", x = -5248, z = 19.9, y = 333, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
	},
	-- IDs and labels require the paired Vlu planetary exploration client archive.
	badgeAreas = {
		{"exp_hanna_blue_garden", 686, -2882, 0, 16, 200},
		{"exp_chandrila_hanna_city", 432, -3008, 0, 75, 180},
		{"exp_chandrila_nayli_outpost", -5248, 281, 0, 75, 181},
		{"exp_chandrila_crystal_canyon", 4339, -4281, 0, 75, 182},
		{"exp_chandrila_lake_sahot", 2475, 2303, 0, 75, 183},
		{"exp_chandrila_chandriltech", -80, 4710, 0, 75, 184},
		{"exp_chandrila_gladean_state_park", -5018, 4084, 0, 75, 185},
	},
	navAreas = {
		{"hanna_city", 432, -3008, 550},
		{"nayli_outpost", -5248, 281, 300},
		{"crystal_canyon", 4339, -4281, 150},
		{"lake_sahot", 2475, 2303, 150},
		{"chandriltech_facility", -80, 4710, 300},
		{"gladean_state_park", -5018, 4084, 1000},
	},
	planetObjects = {},
}
