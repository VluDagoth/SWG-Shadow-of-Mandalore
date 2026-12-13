VluBigToothEncounter = ScreenPlay:new {
	screenplayName = "VluBigToothEncounter",
	activeKey = "VluBigToothEncounter:activeBoss",
	lastSpawnKey = "VluBigToothEncounter:lastGlobalSpawn",
	initialAmbientDelay = 2 * 60 * 60 * 1000,
	ambientCheckInterval = 6 * 60 * 60 * 1000,
	ambientChance = 1,
	globalCooldown = 72 * 60 * 60,
	stalkInitialDelay = 30 * 60 * 1000,
	stalkCheckInterval = 60 * 60 * 1000,
	stalkRoll = 1000,
	playerStalkCooldown = 7 * 24 * 60 * 60,
	bossLifetime = 6 * 60 * 60 * 1000,
	wildernessSpawns = {
		{x = -5500, z = 15, y = -1780}, {x = 7199, z = 490, y = 3223},
		{x = 5314, z = 27, y = 1408}, {x = -6440, z = 500, y = 7182},
		{x = 1380, z = 98, y = -3193}, {x = -4700, z = 90, y = -4780},
		{x = -6996, z = 570, y = -3059}, {x = -2097, z = 29, y = 3187}
	}
}

registerScreenPlay("VluBigToothEncounter", true)

function VluBigToothEncounter:start()
	deleteData(self.activeKey)
	createEvent(self.initialAmbientDelay, self.screenplayName, "checkAmbientSpawn", nil, "")
end

function VluBigToothEncounter:onPlayerLoggedIn(pPlayer)
	if pPlayer ~= nil then
		createEvent(self.stalkInitialDelay, self.screenplayName, "checkStalkingSpawn", pPlayer, "")
	end
end

function VluBigToothEncounter:getActiveBoss()
	local bossID = readData(self.activeKey)
	if bossID == 0 then return nil end
	local pBoss = getSceneObject(bossID)
	if pBoss == nil then deleteData(self.activeKey) end
	return pBoss
end

function VluBigToothEncounter:isGlobalSpawnReady()
	if self:getActiveBoss() ~= nil then return false end
	local lastSpawn = readData(self.lastSpawnKey)
	return lastSpawn == 0 or (os.time() - lastSpawn) >= self.globalCooldown
end

function VluBigToothEncounter:checkAmbientSpawn(pObject, args)
	if self:isGlobalSpawnReady() and isZoneEnabled("dathomir")
		and getRandomNumber(1, 100) <= self.ambientChance then
		local point = self.wildernessSpawns[getRandomNumber(1, #self.wildernessSpawns)]
		self:spawnBoss(point.x, point.z, point.y, nil)
	end
	createEvent(self.ambientCheckInterval, self.screenplayName, "checkAmbientSpawn", nil, "")
	return 0
end

function VluBigToothEncounter:isEligibleStalkingTarget(pPlayer)
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return false end
	local creature = CreatureObject(pPlayer)
	local x = SceneObject(pPlayer):getWorldPositionX()
	local y = SceneObject(pPlayer):getWorldPositionY()
	local lastStalk = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "lastStalk")) or 0
	return SceneObject(pPlayer):getZoneName() == "dathomir"
		and SceneObject(pPlayer):getParentID() == 0
		and not creature:isInCombat() and not creature:isDead() and not creature:isIncapacitated()
		and getCityRegionAt("dathomir", x, y) == nil
		and getPlayerCitySpawnStatus("dathomir", x, y) == 0
		and (os.time() - lastStalk) >= self.playerStalkCooldown
end

function VluBigToothEncounter:checkStalkingSpawn(pPlayer)
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return end
	if self:isGlobalSpawnReady() and self:isEligibleStalkingTarget(pPlayer)
		and getRandomNumber(1, self.stalkRoll) == 1 then
		local distance = getRandomNumber(35, 50)
		local x = SceneObject(pPlayer):getWorldPositionX() + (getRandomNumber(1, 2) == 1 and -distance or distance)
		local y = SceneObject(pPlayer):getWorldPositionY() + (getRandomNumber(1, 2) == 1 and -distance or distance)
		if getCityRegionAt("dathomir", x, y) == nil and getPlayerCitySpawnStatus("dathomir", x, y) == 0 then
			local z = getTerrainHeight(pPlayer, x, y)
			local pBoss = self:spawnBoss(x, z, y, pPlayer)
			if pBoss ~= nil then
				writeScreenPlayData(pPlayer, self.screenplayName, "lastStalk", tostring(os.time()))
				CreatureObject(pPlayer):sendSystemMessage("Big Tooth has caught your scent and is stalking you!")
			end
		end
	end
	createEvent(self.stalkCheckInterval, self.screenplayName, "checkStalkingSpawn", pPlayer, "")
end

function VluBigToothEncounter:spawnBoss(x, z, y, pTarget)
	if not self:isGlobalSpawnReady() then return nil end
	local pBoss = spawnMobile("dathomir", "vlu_big_tooth", 0, x, z, y, getRandomNumber(360), 0)
	if pBoss == nil then return nil end
	writeData(self.activeKey, SceneObject(pBoss):getObjectID())
	writeData(self.lastSpawnKey, os.time())
	createObserver(OBJECTDESTRUCTION, self.screenplayName, "bossDestroyed", pBoss)
	createEvent(self.bossLifetime, self.screenplayName, "expireBoss", pBoss, "")
	if pTarget ~= nil then
		AiAgent(pBoss):setDefender(pTarget)
		CreatureObject(pBoss):engageCombat(pTarget)
	end
	return pBoss
end

function VluBigToothEncounter:bossDestroyed(pBoss, pKiller)
	if pBoss ~= nil and readData(self.activeKey) == SceneObject(pBoss):getObjectID() then deleteData(self.activeKey) end
	return 0
end

function VluBigToothEncounter:expireBoss(pBoss)
	if pBoss == nil then return end
	if CreatureObject(pBoss):isInCombat() then
		createEvent(30 * 60 * 1000, self.screenplayName, "expireBoss", pBoss, "")
		return
	end
	if readData(self.activeKey) == SceneObject(pBoss):getObjectID() then deleteData(self.activeKey) end
	SceneObject(pBoss):destroyObjectFromWorld()
end
