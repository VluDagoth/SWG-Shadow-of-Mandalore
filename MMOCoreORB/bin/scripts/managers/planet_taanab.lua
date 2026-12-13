-- Archived Taanab world, integrated without replacing existing planet tables.
taanab = {
	weatherEnabled = 0,
	gcwEnabled = 1,
	outpostRegionNames = {},
	planetTravelPoints = {
		{name = "Pandath", x = 2100, z = 45, y = 5400, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
		{name = "Starhunter Station", x = 3610, z = 31.7, y = -5425, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
	},
	-- Archived exploration locations; new persistent IDs avoid existing Vlu badges.
	-- Paired with vlu-planet-navigation-20260922 client badge map and labels.
	badgeAreas = {
		{"exp_solitary_stone", 264, -6182, 0, 24, 199},
		{"exp_tan_pan", 2100, 5400, 0, 50, 171},
		{"exp_tan_downed_ship", 3293, -1324, 0, 75, 172},
		{"exp_tan_mine", -2609, -1305, 0, 75, 173},
		{"exp_tan_hexfarms", -3000, -105, 0, 75, 174},
		{"exp_tan_great_herd", 5537, -4958, 0, 100, 175},
		{"exp_tan_canyonlands", -2590, 3705, 0, 50, 176},
	},
	navAreas = {
		{"pandath", 2000, 5400, 300},
		{"starhunter_station", 3763, -5425, 300},
		{"hex_farms", -3000, -105, 300},
		{"great_herd", 5537, -4958, 300},
		{"downed_ship", 3293, -1324, 150},
		{"mine", -2609, -1305, 200},
		{"norulac_cave", -850, 7200, 150},
		{"painted_hills", -2590, 3705, 50},
	},
	planetObjects = {},
}
