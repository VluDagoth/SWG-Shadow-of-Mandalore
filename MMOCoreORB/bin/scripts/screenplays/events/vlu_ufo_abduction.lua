VluUfoAbduction = ScreenPlay:new {
	screenplayName = "VluUfoAbduction",
	initialDelay = 15 * 60 * 1000,
	checkInterval = 60 * 60 * 1000,
	chance = 2,
	cooldown = 7 * 24 * 60 * 60,
	abductionDelay = 8 * 1000,
	craftLifetime = 12 * 1000,
	eligiblePlanets = {
		chandrila = true, corellia = true, dantooine = true, dathomir = true,
		endor = true, florrum = true, hoth = true, hutta = true,
		jakku = true, kaas = true, lok = true, lothal = true,
		mandalore = true, moraband = true, mustafar = true, naboo = true,
		rori = true, taanab = true, talus = true, tatooine = true,
		yavin4 = true
	},
	destinations = {
		{
			zone = "corellia", name = "Corellia",
			locations = {
				{x = -3138, z = 31, y = 2808},
				{x = -5032, z = 21, y = -2317}
			}
		},
		{
			zone = "dantooine", name = "Dantooine",
			locations = {
				{x = -618, z = 25, y = 2483},
				{x = 1569, z = 4, y = -6408}
			}
		},
		{
			zone = "dathomir", name = "Dathomir",
			locations = {
				{x = -70, z = 18, y = -1615},
				{x = 592, z = 6, y = 3072}
			}
		},
		{
			zone = "endor", name = "Endor",
			locations = {
				{x = 3182, z = 24, y = -3460},
				{x = -865, z = 76, y = 1575}
			}
		},
		{
			zone = "lok", name = "Lok",
			locations = {
				{x = 457, z = 3, y = 5452},
				{x = -1921, z = 12, y = -3079}
			}
		},
		{
			zone = "naboo", name = "Naboo",
			locations = {
				{x = -4831, z = 6, y = 4142},
				{x = 4806, z = 4, y = -4686}
			}
		},
		{
			zone = "rori", name = "Rori",
			locations = {
				{x = -5305, z = 80, y = -2213},
				{x = 5377, z = 80, y = 5667}
			}
		},
		{
			zone = "talus", name = "Talus",
			locations = {
				{x = 335, z = 6, y = -2931},
				{x = 4352, z = 2, y = 532}
			}
		},
		{
			zone = "tatooine", name = "Tatooine",
			locations = {
				{x = 3521, z = 5, y = -4823},
				{x = -1306, z = 12, y = -3616}
			}
		},
		{
			zone = "yavin4", name = "Yavin IV",
			locations = {
				{x = -255, z = 35, y = 4859},
				{x = -6925, z = 73, y = -5707}
			}
		}
	}
}

registerScreenPlay("VluUfoAbduction", false)

function VluUfoAbduction:onPlayerLoggedIn(pPlayer)
	if pPlayer ~= nil then
		-- A disconnect during the eight-second beam sequence must not leave the
		-- character permanently marked as an abduction already in progress.
		self:clearPending(pPlayer)
		createEvent(self.initialDelay, self.screenplayName, "checkPlayer", pPlayer, "")
	end
end

function VluUfoAbduction:isEligible(pPlayer)
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return false end

	local creature = CreatureObject(pPlayer)
	local zone = SceneObject(pPlayer):getZoneName()
	local x = SceneObject(pPlayer):getWorldPositionX()
	local y = SceneObject(pPlayer):getWorldPositionY()
	local lastAbduction = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "lastAbduction")) or 0

	return self.eligiblePlanets[zone] == true
		and SceneObject(pPlayer):getParentID() == 0
		and not creature:isInCombat()
		and not creature:isDead()
		and not creature:isIncapacitated()
		and getCityRegionAt(zone, x, y) == nil
		and getPlayerCitySpawnStatus(zone, x, y) == 0
		and readScreenPlayData(pPlayer, self.screenplayName, "pending") ~= "yes"
		and (os.time() - lastAbduction) >= self.cooldown
end

function VluUfoAbduction:checkPlayer(pPlayer)
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return end

	if self:isEligible(pPlayer) and getRandomNumber(100) <= self.chance then
		self:beginAbduction(pPlayer)
	end

	createEvent(self.checkInterval, self.screenplayName, "checkPlayer", pPlayer, "")
end

function VluUfoAbduction:chooseDestination(currentZone)
	local candidates = {}
	for _, destination in ipairs(self.destinations) do
		if destination.zone ~= currentZone and isZoneEnabled(destination.zone) then
			candidates[#candidates + 1] = destination
		end
	end

	if #candidates == 0 then return nil, nil end
	local destination = candidates[getRandomNumber(1, #candidates)]
	local location = destination.locations[getRandomNumber(1, #destination.locations)]
	return destination, location
end

function VluUfoAbduction:beginAbduction(pPlayer)
	if not self:isEligible(pPlayer) then return end

	local currentZone = SceneObject(pPlayer):getZoneName()
	local destination, location = self:chooseDestination(currentZone)
	if destination == nil or location == nil then return end

	writeScreenPlayData(pPlayer, self.screenplayName, "pending", "yes")
	writeScreenPlayData(pPlayer, self.screenplayName, "originZone", currentZone)
	writeScreenPlayData(pPlayer, self.screenplayName, "destinationZone", destination.zone)
	writeScreenPlayData(pPlayer, self.screenplayName, "destinationName", destination.name)
	writeScreenPlayData(pPlayer, self.screenplayName, "destinationX", tostring(location.x))
	writeScreenPlayData(pPlayer, self.screenplayName, "destinationZ", tostring(location.z))
	writeScreenPlayData(pPlayer, self.screenplayName, "destinationY", tostring(location.y))

	local x = SceneObject(pPlayer):getWorldPositionX()
	local y = SceneObject(pPlayer):getWorldPositionY()
	local z = SceneObject(pPlayer):getWorldPositionZ()
	local pCraft = spawnSceneObject(currentZone, "object/static/vehicle/player_shuttle.iff",
		x + 8, z + 18, y + 8, 0, math.rad(getRandomNumber(360)))
	if pCraft ~= nil then
		createEvent(self.craftLifetime, self.screenplayName, "despawnCraft", pCraft, "")
	end

	CreatureObject(pPlayer):playEffect("clienteffect/space_command/shp_shocked_01.cef", "")
	CreatureObject(pPlayer):sendSystemMessage("A UFO has found you. An alien tractor beam locks on and begins pulling you aboard!")
	createEvent(self.abductionDelay, self.screenplayName, "transportPlayer", pPlayer, "")
end

function VluUfoAbduction:transportPlayer(pPlayer)
	if pPlayer == nil or readScreenPlayData(pPlayer, self.screenplayName, "pending") ~= "yes" then return end

	local creature = CreatureObject(pPlayer)
	local originZone = readScreenPlayData(pPlayer, self.screenplayName, "originZone")
	if SceneObject(pPlayer):getZoneName() ~= originZone or SceneObject(pPlayer):getParentID() ~= 0
		or creature:isInCombat() or creature:isDead() or creature:isIncapacitated() then
		self:clearPending(pPlayer)
		return
	end

	local destinationZone = readScreenPlayData(pPlayer, self.screenplayName, "destinationZone")
	local x = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "destinationX"))
	local z = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "destinationZ"))
	local y = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "destinationY"))
	if destinationZone == "" or x == nil or z == nil or y == nil or not isZoneEnabled(destinationZone) then
		self:clearPending(pPlayer)
		return
	end

	if creature:isRidingMount() then creature:dismount() end
	creature:playEffect("clienteffect/space_command/shp_shocked_01.cef", "")
	SceneObject(pPlayer):switchZone(destinationZone, x, z, y, 0)
	createEvent(2 * 1000, self.screenplayName, "announceArrival", pPlayer, "")
end

function VluUfoAbduction:announceArrival(pPlayer)
	if pPlayer == nil or readScreenPlayData(pPlayer, self.screenplayName, "pending") ~= "yes" then return end

	local destinationZone = readScreenPlayData(pPlayer, self.screenplayName, "destinationZone")
	local destinationName = readScreenPlayData(pPlayer, self.screenplayName, "destinationName")
	if SceneObject(pPlayer):getZoneName() == destinationZone then
		writeScreenPlayData(pPlayer, self.screenplayName, "lastAbduction", tostring(os.time()))
		CreatureObject(pPlayer):playEffect("clienteffect/space_command/shp_shocked_01.cef", "")
		CreatureObject(pPlayer):sendSystemMessage("You were kidnapped by aliens and dumped on " .. destinationName .. ". You are missing a toe now after your UFO abduction!")
	else
		CreatureObject(pPlayer):sendSystemMessage("The alien tractor beam flickers and releases you before the UFO can escape.")
	end
	self:clearPending(pPlayer)
end

function VluUfoAbduction:clearPending(pPlayer)
	deleteScreenPlayData(pPlayer, self.screenplayName, "pending")
	deleteScreenPlayData(pPlayer, self.screenplayName, "originZone")
	deleteScreenPlayData(pPlayer, self.screenplayName, "destinationZone")
	deleteScreenPlayData(pPlayer, self.screenplayName, "destinationName")
	deleteScreenPlayData(pPlayer, self.screenplayName, "destinationX")
	deleteScreenPlayData(pPlayer, self.screenplayName, "destinationZ")
	deleteScreenPlayData(pPlayer, self.screenplayName, "destinationY")
end

function VluUfoAbduction:despawnCraft(pCraft)
	if pCraft ~= nil then SceneObject(pCraft):destroyObjectFromWorld() end
end
