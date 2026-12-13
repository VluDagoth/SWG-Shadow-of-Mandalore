PoiHuntingJunkDealersScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "PoiHuntingJunkDealersScreenPlay",
	respawnTime = 60,

	-- Each listed coordinate is the preferred point 50m east of the exterior
	-- approach anchor. Startup checks the full 50m ring and uses its flattest spot.
	-- Lok Imperial Outpost is omitted because it already has a Junk Dealer.
	dealers = {
		{ "corellia", "Rebel Hideout", -6480, 5967 },
		{ "corellia", "Lord Nyax Stronghold", 1409, -326 },
		{ "corellia", "Rogue CorSec Base", 5260, 1590 },
		{ "dantooine", "The Warren", -500, -3835 },
		{ "dantooine", "Abandoned Rebel Base", -6776, 5517 },
		{ "dantooine", "Mokk Stronghold", -7001, -3345 },
		{ "dathomir", "Nightsister Stronghold / Axkva Min", -4002, -161 },
		{ "dathomir", "Imperial Prison", -6308, 930 },
		{ "dathomir", "Singing Mountain Clan Village", 580, 4205 },
		{ "endor", "Death Watch Bunker", -4605, 4330, "boba_fett" },
		{ "endor", "Marauder Stronghold", -4598, -2273 },
		{ "endor", "Ewok Tree Village", 4590, -2420 },
		{ "lok", "Canyon Corsair Stronghold", -3818, -3820 },
		{ "lok", "Kimogila Town", -25, 2715 },
		{ "naboo", "Weapon Development Facility", -6460, -3280 },
		{ "naboo", "Gungan Temple", -214, 2826 },
		{ "naboo", "Mauler Stronghold", 2960, 1118 },
		{ "rori", "Imperial Encampment", -5515, -5661 },
		{ "rori", "Hyperdrive Research Facility", -1094, 4548 },
		{ "rori", "Rebel Outpost", 3719, -6403 },
		{ "talus", "Mandalorian Covert / Lost Village", 4258, 1100 },
		{ "talus", "Imperial-Rebel Battlefield", -2545, 3724 },
		{ "talus", "Detainment Center", 5039, -6037 },
		{ "tatooine", "Fort Tusken", -3930, 6260 },
		{ "tatooine", "Krayt Graveyard", 7558, 4535 },
		{ "tatooine", "Jabba's Palace", -5845, -6228 },
		{ "yavin4", "Geonosian Laboratory", -6439, -417 },
		{ "yavin4", "Exar Kun Temple", 5126, 5537 },
		{ "yavin4", "Woolamander Temple", 575, -642 },
	}
}

registerScreenPlay("PoiHuntingJunkDealersScreenPlay", true)

function PoiHuntingJunkDealersScreenPlay:start()
	for i = 1, #self.dealers do
		local dealer = self.dealers[i]

		if isZoneEnabled(dealer[1]) then
			self:spawnDealer(dealer)
		end
	end
end

function PoiHuntingJunkDealersScreenPlay:spawnDealer(dealer)
	local planet = dealer[1]
	local name = dealer[2]
	local anchorX = dealer[3] - 50
	local anchorY = dealer[4]
	local pDealer = spawnMobile(planet, "junk_dealer", self.respawnTime, dealer[3], 0, dealer[4], 90, 0)

	if pDealer == nil then
		print("[POI JUNK DEALER ERROR] Could not spawn dealer at " .. name)
		return
	end

	local bestX = dealer[3]
	local bestY = dealer[4]
	local bestHeight = getTerrainHeight(pDealer, bestX, bestY)
	local bestVariation = 999999

	for step = 0, 15 do
		local angle = math.rad(step * 22.5)
		local x = anchorX + math.cos(angle) * 50
		local y = anchorY + math.sin(angle) * 50
		local height = getTerrainHeight(pDealer, x, y)
		local minHeight = height
		local maxHeight = height
		local samples = {
			{ x + 2, y }, { x - 2, y },
			{ x, y + 2 }, { x, y - 2 }
		}

		for i = 1, #samples do
			local sampleHeight = getTerrainHeight(pDealer, samples[i][1], samples[i][2])
			minHeight = math.min(minHeight, sampleHeight)
			maxHeight = math.max(maxHeight, sampleHeight)
		end

		local variation = maxHeight - minHeight

		if variation < bestVariation then
			bestX = x
			bestY = y
			bestHeight = height
			bestVariation = variation
		end
	end

	if bestVariation > 1.5 then
		print("[POI JUNK DEALER WARNING] " .. name .. " best 50m placement still has " .. bestVariation .. "m terrain variation")
	end

	print("[POI JUNK DEALER] " .. name .. " positioned at " .. bestX .. ", " .. bestY .. ", elevation " .. bestHeight)
	SceneObject(pDealer):teleport(bestX, bestHeight, bestY, 0)
	-- Native respawn must return to the terrain-adjusted location, not the
	-- provisional point used to obtain a creature for terrain queries.
	AiAgent(pDealer):setHomeLocation(bestX, bestHeight, bestY, 0)

	if dealer[5] ~= nil then
		local companionX = bestX + 2
		local companionHeight = getTerrainHeight(pDealer, companionX, bestY)
		local pCompanion = spawnMobile(planet, dealer[5], self.respawnTime, companionX, companionHeight, bestY, -90, 0)

		if pCompanion == nil then
			print("[POI JUNK DEALER ERROR] Could not spawn companion at " .. name)
		else
			print("[POI JUNK DEALER COMPANION] " .. dealer[5] .. " at " .. name .. " positioned at " .. companionX .. ", " .. bestY .. ", elevation " .. companionHeight)
		end
	end
end
