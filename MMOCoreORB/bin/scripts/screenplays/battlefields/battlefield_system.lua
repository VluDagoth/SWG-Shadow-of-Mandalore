BattlefieldSystem = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "BattlefieldSystem",
	activationPadding = 96,
	battleDuration = 3600,
	victoryCooldownDelay = 1800,
	objectiveResolutionDelay = 1000,
	reinforcementDelay = 90,
	earnedFrsRetryBaseDelay = 5,
	earnedFrsRetryMaxDelay = 60,
	objectiveCondition = 5000000,
	soldierKillReward = 500,
	loserReward = 100000,
	armyFrontOffset = 12,
	armyColumnSpacing = 9,
	walkerFrontOffset = 16,
	winnerReward = 300000,
	planetaryControlReward = 5,
	constructionCapPerFaction = 12,
	sites = {
		{ "corellia_agrilat", "Agrilat Swamp PvP Battlefield", "corellia", 3784, 380, -4048, 128 },
		{ "corellia_riverside", "Rebel Riverside Fort PvE Battlefield", "corellia", -1856, 7, -1232, 128 },
		{ "corellia_mountain", "Mountain Fortress PvE Battlefield", "corellia", 246, 50, 4552, 128 },
		{ "corellia_southern", "Southern Corellian Battlefield", "corellia", -3570, 30, -2615, 128 },
		{ "naboo_northern", "Northern Naboo Battlefield", "naboo", -5032, -207, 6632, 128 },
		{ "naboo_lake", "Naboo Lake Battlefield", "naboo", -4168, 45, -589, 128 },
		{ "naboo_southern", "Southern Naboo Grand Battlefield", "naboo", -3776, 10, -5344, 256 },
		{ "tatooine_eastern", "Eastern Tatooine Grand Battlefield", "tatooine", 4949, 34, 4643, 256 },
		{ "tatooine_northern", "Northern Tatooine Battlefield", "tatooine", 2396, 0, 4238, 128 },
		{ "tatooine_central", "Central Tatooine Battlefield", "tatooine", -1873, 20, -585, 128 },
		{ "tatooine_western", "Western Tatooine Battlefield", "tatooine", -2739, 34, -1560, 128 },
		{ "dathomir", "Dathomir Battlefield", "dathomir", 4245, 79, -3725, 128 },
		{ "yavin_temple", "Yavin Temple Grand Battlefield", "yavin4", -4230, 103, 3755, 256 },
		{ "yavin_highlands", "Yavin Highlands Grand Battlefield", "yavin4", 3791, 868, -2416, 256 },
		{ "talus_northern", "Northern Talus Battlefield", "talus", -491, 0, 4578, 128 },
		{ "talus_rebel", "Talus Rebel Battlefield", "talus", -5331, 43, 2799, 128 },
		{ "talus_southern", "Southern Talus Grand Battlefield", "talus", -3342, 26, -3141, 256 },
		{ "rori_northern", "Northern Rori Grand Battlefield", "rori", -2306, 79, 6467, 256 },
		{ "rori_eastern", "Eastern Rori Battlefield", "rori", 2955, 108, -1249, 128 },
		{ "rori_southern", "Southern Rori Battlefield", "rori", -3424, 100, -6129, 128 },
		{ "endor", "Endor Battlefield", "endor", -3677, 17, -4393, 128 },
	},
	imperialForces = {
		"fbase_stormtrooper_rifleman_extreme", "fbase_stormtrooper_medic_extreme",
		"fbase_stormtrooper_sniper_extreme", "fbase_storm_commando_extreme",
		"fbase_elite_dark_trooper_extreme", "fbase_stormtrooper_captain_extreme",
	},
	rebelForces = {
		"fbase_rebel_soldier_extreme", "fbase_rebel_rifleman_extreme",
		"fbase_rebel_elite_heavy_trooper_extreme", "fbase_rebel_commando_extreme",
		"fbase_rebel_grenadier_extreme", "fbase_rebel_army_captain_extreme",
	},
	objectives = {
		imperial = {
			"object/installation/battlefield/destructible/bfield_target_power_generator.iff",
			"object/installation/battlefield/destructible/barracks/storm_trooper_barracks.iff",
			"object/installation/battlefield/destructible/imperial_gate_house.iff",
		},
		rebel = {
			"object/installation/battlefield/destructible/bfield_target_power_transformer_01.iff",
			"object/installation/battlefield/destructible/barracks/rebel_infantry_barracks.iff",
			"object/installation/battlefield/destructible/rebel_gate_house.iff",
		},
	},
	construction = {
		{ "Reinforced Wall (250 FP)", "object/installation/battlefield/destructible/bfield_wall_strong.iff", 250 },
		{ "Defensive Tower (500 FP)", "object/installation/battlefield/destructible/turret_tower_small.iff", 500 },
		{ "Power Generator (750 FP)", "object/installation/battlefield/destructible/bfield_target_power_generator.iff", 750 },
	},
}

registerScreenPlay("BattlefieldSystem", false)

function BattlefieldSystem:start()
	for i = 1, #self.sites do
		if isZoneEnabled(self.sites[i][3]) then self:initializeSite(i) end
	end
	createEvent(60 * 1000, self.screenplayName, "startNextBattle", nil, "")
end

function BattlefieldSystem:key(site, suffix)
	return "battlefield:" .. site[1] .. ":" .. suffix
end

function BattlefieldSystem:terrainHeight(site, x, y)
	local pMarker = getSceneObject(readData(self:key(site, "marker")))
	if pMarker == nil then return site[5] end
	return getTerrainHeight(pMarker, x, y)
end

function BattlefieldSystem:initializeSite(index)
	local site = self.sites[index]
	local pOldMarker = getSceneObject(readData(self:key(site, "marker")))
	if pOldMarker ~= nil then SceneObject(pOldMarker):destroyObjectFromWorld() end
	local pOldArea = getSceneObject(readData(self:key(site, "area")))
	if pOldArea ~= nil then SceneObject(pOldArea):destroyObjectFromWorld() end
	deleteData(self:key(site, "marker"))
	deleteData(self:key(site, "area"))
	self:cleanupBattle(index)
	local markerTemplate = "object/battlefield_marker/battlefield_marker_" .. site[7] .. "m.iff"
	local pMarker = spawnSceneObject(site[3], markerTemplate, site[4], site[5], site[6], 0, 0)
	local pArea = spawnActiveArea(site[3], "object/active_area.iff", site[4], site[5], site[6], site[7] + self.activationPadding, 0)
	if pMarker ~= nil then writeData(self:key(site, "marker"), SceneObject(pMarker):getObjectID()) end
	if pArea ~= nil then
		writeData(self:key(site, "area"), SceneObject(pArea):getObjectID())
		writeData(SceneObject(pArea):getObjectID() .. ":battlefieldSite", index)
		createObserver(ENTEREDAREA, self.screenplayName, "enteredBattlefield", pArea)
		createObserver(EXITEDAREA, self.screenplayName, "exitedBattlefield", pArea)
	end
	writeData(self:key(site, "state"), 0)
	writeData(self:key(site, "imperialObjectives"), 0)
	writeData(self:key(site, "rebelObjectives"), 0)
end

function BattlefieldSystem:enteredBattlefield(pArea, pPlayer)
	if pArea == nil or pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return 0 end
	local index = readData(SceneObject(pArea):getObjectID() .. ":battlefieldSite")
	local site = self.sites[index]
	if site == nil then return 0 end
	if readData(self:key(site, "state")) ~= 1 then
		CreatureObject(pPlayer):sendSystemMessage(site[2] .. " is not the currently active rotating battlefield.")
		return 0
	end
	CreatureObject(pPlayer):sendSystemMessage("Entering " .. site[2] .. ". Destroy all three enemy objectives to claim victory.")
	local faction = CreatureObject(pPlayer):getFaction()
	if faction == FACTIONIMPERIAL or faction == FACTIONREBEL then
		writeData(SceneObject(pPlayer):getObjectID() .. ":activeBattlefield", index)
		local previousStatus = TangibleObject(pPlayer):isOvert() and 2 or (TangibleObject(pPlayer):isCovert() and 1 or 0)
		writeData(SceneObject(pPlayer):getObjectID() .. ":battlefieldPreviousFactionStatus", previousStatus + 1)
		CreatureObject(pPlayer):setFactionStatus(2)
		createObserver(LOGGEDOUT, self.screenplayName, "playerLoggedOut", pPlayer, 1)
		self:registerParticipant(site, pPlayer)
	else
		CreatureObject(pPlayer):sendSystemMessage("You are observing as a neutral. Join the Empire or Rebel Alliance to fight and earn battlefield rewards.")
	end
	return 0
end

function BattlefieldSystem:registerParticipant(site, pPlayer)
	local playerID = SceneObject(pPlayer):getObjectID()
	local round = readData(self:key(site, "round"))
	if readData(playerID .. ":battlefieldRound:" .. site[1]) == round then return end
	local count = readData(self:key(site, "participantCount")) + 1
	writeData(self:key(site, "participantCount"), count)
	writeData(self:key(site, "participant:" .. count), playerID)
	writeStringSharedMemory(self:key(site, "participantFaction:" .. count), CreatureObject(pPlayer):getFaction() == FACTIONIMPERIAL and "imperial" or "rebel")
	writeData(playerID .. ":battlefieldRound:" .. site[1], round)
end

function BattlefieldSystem:markQualifiedParticipant(index, pActor)
	local site = self.sites[index]
	if site == nil or pActor == nil or readData(self:key(site, "state")) ~= 1 then return nil end
	local pPlayer = pActor
	if not SceneObject(pPlayer):isPlayerCreature() then
		if not SceneObject(pPlayer):isCreatureObject() then return nil end
		pPlayer = CreatureObject(pPlayer):getOwner()
	end
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return nil end
	local playerID = SceneObject(pPlayer):getObjectID()
	if readData(playerID .. ":activeBattlefield") ~= index then return nil end
	local round = readData(self:key(site, "round"))
	if readData(playerID .. ":battlefieldRound:" .. site[1]) ~= round then return nil end
	writeData(playerID .. ":battlefieldQualified:" .. site[1], round)
	return pPlayer
end

function BattlefieldSystem:exitedBattlefield(pArea, pPlayer)
	if pPlayer ~= nil and SceneObject(pPlayer):isPlayerCreature() then
		local playerID = SceneObject(pPlayer):getObjectID()
		local savedStatus = readData(playerID .. ":battlefieldPreviousFactionStatus")
		if savedStatus > 0 then
			CreatureObject(pPlayer):setFactionStatus(savedStatus - 1)
			deleteData(playerID .. ":battlefieldPreviousFactionStatus")
			dropObserver(LOGGEDOUT, self.screenplayName, "playerLoggedOut", pPlayer)
		end
		deleteData(playerID .. ":activeBattlefield")
	end
	return 0
end

function BattlefieldSystem:playerLoggedOut(pPlayer)
	if pPlayer == nil then return 0 end
	local playerID = SceneObject(pPlayer):getObjectID()
	local savedStatus = readData(playerID .. ":battlefieldPreviousFactionStatus")
	if savedStatus > 0 then
		CreatureObject(pPlayer):setFactionStatus(savedStatus - 1)
		deleteData(playerID .. ":battlefieldPreviousFactionStatus")
	end
	deleteData(playerID .. ":activeBattlefield")
	return 0
end

function BattlefieldSystem:activateSite(index)
	local site = self.sites[index]
	if site == nil or readData(self:key(site, "state")) ~= 0 then return end
	local pMarker = getSceneObject(readData(self:key(site, "marker")))
	if pMarker == nil then return end
	local token, eventID = beginEarnedFrsGcwBattle(site[1], pMarker, site[7])
	if token ~= nil and token > 0 and eventID ~= nil and eventID > 0 then
		writeData(self:key(site, "earnedFrsToken"), token)
		writeData(self:key(site, "earnedFrsEventID"), eventID)
	else
		deleteData(self:key(site, "earnedFrsToken"))
		deleteData(self:key(site, "earnedFrsEventID"))
	end
	writeData(self:key(site, "state"), 1)
	writeData(self:key(site, "imperialObjectives"), 0)
	writeData(self:key(site, "rebelObjectives"), 0)
	writeData(self:key(site, "spawnCount"), 0)
	writeData(self:key(site, "participantCount"), 0)
	writeData(self:key(site, "imperialConstructionCount"), 0)
	writeData(self:key(site, "rebelConstructionCount"), 0)
	writeData(self:key(site, "round"), readData(self:key(site, "round")) + 1)
	self:spawnObjectives(index, "imperial", -1)
	self:spawnObjectives(index, "rebel", 1)
	self:spawnArmy(index, "imperial", -1)
	self:spawnArmy(index, "rebel", 1)
end

function BattlefieldSystem:startNextBattle()
	local index = readData("battlefield:rotationIndex") + 1
	if index > #self.sites then index = 1 end
	local attempts = 0
	while attempts < #self.sites and not isZoneEnabled(self.sites[index][3]) do
		index = index + 1
		if index > #self.sites then index = 1 end
		attempts = attempts + 1
	end
	if attempts >= #self.sites then return end

	writeData("battlefield:rotationIndex", index)
	local site = self.sites[index]
	local pSiteMarker = getSceneObject(readData(self:key(site, "marker")))
	if pSiteMarker == nil then
		createEvent(60 * 1000, self.screenplayName, "startNextBattle", nil, "")
		return
	end
	writeData("battlefield:activeSite", index)
	serverBroadcastBattlefield("\\#FF8C00GALACTIC CIVIL WAR ALERT: " .. site[2] .. " is about to begin on " .. site[3] .. ". A battlefield waypoint has been issued.", site[3], site[2], site[4], site[6])
	self:activateSite(index)
	local round = readData(self:key(site, "round"))
	createEvent(self.battleDuration * 1000, self.screenplayName, "battleExpired", pSiteMarker, tostring(index) .. ":" .. tostring(round))
end

function BattlefieldSystem:battleExpired(pSiteMarker, data)
	local separator = string.find(data, ":")
	if separator == nil then return end
	local index = tonumber(string.sub(data, 1, separator - 1))
	local round = tonumber(string.sub(data, separator + 1))
	local site = self.sites[index]
	if site == nil or readData(self:key(site, "state")) ~= 1 or readData(self:key(site, "round")) ~= round then return end

	serverBroadcastGalaxy("\\#FF8C00GALACTIC CIVIL WAR ALERT: " .. site[2] .. " ended in a stalemate. The next battlefield is beginning.")
	self:cleanupBattle(index)
	self:startNextBattle()
end

function BattlefieldSystem:spawnObjectives(index, faction, direction)
	local site = self.sites[index]
	local offsets = { { 0.56, 0 }, { 0.48, 0.20 }, { 0.48, -0.20 } }
	for i = 1, 3 do
		local x = site[4] + direction * site[7] * offsets[i][1]
		local y = site[6] + site[7] * offsets[i][2]
		local pObject = spawnSceneObject(site[3], self.objectives[faction][i], x, self:terrainHeight(site, x, y), y, 0, direction < 0 and 1 or 0)
		if pObject ~= nil then
			local objectID = SceneObject(pObject):getObjectID()
			TangibleObject(pObject):setMaxCondition(self.objectiveCondition)
			TangibleObject(pObject):clearOptionBit(INVULNERABLE)
			TangibleObject(pObject):setConditionDamage(0)
			TangibleObject(pObject):setFaction(faction == "imperial" and FACTIONIMPERIAL or FACTIONREBEL)
			TangibleObject(pObject):setPvpStatusBitmask(1)
			writeData(objectID .. ":battlefieldSite", index)
			writeStringSharedMemory(objectID .. ":battlefieldFaction", faction)
			self:trackSpawnedObject(site, objectID)
			writeData(self:key(site, faction .. "Objectives"), readData(self:key(site, faction .. "Objectives")) + 1)
			createObserver(OBJECTDESTRUCTION, self.screenplayName, "objectiveDestroyed", pObject)
			registerEarnedFrsGcwTarget(readData(self:key(site, "earnedFrsToken")),
					readData(self:key(site, "earnedFrsEventID")), pObject,
					faction == "imperial" and FACTIONIMPERIAL or FACTIONREBEL)
		end
	end
end

function BattlefieldSystem:spawnArmy(index, faction, direction)
	local site = self.sites[index]
	local forceList = faction == "imperial" and self.imperialForces or self.rebelForces
	local count = site[7] >= 256 and 24 or 16
	for i = 1, count do
		local column = math.floor((i - 1) / 4)
		local row = (i - 1) % 4
		local x = site[4] + direction * (self.armyFrontOffset + column * self.armyColumnSpacing)
		local y = site[6] + (row - 1.5) * 9
		local template = forceList[((i - 1) % #forceList) + 1]
		local pMobile = spawnMobile(site[3], template, 0, x, self:terrainHeight(site, x, y), y, direction < 0 and 90 or -90, 0)
		if pMobile ~= nil then self:trackReinforcement(pMobile, index, faction, true) end
	end
	local walkerTemplate = faction == "imperial" and "at_st_pvp" or "at_xt_pvp"
	local walkerCount = site[7] >= 256 and 3 or 2
	for i = 1, walkerCount do
		local x = site[4] + direction * self.walkerFrontOffset
		local y = site[6] + (i - 2) * 18
		local pWalker = spawnMobile(site[3], walkerTemplate, 0, x, self:terrainHeight(site, x, y), y, direction < 0 and 90 or -90, 0)
		if pWalker ~= nil then self:trackReinforcement(pWalker, index, faction, false) end
	end
end

function BattlefieldSystem:trackReinforcement(pMobile, index, faction, isSoldier)
	local site = self.sites[index]
	if site == nil then return end
	local token = readData(self:key(site, "earnedFrsToken"))
	local eventID = readData(self:key(site, "earnedFrsEventID"))
	if token ~= nil and token > 0 and eventID > 0 then
		CreatureObject(pMobile):registerEarnedFrsGcwActor(token, eventID)
	end
	local mobileID = SceneObject(pMobile):getObjectID()
	writeData(mobileID .. ":battlefieldSite", index)
	writeStringSharedMemory(mobileID .. ":battlefieldFaction", faction)
	writeData(mobileID .. ":battlefieldSoldier", isSoldier and 1 or 0)
	self:trackSpawnedObject(self.sites[index], mobileID)
	createObserver(OBJECTDESTRUCTION, self.screenplayName, "reinforcementDestroyed", pMobile)
end

function BattlefieldSystem:trackSpawnedObject(site, objectID)
	local count = readData(self:key(site, "spawnCount")) + 1
	writeData(self:key(site, "spawnCount"), count)
	writeData(self:key(site, "spawn:" .. count), objectID)
end

function BattlefieldSystem:objectiveDestroyed(pObject, pDestroyer)
	if pObject == nil then return 1 end
	local objectID = SceneObject(pObject):getObjectID()
	if readData(objectID .. ":battlefieldObjectiveResolved") == 1 then return 1 end
	local index = readData(objectID .. ":battlefieldSite")
	local faction = readStringSharedMemory(objectID .. ":battlefieldFaction")
	local site = self.sites[index]
	if site == nil or faction == "" or readData(self:key(site, "state")) ~= 1 then return 1 end
	recordEarnedFrsGcwTarget(readData(self:key(site, "earnedFrsToken")),
			readData(self:key(site, "earnedFrsEventID")), pObject)
	self:markQualifiedParticipant(index, pDestroyer)
	local round = readData(self:key(site, "round"))
	writeData(objectID .. ":battlefieldObjectiveResolved", 1)
	-- OBJECTDESTRUCTION runs while combat and object locks are still held. Defer
	-- world removal and the victory transition until after this observer returns.
	-- All objective and expiration events for a site lock its persistent marker,
	-- serializing counter updates and the winning state claim across objectives.
	local pSiteMarker = getSceneObject(readData(self:key(site, "marker")))
	local eventData = tostring(index) .. ":" .. tostring(round) .. ":" .. faction .. ":" .. tostring(objectID)
	createEvent(self.objectiveResolutionDelay, self.screenplayName, "finalizeObjectiveDestruction", pSiteMarker, eventData)
	return 1
end

function BattlefieldSystem:finalizeObjectiveDestruction(pSiteMarker, data)
	local indexText, roundText, faction, objectIDText = string.match(data or "", "^(%d+):(%d+):(%a+):(%d+)$")
	local index = tonumber(indexText)
	local round = tonumber(roundText)
	local objectID = tonumber(objectIDText)
	local site = self.sites[index]
	if site == nil or round == nil or objectID == nil or readData(self:key(site, "round")) ~= round then return end

	local pObject = getSceneObject(objectID)
	if pObject ~= nil then
		SceneObject(pObject):destroyObjectFromWorld()
	end
	self:clearSpawnedObjectData(objectID)

	if readData(self:key(site, "state")) ~= 1 then return end
	local counter = faction .. "Objectives"
	local remaining = math.max(0, readData(self:key(site, counter)) - 1)
	writeData(self:key(site, counter), remaining)
	if remaining == 0 and readData(self:key(site, "state")) == 1 then
		self:completeBattle(index, faction == "imperial" and "rebel" or "imperial")
	end
end

function BattlefieldSystem:reinforcementDestroyed(pMobile, pDestroyer)
	if pMobile == nil then return 1 end
	local mobileID = SceneObject(pMobile):getObjectID()
	local index = readData(mobileID .. ":battlefieldSite")
	local faction = readStringSharedMemory(mobileID .. ":battlefieldFaction")
	if self.sites[index] ~= nil and readData(self:key(self.sites[index], "state")) == 1 and readData(mobileID .. ":battlefieldSoldier") == 1 then
		self:rewardSoldierKill(index, faction, pDestroyer)
	end
	if self.sites[index] ~= nil and readData(self:key(self.sites[index], "state")) == 1 then
		createEvent(self.reinforcementDelay * 1000, self.screenplayName, "spawnSingleReinforcement", nil, tostring(index) .. ":" .. faction)
	end
	return 1
end

function BattlefieldSystem:rewardSoldierKill(index, defeatedFaction, pDestroyer)
	if pDestroyer == nil or self.sites[index] == nil then return end
	local pPlayer = pDestroyer
	if not SceneObject(pPlayer):isPlayerCreature() then
		if not SceneObject(pPlayer):isCreatureObject() then return end
		pPlayer = CreatureObject(pPlayer):getOwner()
	end
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return end
	if readData(SceneObject(pPlayer):getObjectID() .. ":activeBattlefield") ~= index then return end

	local playerFaction = CreatureObject(pPlayer):getFaction()
	local defeatedFactionCRC = defeatedFaction == "imperial" and FACTIONIMPERIAL or FACTIONREBEL
	if playerFaction == defeatedFactionCRC or (playerFaction ~= FACTIONIMPERIAL and playerFaction ~= FACTIONREBEL) then return end
	local factionName = playerFaction == FACTIONIMPERIAL and "imperial" or "rebel"
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return end
	self:markQualifiedParticipant(index, pPlayer)
	PlayerObject(pGhost):increaseFactionStanding(factionName, self.soldierKillReward)
	CreatureObject(pPlayer):sendSystemMessage("Enemy battlefield soldier defeated: +" .. self.soldierKillReward .. " faction points.")
end

function BattlefieldSystem:spawnSingleReinforcement(pNil, data)
	local separator = string.find(data, ":")
	if separator == nil then return end
	local index = tonumber(string.sub(data, 1, separator - 1))
	local faction = string.sub(data, separator + 1)
	local site = self.sites[index]
	if site == nil or readData(self:key(site, "state")) ~= 1 then return end
	local direction = faction == "imperial" and -1 or 1
	local forceList = faction == "imperial" and self.imperialForces or self.rebelForces
	local template = forceList[getRandomNumber(1, #forceList)]
	local x = site[4] + direction * self.armyFrontOffset
	local y = site[6] + getRandomNumber(-24, 24)
	local pMobile = spawnMobile(site[3], template, 0, x, self:terrainHeight(site, x, y), y, direction < 0 and 90 or -90, 0)
	if pMobile ~= nil then self:trackReinforcement(pMobile, index, faction, true) end
end

function BattlefieldSystem:completeBattle(index, winner)
	local site = self.sites[index]
	if site == nil or readData(self:key(site, "state")) ~= 1 then return end
	local token = readData(self:key(site, "earnedFrsToken"))
	local eventID = readData(self:key(site, "earnedFrsEventID"))
	local pMarker = getSceneObject(readData(self:key(site, "marker")))
	local winningFaction = winner == "imperial" and FACTIONIMPERIAL or FACTIONREBEL
	if token > 0 and eventID > 0 and pMarker ~= nil then
		if completeEarnedFrsGcwBattle(token, eventID, pMarker, winningFaction) then
			cancelEarnedFrsGcwBattle(token, eventID)
		else
			-- This immutable retry is process-local until the central journal accepts
			-- it. Only journaled obligations survive a server restart.
			printLuaError("BattlefieldSystem deferred earned FRS victory commit for " .. site[1])
			writeData(self:key(site, "earnedFrsRetryToken"), token)
			writeData(self:key(site, "earnedFrsRetryEventID"), eventID)
			writeStringSharedMemory(self:key(site, "earnedFrsRetryWinner"), winner)
			createEvent(self.earnedFrsRetryBaseDelay * 1000, self.screenplayName,
					"retryEarnedFrsVictory", nil,
					tostring(index) .. ":" .. tostring(token) .. ":" .. tostring(eventID) .. ":" .. winner .. ":0")
		end
	elseif token > 0 and eventID > 0 then
		cancelEarnedFrsGcwBattle(token, eventID)
	end
	deleteData(self:key(site, "earnedFrsToken"))
	deleteData(self:key(site, "earnedFrsEventID"))
	writeData(self:key(site, "state"), winner == "imperial" and 2 or 3)
	writeStringSharedMemory(self:key(site, "winner"), winner)
	local controlAwarded = addBattlefieldGCWScore(site[3], winningFaction, self.planetaryControlReward)
	if not controlAwarded then
		printLuaError("BattlefieldSystem failed to award planetary GCW control for " .. site[1])
	end
	self:rewardParticipants(index, site, winner)
	-- Stop combat before restoring participant faction status. Leaving hostile AI
	-- alive during the cooldown can keep combat tasks targeting newly covert players.
	self:despawnBattleObjects(site)
	self:restoreParticipantStates(site, index)
	local controlMessage = controlAwarded and (" The victory added " .. self.planetaryControlReward .. " points toward " .. site[3] .. " planetary control.") or ""
	serverBroadcastGalaxy("\\#FF8C00GALACTIC CIVIL WAR ALERT: The " .. winner .. " faction has conquered " .. site[2] .. "." .. controlMessage .. " The next battlefield begins after a 30-minute cooldown.")
	createEvent(self.victoryCooldownDelay * 1000, self.screenplayName, "resetBattle", nil, tostring(index))
end

function BattlefieldSystem:retryEarnedFrsVictory(pNil, data)
	local indexText, tokenText, eventIDText, winner, attemptText = string.match(
			data or "", "^(%d+):(%d+):(%d+):(%a+):(%d+)$")
	local index = tonumber(indexText)
	local token = tonumber(tokenText)
	local eventID = tonumber(eventIDText)
	local attempt = tonumber(attemptText)
	local site = self.sites[index]
	if site == nil or token == nil or eventID == nil or attempt == nil or
			readData(self:key(site, "earnedFrsRetryToken")) ~= token or
			readData(self:key(site, "earnedFrsRetryEventID")) ~= eventID or
			readStringSharedMemory(self:key(site, "earnedFrsRetryWinner")) ~= winner then return end
	local winningFaction = winner == "imperial" and FACTIONIMPERIAL or FACTIONREBEL
	if retryEarnedFrsGcwBattle(token, eventID, winningFaction) then
		cancelEarnedFrsGcwBattle(token, eventID)
		deleteData(self:key(site, "earnedFrsRetryToken"))
		deleteData(self:key(site, "earnedFrsRetryEventID"))
		deleteStringSharedMemory(self:key(site, "earnedFrsRetryWinner"))
		return
	end
	local nextAttempt = math.min(attempt + 1, 10)
	local delay = math.min(self.earnedFrsRetryMaxDelay,
			self.earnedFrsRetryBaseDelay * math.pow(2, nextAttempt))
	createEvent(delay * 1000, self.screenplayName, "retryEarnedFrsVictory", nil,
			tostring(index) .. ":" .. tostring(token) .. ":" .. tostring(eventID) .. ":" .. winner .. ":" .. tostring(nextAttempt))
end

function BattlefieldSystem:clearSpawnedObjectData(objectID)
	deleteData(objectID .. ":battlefieldSite")
	deleteData(objectID .. ":battlefieldSoldier")
	deleteData(objectID .. ":battlefieldObjectiveResolved")
	deleteStringSharedMemory(objectID .. ":battlefieldFaction")
end

function BattlefieldSystem:despawnBattleObjects(site)
	local count = readData(self:key(site, "spawnCount"))
	for i = 1, count do
		local objectID = readData(self:key(site, "spawn:" .. i))
		local pObject = getSceneObject(objectID)
		if pObject ~= nil then SceneObject(pObject):destroyObjectFromWorld() end
		self:clearSpawnedObjectData(objectID)
		deleteData(self:key(site, "spawn:" .. i))
	end
	writeData(self:key(site, "spawnCount"), 0)
	writeData(self:key(site, "imperialObjectives"), 0)
	writeData(self:key(site, "rebelObjectives"), 0)
end

function BattlefieldSystem:rewardParticipants(index, site, winner)
	local winningFaction = winner == "imperial" and FACTIONIMPERIAL or FACTIONREBEL
	local count = readData(self:key(site, "participantCount"))
	local round = readData(self:key(site, "round"))
	for i = 1, count do
		local playerID = readData(self:key(site, "participant:" .. i))
		local registeredFactionName = readStringSharedMemory(self:key(site, "participantFaction:" .. i))
		local registeredFaction = registeredFactionName == "imperial" and FACTIONIMPERIAL or FACTIONREBEL
		local pPlayer = getSceneObject(playerID)
		if pPlayer ~= nil and readData(playerID .. ":activeBattlefield") == index and CreatureObject(pPlayer):getFaction() == registeredFaction then
			local playerFaction = CreatureObject(pPlayer):getFaction()
			local pGhost = CreatureObject(pPlayer):getPlayerObject()
			if pGhost ~= nil and (playerFaction == FACTIONIMPERIAL or playerFaction == FACTIONREBEL) then
				local reward = playerFaction == winningFaction and self.winnerReward or self.loserReward
				PlayerObject(pGhost):increaseFactionStanding(registeredFactionName, reward)
				CreatureObject(pPlayer):sendSystemMessage((playerFaction == winningFaction and "Victory at " or "Defeat at ") .. site[2] .. ": " .. reward .. " faction points awarded.")
				if CustomJediUnlock ~= nil and readData(playerID .. ":battlefieldQualified:" .. site[1]) == round then
					CustomJediUnlock:onGcwBattleReward(pPlayer, playerFaction == winningFaction)
				end
			end
		end
	end
end

function BattlefieldSystem:restoreParticipantStates(site, index)
	local count = readData(self:key(site, "participantCount"))
	for i = 1, count do
		local playerID = readData(self:key(site, "participant:" .. i))
		local pPlayer = getSceneObject(playerID)
		if pPlayer ~= nil then
			local savedStatus = readData(playerID .. ":battlefieldPreviousFactionStatus")
			if savedStatus > 0 then
				CreatureObject(pPlayer):setFactionStatus(savedStatus - 1)
				deleteData(playerID .. ":battlefieldPreviousFactionStatus")
				dropObserver(LOGGEDOUT, self.screenplayName, "playerLoggedOut", pPlayer)
			end
			if readData(playerID .. ":activeBattlefield") == index then deleteData(playerID .. ":activeBattlefield") end
		end
	end
end

function BattlefieldSystem:resetBattle(pNil, data)
	self:cleanupBattle(tonumber(data))
	self:startNextBattle()
end

function BattlefieldSystem:cleanupBattle(index)
	local site = self.sites[index]
	if site == nil then return end
	local token = readData(self:key(site, "earnedFrsToken"))
	local eventID = readData(self:key(site, "earnedFrsEventID"))
	if token > 0 and eventID > 0 then cancelEarnedFrsGcwBattle(token, eventID) end
	deleteData(self:key(site, "earnedFrsToken"))
	deleteData(self:key(site, "earnedFrsEventID"))
	writeData(self:key(site, "state"), 4)
	self:despawnBattleObjects(site)
	self:restoreParticipantStates(site, index)
	local participantCount = readData(self:key(site, "participantCount"))
	for i = 1, participantCount do
		deleteData(self:key(site, "participant:" .. i))
		deleteStringSharedMemory(self:key(site, "participantFaction:" .. i))
	end
	writeData(self:key(site, "participantCount"), 0)
	writeData(self:key(site, "spawnCount"), 0)
	writeData(self:key(site, "state"), 0)
	writeData(self:key(site, "imperialObjectives"), 0)
	writeData(self:key(site, "rebelObjectives"), 0)
	writeData(self:key(site, "imperialConstructionCount"), 0)
	writeData(self:key(site, "rebelConstructionCount"), 0)
	writeStringSharedMemory(self:key(site, "winner"), "")
	writeData("battlefield:activeSite", 0)
end

function BattlefieldSystem:showStatus(pPlayer)
	if pPlayer == nil then return end
	local sui = SuiListBox.new(self.screenplayName, "statusCallback")
	sui.setTargetNetworkId(SceneObject(pPlayer):getObjectID())
	sui.setTitle("Publish 1 Galactic Battlefields")
	sui.setPrompt("Select the active battlefield to receive an orange waypoint. Objective counts show Imperial and Rebel structures remaining.")
	for i = 1, #self.sites do
		local site = self.sites[i]
		local state = readData(self:key(site, "state"))
		local label = state == 0 and "Dormant" or (state == 1 and "Battle Engaged" or (state == 2 and "Imperial Victory" or "Rebel Victory"))
		sui.add(site[2] .. " - " .. label .. " - I:" .. readData(self:key(site, "imperialObjectives")) .. " R:" .. readData(self:key(site, "rebelObjectives")), "")
	end
	sui.sendTo(pPlayer)
end

function BattlefieldSystem:statusCallback(pPlayer, pSui, eventIndex, args)
	if pPlayer == nil or eventIndex == 1 or args == nil then return end
	local selectedIndex = tonumber(args)
	if selectedIndex == nil or selectedIndex < 0 then return end

	local site = self.sites[selectedIndex + 1]
	if site == nil then return end
	if readData(self:key(site, "state")) ~= 1 then
		CreatureObject(pPlayer):sendSystemMessage(site[2] .. " is not currently active.")
		return
	end

	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return end
	-- Core3 reserves special waypoint type 12 for battlefields. Using it here
	-- replaces the player's previous battlefield waypoint, matching activation.
	PlayerObject(pGhost):addWaypoint(site[3], site[2], "", site[4], site[6], WAYPOINTORANGE, true, true, 12)
	CreatureObject(pPlayer):sendSystemMessage("An orange waypoint to " .. site[2] .. " has been added to your datapad.")
end

function BattlefieldSystem:openConstructionMenu(pPlayer)
	if pPlayer == nil then return end
	local index = readData(SceneObject(pPlayer):getObjectID() .. ":activeBattlefield")
	if self.sites[index] == nil or readData(self:key(self.sites[index], "state")) ~= 1 then
		CreatureObject(pPlayer):sendSystemMessage("Battlefield structures can only be placed inside an active battlefield perimeter.")
		return
	end
	local faction = CreatureObject(pPlayer):getFaction()
	if faction ~= FACTIONIMPERIAL and faction ~= FACTIONREBEL then
		CreatureObject(pPlayer):sendSystemMessage("You must be aligned with the Empire or Rebel Alliance to construct battlefield defenses.")
		return
	end
	local sui = SuiListBox.new(self.screenplayName, "constructionCallback")
	sui.setTargetNetworkId(SceneObject(pPlayer):getObjectID())
	sui.setTitle("Battlefield Constructor")
	sui.setPrompt("Spend faction points to deploy a destructible defense at your current position.")
	for i = 1, #self.construction do sui.add(self.construction[i][1], tostring(i)) end
	sui.sendTo(pPlayer)
end

function BattlefieldSystem:constructionCallback(pPlayer, pSui, eventIndex, args)
	if pPlayer == nil or eventIndex == 1 or args == "" then return end
	local item = self.construction[tonumber(args) + 1]
	local index = readData(SceneObject(pPlayer):getObjectID() .. ":activeBattlefield")
	local site = self.sites[index]
	if item == nil or site == nil or readData(self:key(site, "state")) ~= 1 then return end
	local playerFaction = CreatureObject(pPlayer):getFaction()
	if playerFaction ~= FACTIONIMPERIAL and playerFaction ~= FACTIONREBEL then
		CreatureObject(pPlayer):sendSystemMessage("You must still belong to the Empire or Rebel Alliance to deploy a battlefield structure.")
		return
	end
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return end
	local factionName = playerFaction == FACTIONIMPERIAL and "imperial" or "rebel"
	local constructionCounter = factionName .. "ConstructionCount"
	if readData(self:key(site, constructionCounter)) >= self.constructionCapPerFaction then
		CreatureObject(pPlayer):sendSystemMessage("Your faction has reached its limit of " .. self.constructionCapPerFaction .. " constructed defenses for this battle.")
		return
	end
	if PlayerObject(pGhost):getFactionStanding(factionName) < item[3] then
		CreatureObject(pPlayer):sendSystemMessage("You do not have enough faction points for that reinforcement.")
		return
	end
	local x = SceneObject(pPlayer):getWorldPositionX()
	local z = SceneObject(pPlayer):getWorldPositionZ()
	local y = SceneObject(pPlayer):getWorldPositionY()
	local dx = x - site[4]
	local dy = y - site[6]
	if dx * dx + dy * dy > site[7] * site[7] then
		CreatureObject(pPlayer):sendSystemMessage("You cannot build outside the battlefield perimeter.")
		return
	end
	local pObject = spawnSceneObject(site[3], item[2], x, z, y, 0, 0)
	if pObject == nil then
		CreatureObject(pPlayer):sendSystemMessage("The battlefield structure could not be placed here.")
		return
	end
	PlayerObject(pGhost):decreaseFactionStanding(factionName, item[3])
	local objectID = SceneObject(pObject):getObjectID()
	TangibleObject(pObject):setMaxCondition(math.floor(self.objectiveCondition / 2))
	TangibleObject(pObject):clearOptionBit(INVULNERABLE)
	TangibleObject(pObject):setConditionDamage(0)
	TangibleObject(pObject):setFaction(CreatureObject(pPlayer):getFaction())
	TangibleObject(pObject):setPvpStatusBitmask(1)
	writeData(objectID .. ":battlefieldSite", index)
	writeStringSharedMemory(objectID .. ":battlefieldFaction", factionName)
	self:trackSpawnedObject(site, objectID)
	writeData(self:key(site, constructionCounter), readData(self:key(site, constructionCounter)) + 1)
	self:markQualifiedParticipant(index, pPlayer)
	CreatureObject(pPlayer):sendSystemMessage("Battlefield reinforcement deployed for " .. item[3] .. " faction points.")
end

function BattlefieldSystem:repairTarget(pPlayer, targetID)
	if pPlayer == nil or targetID == 0 then return end
	local pTarget = getSceneObject(targetID)
	local index = readData(targetID .. ":battlefieldSite")
	if pTarget == nil or index == 0 or self.sites[index] == nil or readData(self:key(self.sites[index], "state")) ~= 1 or readData(SceneObject(pPlayer):getObjectID() .. ":activeBattlefield") ~= index then
		CreatureObject(pPlayer):sendSystemMessage("Your target is not a battlefield structure.")
		return
	end
	local factionName = CreatureObject(pPlayer):getFaction() == FACTIONIMPERIAL and "imperial" or (CreatureObject(pPlayer):getFaction() == FACTIONREBEL and "rebel" or "")
	if factionName == "" or readStringSharedMemory(targetID .. ":battlefieldFaction") ~= factionName then
		CreatureObject(pPlayer):sendSystemMessage("You may only repair a battlefield structure belonging to your faction.")
		return
	end
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return end
	local damage = TangibleObject(pTarget):getConditionDamage()
	if damage <= 0 then
		CreatureObject(pPlayer):sendSystemMessage("That battlefield structure is already fully repaired.")
		return
	end
	local cost = math.max(1, math.ceil(damage / 1000))
	if PlayerObject(pGhost):getFactionStanding(factionName) < cost then
		CreatureObject(pPlayer):sendSystemMessage("You need " .. cost .. " faction points to repair that damage.")
		return
	end
	PlayerObject(pGhost):decreaseFactionStanding(factionName, cost)
	TangibleObject(pTarget):setConditionDamage(0)
	self:markQualifiedParticipant(index, pPlayer)
	CreatureObject(pPlayer):sendSystemMessage("Battlefield structure repaired for " .. cost .. " faction points.")
end
