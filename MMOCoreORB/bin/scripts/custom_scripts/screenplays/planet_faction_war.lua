PlanetFactionWarScreenPlay = ScreenPlay:new {
	numberOfActs = 1,

	screenplayName = "PlanetFactionWarScreenPlay",
}

registerScreenPlay("PlanetFactionWarScreenPlay", true)

-- Per-planet starport / landing-pad centers: {name, x, z, y}
local starports = {
	corellia = {
		{"Coronet Starport", -66.76, 28, -4711.33},
		{"Tyrena Starport", -5003.06, 21, -2228.37},
		{"Kor Vella Starport", -3157.28, 31, 2876.20},
		{"Doaba Guerfel Starport", 3349.89, 308, 5598.14},
	},
	dantooine = {
		{"Mining Outpost", -635.97, 3, 2507.01},
		{"Imperial Outpost", -4208.66, 3, -2350.24},
		{"Agro Outpost", 1569.66, 4, -6415.76},
	},
	dathomir = {
		{"Trade Outpost", 618.89, 6.04, 3092.01},
		{"Science Outpost", -49.02, 18, -1584.73},
	},
	endor = {
		{"Smuggler Outpost", -950.59, 73, 1553.41},
		{"Research Outpost", 3201.66, 24, -3499.76},
	},
	lok = {
		{"Nym's Stronghold", 478.93, 9, 5511.96},
	},
	naboo = {
		{"Keren Starport", 1371.59, 13, 2747.90},
		{"Theed Spaceport", -4858.83, 5.95, 4164.07},
		{"Moenia", 4731.17, 4.17, -4677.54},
		{"Kaadara Starport", 5280.20, -192, 6688.05},
	},
	rori = {
		{"Restuss Starport", 5340, 80, 5734},
		{"Narmle Starport", -5374.07, 80, -2188.61},
		{"Rebel Outpost", 3691.90, 96, -6403.44},
	},
	talus = {
		{"Dearic Starport", 263.58, 6, -2952.13},
		{"Nashal Starport", 4453.72, 2, 5354.33},
		{"Imperial Outpost", -2226, 20, 2319},
	},
	tatooine = {
		{"Bestine Starport", -1361.19, 12, -3600.03},
		{"Mos Eisley Starport", 3521, 5, -4823},
		{"Mos Espa Starport", -2833.16, 5, 2107.38},
		{"Mos Entha Spaceport", 1266.10, 7, 3065.14},
	},
	yavin4 = {
		{"Labor Outpost", -6921.67, 73, -5726.52},
		{"Mining Outpost", -267.24, 35, 4896.30},
		{"Imperial Outpost", 4054.1, 37, -6216.9},
	},
}

-- World POI war zones: dedicated faction bases per planet: {name, x, z, y}
local worldWarZones = {
	corellia = {
		{"Rebel Hideout", -6565.58, 405, 5923.7},
	},
	dantooine = {
		{"Abandoned Rebel Base", -6656.4, 30, 5552.4},
		{"Mokk Stronghold", -7052.2, 2.3, -3334.8},
	},
	dathomir = {
		{"Imperial Prison", -5936.1, 131.5, 986.2},
		{"Nightsister Stronghold", -4059.4, 123.3, -285.0},
	},
	endor = {
		{"Marauder Stronghold", -4702.4, 82, -2284.3},
	},
	lok = {
		{"Imperial Outpost", -1762.0, 11.9, -3087.3},
	},
	naboo = {
		{"Abandoned Imperial Outpost", 964.6, 261.1, -1345.6},
		{"Mauler Stronghold", 2887.8, 77.7, 1190.7},
	},
	rori = {
		{"Imperial Encampment", -5574.1, 75.9, -5759.4},
	},
	talus = {
		{"Corsec vs Flail Battle", 3085.8, 35, 6151.3},
	},
	tatooine = {
		{"Imperial Detachment HQ", -2589.75, 5, 2116.08},
	},
	yavin4 = {
		{"Imperial Base", 4028.7, 37, -6349.5},
	},
}

-- World scatter: compact mixed patrols spread across all major POI areas per planet
-- Points are 200m-grid cluster centroids of every exterior POI spawn on each planet
local worldScatter = {
	corellia = {
		{ 5223.2, 5.0, 1568.0 },
		{ -6468.6, 402.1, 5986.2 },
		{ -6558.9, 401.9, 5868.2 },
		{ -6543.7, 401.5, 5977.7 },
	},
	dantooine = {
		{ -3088.7, 2.5, -5720.3 },
		{ -3862.6, 3.9, -5694.1 },
		{ -3847.7, 3.7, -5728.8 },
		{ 5568.6, 0.5, -652.5 },
		{ 5514.5, 0.4, -707.7 },
		{ -6658.1, 30.0, 5554.9 },
		{ -6817.0, 46.0, 5511.0 },
		{ -7028.4, 2.1, -3293.1 },
		{ -7048.8, 2.5, -3329.7 },
		{ -7187.0, 3.0, -869.1 },
		{ -7186.0, 3.0, -925.4 },
	},
	dathomir = {
		{ 87.3, 312.1, 4684.6 },
		{ -1894.6, 47.5, 3151.9 },
		{ -2009.4, 26.8, 3035.0 },
		{ -1996.6, 39.3, 3184.3 },
		{ -2038.7, 32.7, 3310.1 },
		{ -2163.7, 33.3, 3028.4 },
		{ -2160.9, 27.6, 3209.9 },
		{ 174.3, 149.8, 4037.2 },
		{ 268.7, 226.6, 4154.1 },
		{ 250.7, 385.2, 4338.3 },
		{ 171.2, 415.8, 4585.8 },
		{ 262.1, 266.0, 4828.1 },
		{ -2499.2, 127.1, 1502.0 },
		{ 2483.0, 128.1, -1643.0 },
		{ -2519.3, 128.8, 1488.5 },
		{ -2527.3, 126.4, 1564.6 },
		{ 2559.8, 122.7, -1635.8 },
		{ 2500.0, 117.7, -1745.0 },
		{ -4026.2, 124.2, -166.0 },
		{ -4151.9, 128.2, -119.0 },
		{ 374.3, 176.1, 3979.4 },
		{ 424.4, 256.1, 4170.5 },
		{ 375.0, 367.0, 4321.0 },
		{ 347.9, 339.9, 4752.6 },
		{ 5649.1, 123.4, 1871.0 },
		{ 5672.7, 123.8, 1940.4 },
		{ -5977.8, 130.0, 975.5 },
		{ -6002.5, 155.3, 1162.9 },
		{ 5742.8, 125.0, 1887.2 },
		{ 5726.3, 124.0, 1954.4 },
		{ -6043.8, 130.1, 649.3 },
		{ -6005.3, 127.7, 791.7 },
		{ -6212.5, 124.8, 985.1 },
		{ -6107.0, 112.3, 1273.3 },
		{ -6265.7, 150.0, 1344.9 },
		{ -6232.6, 128.7, 528.0 },
		{ -6262.9, 127.2, 843.1 },
		{ 612.0, 188.3, 4049.9 },
		{ 553.6, 233.2, 4209.4 },
		{ 621.8, 264.2, 4405.5 },
		{ 597.2, 254.1, 4575.2 },
		{ 524.4, 274.9, 4723.6 },
		{ -6388.1, 122.6, 1003.4 },
		{ -6460.6, 129.9, 1103.7 },
		{ -6367.3, 212.6, 1355.1 },
		{ -6436.6, 195.6, 511.6 },
		{ -6377.1, 125.9, 817.5 },
		{ -6539.8, 129.2, 959.5 },
		{ -6632.9, 434.8, 1247.5 },
		{ -6577.3, 211.6, 565.3 },
		{ -6517.4, 133.0, 794.7 },
		{ -6769.6, 525.8, 1036.8 },
		{ -6754.5, 450.3, 803.8 },
		{ 797.7, 190.3, 4208.2 },
		{ 833.8, 190.3, 4328.9 },
	},
	endor = {
		{ -4631.1, 90.8, -2274.0 },
		{ -4708.9, 82.0, -2278.4 },
	},
	lok = {
		{ -87.3, 12.0, 2679.0 },
		{ -56.2, 12.0, 2718.1 },
		{ -1844.7, 13.3, -3055.7 },
		{ -1861.3, 12.9, -3152.5 },
		{ -2084.7, 11.9, -2637.2 },
		{ -2088.8, 11.9, -2809.9 },
		{ -1994.4, 12.1, -3030.8 },
		{ -1977.2, 11.9, -3177.0 },
		{ -2102.2, 11.9, -2642.1 },
		{ 3494.3, 21.0, 2040.2 },
		{ 3466.2, 23.7, 2224.5 },
		{ 3583.6, 12.6, 1993.6 },
		{ 3635.5, 1.0, 2184.7 },
		{ 3632.1, 19.5, 2359.8 },
		{ -3828.2, 12.2, -3827.7 },
		{ -3816.3, 11.9, -3954.3 },
		{ 3870.8, 2.1, 2162.6 },
		{ 3859.5, 30.6, 2336.6 },
		{ -3911.2, 11.9, -3802.2 },
		{ -3916.0, 11.7, -3913.3 },
	},
	naboo = {
		{ -251.4, 12.4, 2832.5 },
		{ 964.6, 261.1, -1345.6 },
		{ -1966.7, 6.4, -5295.0 },
		{ -1982.2, 6.1, -5421.7 },
		{ -309.6, 11.8, 2818.7 },
		{ 2845.9, 97.4, 1068.1 },
		{ 2858.5, 84.6, 1142.0 },
		{ 2931.0, 106.0, 1058.9 },
		{ 2940.7, 86.4, 1134.9 },
		{ -5486.3, -150.0, -73.7 },
		{ -5548.0, -150.0, -13.0 },
	},
	rori = {
		{ -2067.4, 75.8, 3255.5 },
		{ -2058.4, 77.6, 3343.1 },
		{ -2131.2, 76.0, 3271.4 },
		{ -2103.4, 77.5, 3335.2 },
		{ 5445.8, 87.9, 5035.0 },
		{ -5561.8, 75.9, -5774.2 },
		{ -5979.9, 104.6, -1831.9 },
		{ 697.0, 95.6, -2073.6 },
		{ 767.8, 84.7, -2063.8 },
		{ 765.9, 87.8, -2110.1 },
	},
	talus = {
		{ -2418.7, 38.0, 3669.0 },
		{ -2455.5, 41.1, 3867.2 },
		{ -2548.2, 35.8, 3743.1 },
		{ 3038.6, 27.0, 6094.2 },
		{ 3068.8, 34.2, 6130.9 },
		{ 4199.0, 6.2, 999.4 },
		{ 4154.6, 6.0, 1164.3 },
		{ 4212.4, 32.0, 879.2 },
		{ 4330.5, 6.0, 1012.6 },
	},
	tatooine = {
		{ -2580.4, 5.3, 2085.2 },
		{ -2577.6, 5.4, 2115.6 },
		{ -3979.1, 61.2, 6267.6 },
		{ -685.0, 8.0, -6731.0 },
		{ -4521.3, 27.2, -4298.2 },
		{ -4584.5, 35.9, -4413.1 },
		{ -4713.1, 46.5, -4288.3 },
		{ -4747.2, 32.5, -4424.8 },
		{ -5288.3, 8.9, 2668.4 },
		{ -5282.5, 6.0, 2715.9 },
		{ -5335.6, 8.1, 2666.0 },
		{ -5340.8, 6.5, 2730.4 },
		{ 5468.2, 26.4, 2142.5 },
		{ 5671.1, 37.1, 1858.0 },
		{ 5676.1, 34.2, 1918.8 },
		{ 5712.6, 34.7, 1863.4 },
		{ -6081.2, 6.4, 1856.5 },
		{ 5708.7, 31.7, 1916.6 },
		{ -6074.2, 11.0, 1910.9 },
		{ 5775.4, 52.2, 3986.8 },
		{ -6140.0, 7.4, 1854.8 },
		{ -6131.8, 9.8, 1910.2 },
		{ -703.0, 8.0, -6734.0 },
		{ 6570.0, 90.1, 4486.2 },
		{ 6825.9, 35.6, 4257.5 },
		{ 6836.7, 25.4, 4321.8 },
		{ 7003.0, 86.3, 4200.4 },
		{ 7052.1, 21.7, 4376.3 },
		{ 7203.5, 38.3, 4421.5 },
		{ 7407.1, 12.9, 4474.7 },
		{ 7417.3, 7.7, 4597.9 },
		{ 7540.2, 21.7, 4438.1 },
		{ 7517.4, 5.8, 4622.7 },
	},
	yavin4 = {
		{ 4020.5, 36.9, -6249.3 },
		{ 4021.1, 37.5, -6337.1 },
		{ 4023.3, 18.7, -6509.2 },
		{ 455.3, 81.0, -659.7 },
		{ -890.9, 84.8, -2044.0 },
		{ 539.2, 81.0, -673.4 },
	},
}

-- Wild faction camps added to the faction-war system. These use established
-- exterior POI coordinates and are intentionally limited to the four planets
-- requested, leaving the existing city and world-war deployments unchanged.
-- {camp name, squad key, x, z, y}
local wildFactionBases = {
	dathomir = {
		{"Black Sun Camp", "blackSun", 87.3, 312.1, 4684.6},
		{"Death Watch Camp", "deathwatch", -2499.2, 127.1, 1502.0},
		{"Dark Jedi Camp", "darkJedi", 2483.0, 128.1, -1643.0},
		{"Light Jedi Camp", "lightJedi", -5977.8, 130.0, 975.5},
	},
	endor = {
		{"Black Sun Camp", "blackSun", -4631.1, 90.8, -2274.0},
		{"Death Watch Camp", "deathwatch", -4708.9, 82.0, -2278.4},
		{"Dark Jedi Camp", "darkJedi", -4606.1, 90.8, -2274.0},
		{"Light Jedi Camp", "lightJedi", -4733.9, 82.0, -2278.4},
	},
	rori = {
		{"Black Sun Camp", "blackSun", -2067.4, 75.8, 3255.5},
		{"Death Watch Camp", "deathwatch", 5445.8, 87.9, 5035.0},
		{"Dark Jedi Camp", "darkJedi", -5979.9, 104.6, -1831.9},
		{"Light Jedi Camp", "lightJedi", 697.0, 95.6, -2073.6},
	},
	yavin4 = {
		{"Black Sun Camp", "blackSun", 4020.5, 36.9, -6249.3},
		{"Death Watch Camp", "deathwatch", 455.3, 81.0, -659.7},
		{"Dark Jedi Camp", "darkJedi", -890.9, 84.8, -2044.0},
		{"Light Jedi Camp", "lightJedi", 539.2, 81.0, -673.4},
	},
}

-- Large allied battles in remote wilderness. One battle is deployed on each
-- currently enabled faction-war world. {name, x, z, y}
local huttWarBattlefields = {
	dathomir = {{"Expeditionary Clash", 424.4, 256.1, 4170.5}},
	endor = {{"Expeditionary Clash", -4555.0, 88.0, -2390.0}},
	rori = {{"Expeditionary Clash", 765.9, 87.8, -2110.1}},
	yavin4 = {{"Expeditionary Clash", -1030.0, 84.8, -2180.0}},
}

-- Imperial combat squad (KILLER bitmask, imperial faction)
local imperialSquad = {
	"stormtrooper", "stormtrooper_rifleman", "stormtrooper_sniper",
	"stormtrooper_squad_leader", "storm_commando", "dark_trooper",
	"imperial_sergeant", "imperial_sharpshooter", "imperial_army_captain",
	"elite_sand_trooper", "stormtrooper_captain", "stormtrooper_bombardier",
	"imperial_first_lieutenant", "imperial_master_sergeant", "imperial_medic",
	"imperial_warrant_officer_ii",
}

-- Rebel combat squad (KILLER bitmask, rebel faction)
local rebelSquad = {
	"rebel_commando", "rebel_scout", "specforce_marine",
	"rebel_specforce_sergeant", "rebel_specforce_urban_guerrilla", "rebel_colonel",
	"rebel_trooper", "rebel_surface_marshall", "rebel_army_captain",
	"rebel_specforce_pathfinder", "rebel_commando", "rebel_scout",
	"rebel_first_lieutenant", "rebel_master_sergeant", "rebel_medic",
	"rebel_warrant_officer_ii",
}

-- Death Watch squad (AGGRESSIVE + KILLER, attacks everyone)
local deathwatchSquad = {
	"death_watch_bloodguard", "death_watch_wraith", "death_watch_ghost",
	"death_watch_black_sun_assassin", "death_watch_black_sun_guard",
	"death_watch_black_sun_thug", "death_watch_overlord_mines",
}

-- Black Sun, Dark Jedi, and Light Jedi squads use templates already loaded by
-- the server. Death Watch reuses the faction-war squad above.
local blackSunSquad = {
	"black_sun_initiate", "black_sun_smuggler", "black_sun_minion",
	"black_sun_assassin", "black_sun_guard", "black_sun_henchman",
}

local darkJediSquad = {
	"dark_jedi_knight", "dark_jedi_sentinel", "dark_jedi_master",
}

local lightJediSquad = {
	"light_jedi_knight", "light_jedi_sentinel", "light_jedi_master",
}

local wildFactionSquads = {
	blackSun = blackSunSquad,
	deathwatch = deathwatchSquad,
	darkJedi = darkJediSquad,
	lightJedi = lightJediSquad,
}

-- Imperial deployment offsets (north side, one row, kept off the landing pad)
local imperialOffsets = {
	{60, 40}, {75, 50}, {90, 35}, {70, 65},
	{100, 45}, {85, 75}, {110, 50}, {95, 40},
}

-- Rebel deployment offsets (south side, facing imperials, one row)
local rebelOffsets = {
	{-60, -40}, {-75, -50}, {-90, -35}, {-70, -65},
	{-100, -45}, {-85, -75}, {-110, -50}, {-95, -40},
}

-- Death Watch offsets (small flanking ring, larger radius)
local deathwatchOffsets = {
	{150, 0}, {-150, 0}, {0, 150}, {0, -150},
}

-- Compact guard ring for each wild camp. Each member respawns individually.
local wildBaseOffsets = {
	{0, 0}, {18, 12}, {-18, 12}, {22, -14}, {-22, -14}, {0, 26},
}

local warBlackSunSquad = {
	"war_black_sun_assassin", "war_black_sun_guard",
	"war_black_sun_henchman", "war_black_sun_thug",
}

local warDeathWatchSquad = {
	"war_death_watch_bloodguard", "war_death_watch_wraith",
	"war_death_watch_ghost", "war_death_watch_battle_droid",
}

local warHuttSquad = {
	"elite_hutt_expeditionary_member", "elite_hutt_expeditionary_surveyor",
	"elite_hutt_expeditionary_member", "elite_hutt_expeditionary_battle_droid",
	"elite_hutt_expeditionary_battle_droid", "elite_hutt_expeditionary_leader",
}

-- Two broad opposing lines keep the forces close enough to acquire one
-- another while still producing a large, readable battlefield.
local alliedBattleOffsets = {
	{-72, -48}, {-60, -32}, {-48, -16}, {-72, 0}, {-60, 16}, {-48, 32},
	{-72, 48}, {-88, -36}, {-88, -12}, {-88, 12}, {-88, 36}, {-60, 0},
}

local huttBattleOffsets = {
	{72, -48}, {60, -32}, {48, -16}, {72, 0}, {60, 16}, {48, 32},
	{72, 48}, {88, -36}, {88, -12}, {88, 12}, {88, 36}, {60, 0},
}

local battlefieldExplosionEffects = {
	"clienteffect/combat_explosion_lair_large.cef",
	"clienteffect/combat_grenade_thermal_detonator.cef",
	"clienteffect/combat_grenade_proton.cef",
}

function PlanetFactionWarScreenPlay:start()
	self:startWhenReady()
end

function PlanetFactionWarScreenPlay:startWhenReady()
	if self.spawnStarted then return 0 end
	-- Global screenplays start before final city loading. Wait for native
	-- ONLINE state, not an assumed fixed duration, before inspecting regions.
	for planet in pairs(wildFactionBases) do
		if isZoneEnabled(planet) and getPlayerCitySpawnStatus(planet, 0, 0) < 0 then
			createEvent(10000, self.screenplayName, "startWhenReady", nil, "")
			return 0
		end
	end
	self.spawnStarted = true
	self.suppressedCitySpawns = 0
	-- City/starport, POI-war, and scatter deployments are intentionally not
	-- started. They placed hostile NPCs in travel hubs and populated areas.
	-- Retain only the requested wild faction camps on the four selected worlds.
	for planet, bases in pairs(wildFactionBases) do
		if (isZoneEnabled(planet)) then
			for i = 1, #bases do
				self:spawnWildFactionBase(planet, bases[i])
			end
		end
	end

	for planet, battlefields in pairs(huttWarBattlefields) do
		if (isZoneEnabled(planet)) then
			for i = 1, #battlefields do
				self:spawnHuttWarBattle(planet, battlefields[i])
			end
		end
	end
	print("PlanetFactionWarScreenPlay: suppressed custom city/travel spawns " .. self.suppressedCitySpawns)
	return 0
end

function PlanetFactionWarScreenPlay:spawnOutsideCities(planet, mobile, respawn, x, z, y, heading, cell)
	-- Check every actual offset, not just the camp center. This also protects
	-- player cities that overlap otherwise retained wilderness encounters.
	local blocked = getPlayerCitySpawnStatus(planet, x, y) ~= 0
	for _, hub in ipairs(starports[planet] or {}) do
		if (x - hub[2]) ^ 2 + (y - hub[4]) ^ 2 <= 200 ^ 2 then blocked = true end
	end
	if blocked then
		self.suppressedCitySpawns = (self.suppressedCitySpawns or 0) + 1
		return nil
	end
	return spawnMobile(planet, mobile, respawn, x, z, y, heading, cell)
end

function PlanetFactionWarScreenPlay:spawnHuttWarBattle(planet, battlefield)
	local bx, bz, by = battlefield[2], battlefield[3], battlefield[4]
	local respawn = 600
	local alliedForces = {}
	local huttForces = {}

	-- Six Black Sun and six Death Watch allies face twelve elite Hutt troops
	-- and droids: twenty-four combatants per battlefield.
	for i = 1, #alliedBattleOffsets do
		local off = alliedBattleOffsets[i]
		local squad = (i % 2 == 0) and warDeathWatchSquad or warBlackSunSquad
		local npc = squad[((math.floor((i - 1) / 2)) % #squad) + 1]
		local pAlly = self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], 270, 0)
		if pAlly ~= nil then
			table.insert(alliedForces, pAlly)
		end
	end

	for i = 1, #huttBattleOffsets do
		local off = huttBattleOffsets[i]
		local npc = warHuttSquad[((i - 1) % #warHuttSquad) + 1]
		local pHutt = self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], 90, 0)
		if pHutt ~= nil then
			table.insert(huttForces, pHutt)
		end
	end

	-- Start the battle immediately instead of relying on ambient aggro range to
	-- bridge the deliberately broad opposing lines.
	local pairCount = math.min(#alliedForces, #huttForces)
	for i = 1, pairCount do
		AiAgent(alliedForces[i]):addDefender(huttForces[i])
		AiAgent(huttForces[i]):addDefender(alliedForces[i])
	end

	-- Anchor non-damaging atmospheric explosions to the battlefield. Effects
	-- are sent only while a player is nearby, avoiding idle network traffic.
	if pairCount == 0 then return end
	local pBattleArea = spawnActiveArea(planet, "object/active_area.iff", bx, bz, by, 160, 0)
	if pBattleArea ~= nil then
		createEvent(getRandomNumber(8000, 15000), self.screenplayName, "playBattlefieldExplosion", pBattleArea, planet)
	end
end

function PlanetFactionWarScreenPlay:playBattlefieldExplosion(pBattleArea, planet)
	if pBattleArea == nil then
		return
	end

	local nearbyPlayers = SceneObject(pBattleArea):getPlayersInRange(160)
	if #nearbyPlayers > 0 then
		local pViewer = nearbyPlayers[1]
		local blastX = SceneObject(pBattleArea):getWorldPositionX() + getRandomNumber(-70, 70)
		local blastZ = SceneObject(pBattleArea):getWorldPositionZ()
		local blastY = SceneObject(pBattleArea):getWorldPositionY() + getRandomNumber(-55, 55)
		local effect = battlefieldExplosionEffects[getRandomNumber(1, #battlefieldExplosionEffects)]

		playClientEffectLoc(SceneObject(pViewer):getObjectID(), effect, planet, blastX, blastZ, blastY, 0)
	end

	createEvent(getRandomNumber(8000, 15000), self.screenplayName, "playBattlefieldExplosion", pBattleArea, planet)
end

function PlanetFactionWarScreenPlay:spawnWarParty(planet, sp)
	local bx, bz, by = sp[2], sp[3], sp[4]
	local respawn = 600

	-- Imperials
	for i = 1, #imperialOffsets do
		local off = imperialOffsets[i]
		local npc = imperialSquad[((i - 1) % #imperialSquad) + 1]
		self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end

	-- Rebels (opposite side, will engage imperials)
	for i = 1, #rebelOffsets do
		local off = rebelOffsets[i]
		local npc = rebelSquad[((i - 1) % #rebelSquad) + 1]
		self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end

	-- Death Watch (flanking ring)
	for i = 1, #deathwatchOffsets do
		local off = deathwatchOffsets[i]
		local npc = deathwatchSquad[((i - 1) % #deathwatchSquad) + 1]
		self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end
end

-- Small mixed patrol for world scatter points (1 imp + 1 rebel + 1 DW)
function PlanetFactionWarScreenPlay:spawnScatterPatrol(planet, pt)
	local bx, bz, by = pt[1], pt[2], pt[3]
	local respawn = 600
	local scatImpOffsets = { {10, 10} }
	local scatRebOffsets = { {-10, -10} }
	local scatDwOffsets = { {12, -12} }

	for i = 1, #scatImpOffsets do
		local off = scatImpOffsets[i]
		local npc = imperialSquad[getRandomNumber(1, #imperialSquad)]
		self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end

	for i = 1, #scatRebOffsets do
		local off = scatRebOffsets[i]
		local npc = rebelSquad[getRandomNumber(1, #rebelSquad)]
		self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end

	for i = 1, #scatDwOffsets do
		local off = scatDwOffsets[i]
		local npc = deathwatchSquad[getRandomNumber(1, #deathwatchSquad)]
		self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end
end

function PlanetFactionWarScreenPlay:spawnWildFactionBase(planet, base)
	local squad = wildFactionSquads[base[2]]
	if squad == nil then
		return
	end

	local bx, bz, by = base[3], base[4], base[5]
	local respawn = 600

	for i = 1, #wildBaseOffsets do
		local off = wildBaseOffsets[i]
		local npc = squad[((i - 1) % #squad) + 1]
		self:spawnOutsideCities(planet, npc, respawn, bx + off[1], bz, by + off[2], getRandomNumber(0, 359), 0)
	end
end
