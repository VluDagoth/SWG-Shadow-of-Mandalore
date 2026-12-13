PlanetTravelHubsScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "PlanetTravelHubsScreenPlay",
}

registerScreenPlay("PlanetTravelHubsScreenPlay", true)

-- Supplemental hubs use standard Core3 terminal templates. Hoth's restored
-- outpost supplies its native terminal, collector and shuttle as child objects.
local travelHubs = {
	chandrila = {
		{237, 6, -2937}, -- Hanna City outdoor starport approach
		{-5248, 19.9, 333}, -- Nayli outdoor starport approach
	},
	mandalore = {
		{-5689, 0, -5034}, -- Bralsin
		{1568, 4, -6415}, -- Keldabe Starport
		{1432, 1.9, -6163}, -- Keldabe Shuttleport
		{6275, 1, -6211, terrain=true}, -- Sundari
		{-6648, 30, 5583}, -- Norg Bral
		{4713, 2, 7154}, -- Enceri
		{1068, 1, 2733, terrain=true}, -- Shuror
	},
	taanab = {
		{2100, 45, 5400}, -- Pandath
		{3610, 31.7, -5425}, -- Starhunter Station
	},
	hutta = {
		{-767, 80, 1680}, -- Bilbousa outdoor starport plaza, south of its entrance guards
	},
}

function PlanetTravelHubsScreenPlay:start()
	-- Do not create a second shuttle/collector over the snapshot's native ones.
	if isZoneEnabled("hoth") then VluHothWorld:isReady() end
	for planet, hubs in pairs(travelHubs) do
		if isZoneEnabled(planet)
			and (planet ~= "taanab" or VluTaanabWorld:isReady())
			and (planet ~= "hutta" or VluHuttaWorld:isReady())
			and (planet ~= "mandalore" or VluMandaloreWorld:isReady())
			and (planet ~= "chandrila" or VluChandrilaWorld:isReady()) then
			local ready = 0
			for _, hub in ipairs(hubs) do
				if self:spawnHub(planet, hub[1], hub[2], hub[3], hub.terrain) then ready = ready + 1 end
			end
			if planet == "chandrila" or planet == "mandalore" then
				print("Vlu planet travel: " .. planet .. " hubs ready " .. ready .. "/" .. #hubs)
			end
		end
	end
end

function PlanetTravelHubsScreenPlay:spawnHub(planet, x, z, y, terrain)
	local pTerminal = spawnSceneObject(planet, "object/tangible/terminal/terminal_travel.iff", x - 3, z, y, 0, math.pi)
	local collectorZ, shuttleZ = z, z
	if terrain and pTerminal then
		SceneObject(pTerminal):teleport(x - 3, getTerrainHeight(pTerminal, x - 3, y), y, 0)
		collectorZ = getTerrainHeight(pTerminal, x + 3, y)
		shuttleZ = getTerrainHeight(pTerminal, x, y + 20)
	end
	local pCollector = spawnSceneObject(planet, "object/tangible/travel/ticket_collector/ticket_collector.iff", x + 3, collectorZ, y, 0, math.pi)
	-- A real shuttle is required: ShuttleZoneComponent binds it to the
	-- nearest PlanetTravelPoint, allowing ticket creation and boarding.
	local pShuttle = spawnSceneObject(planet, "object/mobile/player_transport.iff", x, shuttleZ, y + 20, 0, math.pi)
	return pTerminal ~= nil and pCollector ~= nil and pShuttle ~= nil
end
