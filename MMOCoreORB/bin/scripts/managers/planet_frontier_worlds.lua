-- Generated from the paired frontier world charts.
local worlds = {}
worlds.kashyyyk = {
	weatherEnabled = 1,
	gcwEnabled = 1,
	outpostRegionNames = { },
	planetTravelPoints = {
		{name = "Kachirho Starport", x = -669.73, z = 18.85, y = -148.48, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
		{name = "Imperial Fortress", x = -5893.73, z = 46, y = 166.03, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
	},
	badgeAreas = {
		{"exp_kash_kachirho_found",-669,-148,0,30,254},
	},
	navAreas = {
	},
	planetObjects = {
	}
}

worlds.mustafar = {
	weatherEnabled = 1,
	gcwEnabled = 1,
	outpostRegionNames = { },
	planetTravelPoints = {
		{name = "Mensix Mining Facility", x = -2475, z = 230.1, y = 1624.7, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
		{name = "Mustafar Bandit Outpost", x = 5060, z = 183, y = -2366, interplanetaryTravelAllowed = 1, incomingTravelAllowed = 1},
	},
	badgeAreas = {
		{"exp_must_mustafar_found",-2475,1624.7,0,30,255},
	},
	navAreas = {
	},
	planetObjects = {
	}
}

worlds.ordmantell = {
    weatherEnabled=1, gcwEnabled=1, outpostRegionNames={},
    planetTravelPoints={
        {name="Worlport Landing", x=830, z=93, y=-1220, interplanetaryTravelAllowed=1, incomingTravelAllowed=1},
    },
    badgeAreas={
        {"exp_missing_manifest", 1150, 2020, 0, 30, 218},
        {"exp_breakers_cut", -2780, 1420, 0, 30, 219},
        {"exp_rustwater_beacon", 3360, -3040, 0, 30, 220},
    },
    navAreas={
        {"ordmantell_landing", 830, -1220, 220},
        {"missing_manifest", 1150, 2020, 100},
        {"breakers_cut", -2780, 1420, 100},
        {"rustwater_beacon", 3360, -3040, 100},
    },
    planetObjects={}
}
return worlds
