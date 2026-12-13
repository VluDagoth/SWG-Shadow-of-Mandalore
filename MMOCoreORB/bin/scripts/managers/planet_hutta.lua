-- Nal Hutta definition for the paired Vlu world archive. Activation remains a
-- separate release step; the screenplay guard prevents partial-world spawns.
hutta = {
	weatherEnabled = 1,
	gcwEnabled = 1,
	outpostRegionNames = {},
	planetTravelPoints = {
		{name = "Bilbousa", x = -767, z = 80, y = 1680, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
	},
	-- Paired with the Vlu Nal Hutta badge map and localized character-sheet labels.
	badgeAreas = {
		{"exp_green_lantern_market", -780, 1479, 0, 20, 198},
		{"exp_hutta_bilbousa", -746, 1645, 0, 75, 177},
		{"exp_hutta_spice_mine", 1500, 4288, 0, 75, 178},
		{"exp_hutta_eastern_grime", 4892, 1757, 0, 100, 179},
	},
	navAreas = {
		{"bilbousa", -746, 1645, 700},
		{"abandoned_spice_mine", 1500, 4288, 200},
		{"eastern_grime", 4892, 1757, 450},
	},
	planetObjects = {},
}
