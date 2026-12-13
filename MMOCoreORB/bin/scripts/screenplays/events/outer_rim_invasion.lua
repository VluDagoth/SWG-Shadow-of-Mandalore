OuterRimInvasion = ScreenPlay:new {
	screenplayName = "OuterRimInvasion",
	respawnSeconds = 300,
	initialSpawnDelaySeconds = 30,
	retrySeconds = 60,
	spawnedSlots = {},
	surpriseCheckInterval = 20 * 60 * 1000,
	surpriseInitialDelay = 5 * 60 * 1000,
	surpriseCooldown = 4 * 60 * 60,
	surpriseChance = 20,
	surpriseLifetime = 30 * 60 * 1000,
	surprisePlanets = {
		corellia = true, dantooine = true, dathomir = true, endor = true,
		lok = true, naboo = true, rori = true, talus = true, tatooine = true,
		yavin4 = true, mandalore = true, kaas = true, lothal = true,
		chandrila = true
	},
	surpriseMobiles = {
		black_sun = {
			"vlu_surprise_black_sun_initiate", "vlu_surprise_black_sun_smuggler",
			"vlu_surprise_black_sun_minion", "vlu_surprise_black_sun_assassin",
			"vlu_surprise_black_sun_guard", "vlu_surprise_black_sun_henchman"
		},
		death_watch = {
			"vlu_surprise_death_watch_bloodguard", "vlu_surprise_death_watch_wraith",
			"vlu_surprise_death_watch_ghost", "vlu_surprise_death_watch_assassin",
			"vlu_surprise_death_watch_guard", "vlu_surprise_death_watch_thug",
			"vlu_surprise_death_watch_overlord"
		}
	},
	hubs = {
		{
			name = "Coronet", planet = "corellia",
			sites = {
				{name = "starport", x = -179, z = 28, y = -4689},
				{name = "city", x = -310, z = 28, y = -4635}
			}
		},
		{
			name = "Tyrena", planet = "corellia",
			sites = {
				{name = "starport", x = -5032, z = 21, y = -2317},
				{name = "city", x = -5000, z = 21, y = -2450}
			}
		},
		{
			name = "Mos Eisley", planet = "tatooine",
			sites = {
				{name = "starport", x = 3521, z = 5, y = -4823},
				{name = "city", x = 3248, z = 5, y = -4850}
			}
		},
		{
			name = "Bestine", planet = "tatooine",
			sites = {
				{name = "starport", x = -1306, z = 12, y = -3616},
				{name = "city", x = -1268, z = 12, y = -3531}
			}
		},
		{
			name = "Mos Entha", planet = "tatooine",
			sites = {
				{name = "starport", x = 1305, z = 7, y = 3099},
				{name = "city", x = 1290, z = 7, y = 3138}
			}
		},
		{
			name = "Narmle", planet = "rori",
			sites = {
				{name = "starport", x = -5305, z = 80, y = -2213},
				{name = "city", x = -5287, z = 80, y = -1915}
			}
		},
		{
			name = "Restuss", planet = "rori",
			sites = {
				{name = "starport", x = 5377, z = 80, y = 5667},
				{name = "city", x = 4980, z = 77, y = 5535}
			}
		},
		{
			name = "Theed", planet = "naboo",
			sites = {
				{name = "starport", x = -4831, z = 6, y = 4142},
				{name = "city", x = -5259, z = 6, y = 4187}
			}
		},
		{
			name = "Moenia", planet = "naboo",
			sites = {
				{name = "starport", x = 4806, z = 4, y = -4686},
				{name = "city", x = 4857, z = 4, y = -4702}
			}
		},
		{name = "Science Outpost", planet = "dathomir", sites = {{name = "outpost", x = -70, z = 18, y = -1615}}},
		{name = "Trade Outpost", planet = "dathomir", sites = {{name = "outpost", x = 592, z = 6, y = 3072}}},
		{name = "Research Outpost", planet = "endor", sites = {{name = "outpost", x = 3182, z = 24, y = -3460}}},
		{name = "Smuggler Outpost", planet = "endor", sites = {{name = "outpost", x = -865, z = 76, y = 1575}}},
		{name = "Mining Outpost", planet = "yavin4", sites = {{name = "outpost", x = -255, z = 35, y = 4859}}},
		{name = "Labor Outpost", planet = "yavin4", sites = {{name = "outpost", x = -6925, z = 73, y = -5707}}},
		{
			name = "Nym's Stronghold", planet = "lok",
			sites = {
				{name = "starport", x = 457, z = 3, y = 5452},
				{name = "stronghold", x = 410, z = 12, y = 5030}
			}
		},
		{name = "Imperial Outpost", planet = "lok", sites = {{name = "outpost", x = -1921, z = 12, y = -3079}}}
	},
	offsets = {
		{-22, -18}, {22, -18}, {-28, 4},
		{28, 4}, {-18, 22}, {18, 22}
	}
}

registerScreenPlay("OuterRimInvasion", true)

function OuterRimInvasion:start()
	-- Global screenplays start before every zone is guaranteed to be ready.
	-- Delay the first pass so a transient startup state cannot lose the event.
	createEvent(self.initialSpawnDelaySeconds * 1000, self.screenplayName, "retryUnspawnedSites", nil, "")
end

function OuterRimInvasion:onPlayerLoggedIn(pPlayer)
	if pPlayer ~= nil then
		createEvent(self.surpriseInitialDelay, self.screenplayName, "checkSurpriseEncounter", pPlayer, "")
	end
end

function OuterRimInvasion:checkSurpriseEncounter(pPlayer)
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return end

	local planet = SceneObject(pPlayer):getZoneName()
	local x = SceneObject(pPlayer):getWorldPositionX()
	local y = SceneObject(pPlayer):getWorldPositionY()
	local lastEncounter = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "lastSurpriseEncounter")) or 0
	local eligible = self.surprisePlanets[planet] == true
		and SceneObject(pPlayer):getParentID() == 0
		and getCityRegionAt(planet, x, y) == nil
		and getPlayerCitySpawnStatus(planet, x, y) == 0
		and (os.time() - lastEncounter) >= self.surpriseCooldown

	if eligible and getRandomNumber(100) <= self.surpriseChance then
		self:spawnSurpriseEncounter(pPlayer)
	end
	createEvent(self.surpriseCheckInterval, self.screenplayName, "checkSurpriseEncounter", pPlayer, "")
end

function OuterRimInvasion:spawnSurpriseEncounter(pPlayer)
	local planet = SceneObject(pPlayer):getZoneName()
	local faction = getRandomNumber(1, 2) == 1 and "black_sun" or "death_watch"
	local mobilePool = self.surpriseMobiles[faction]
	local count = getRandomNumber(2, 4)
	local spawned = 0

	for i = 1, count do
		local mobileTemplate = mobilePool[getRandomNumber(1, #mobilePool)]
		local xOffset = getRandomNumber(15, 25) * (getRandomNumber(1, 2) == 1 and -1 or 1)
		local yOffset = getRandomNumber(15, 25) * (getRandomNumber(1, 2) == 1 and -1 or 1)
		local x = SceneObject(pPlayer):getWorldPositionX() + xOffset
		local y = SceneObject(pPlayer):getWorldPositionY() + yOffset
		if getCityRegionAt(planet, x, y) == nil and getPlayerCitySpawnStatus(planet, x, y) == 0 then
			local z = getTerrainHeight(pPlayer, x, y)
			local pMobile = spawnMobile(planet, mobileTemplate, 0, x, z, y, getRandomNumber(360), 0)
			if pMobile ~= nil then
				spawned = spawned + 1
				createEvent(self.surpriseLifetime, self.screenplayName, "despawnSurpriseMobile", pMobile, "")
				if CreatureObject(pPlayer):getFactionStanding(faction) < 5000 then
					AiAgent(pMobile):setDefender(pPlayer)
					CreatureObject(pMobile):engageCombat(pPlayer)
				end
			end
		end
	end

	if spawned > 0 then
		writeScreenPlayData(pPlayer, self.screenplayName, "lastSurpriseEncounter", tostring(os.time()))
		if CreatureObject(pPlayer):getFactionStanding(faction) < 5000 then
			CreatureObject(pPlayer):sendSystemMessage("A hidden " .. (faction == "black_sun" and "Black Sun" or "Death Watch") .. " strike team has ambushed you!")
		end
	end
end

function OuterRimInvasion:despawnSurpriseMobile(pMobile)
	if pMobile ~= nil then SceneObject(pMobile):destroyObjectFromWorld() end
end

function OuterRimInvasion:retryUnspawnedSites(pObject, args)
	-- Do not mistake an incomplete startup spatial index for empty wilderness.
	for _, hub in ipairs(self.hubs) do
		if isZoneEnabled(hub.planet) and getPlayerCitySpawnStatus(hub.planet, 0, 0) < 0 then
			createEvent(self.retrySeconds * 1000, self.screenplayName, "retryUnspawnedSites", nil, "")
			return 0
		end
	end
	local expected = 0
	local spawned = 0
	local suppressed = 0

	for _, hub in ipairs(self.hubs) do
		for _, site in ipairs(hub.sites) do
			if isZoneEnabled(hub.planet) and self:isAllowedSite(hub, site) then
				expected = expected + #self.offsets
				spawned = spawned + self:spawnSite(hub, site)
			else
				suppressed = suppressed + #self.offsets
			end
		end
	end

	print("OuterRimInvasion: active wilderness spawn slots " .. spawned .. "/" .. expected .. "; suppressed city/travel slots " .. suppressed)

	if spawned < expected then
		createEvent(self.retrySeconds * 1000, self.screenplayName, "retryUnspawnedSites", nil, "")
	end

	return 0
end

function OuterRimInvasion:isAllowedSite(hub, site)
	-- Owner removed ALL custom combatants from populated city/travel sites.
	-- Preserve only this existing remote, non-travel Imperial Outpost encounter.
	-- New/unknown sites fail closed instead of silently reintroducing city mobs.
	if hub.planet ~= "lok" or hub.name ~= "Imperial Outpost" or
		site.name ~= "outpost" or site.x ~= -1921 or site.y ~= -3079 then
		return false
	end
	for _, offset in ipairs(self.offsets) do
		if getPlayerCitySpawnStatus(hub.planet, site.x + offset[1], site.y + offset[2]) ~= 0 then return false end
	end
	return true
end

function OuterRimInvasion:spawnSite(hub, site)
	local activeSlots = 0

	if not self:isAllowedSite(hub, site) or not isZoneEnabled(hub.planet) then
		return activeSlots
	end

	for index, offset in ipairs(self.offsets) do
		local slotKey = hub.planet .. ":" .. hub.name .. ":" .. site.name .. ":" .. index

		if self.spawnedSlots[slotKey] then
			activeSlots = activeSlots + 1
		else
			local mobile = "outer_rim_black_sun_elite"
			if index % 2 == 0 then
				mobile = "outer_rim_death_watch_elite"
			end

			local spawnedMobile = spawnMobile(hub.planet, mobile, self.respawnSeconds,
				site.x + offset[1], site.z, site.y + offset[2], getRandomNumber(360), 0)

			if spawnedMobile ~= nil then
				self.spawnedSlots[slotKey] = true
				activeSlots = activeSlots + 1
			end
		end
	end

	return activeSlots
end
