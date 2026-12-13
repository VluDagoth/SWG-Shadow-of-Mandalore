ForceAscendantFactionBunkerMission = ScreenPlay:new {
	scriptName = "ForceAscendantFactionBunkerMission",
	countdownSeconds = 15,
	largeBunkerCountdownSeconds = 30,
	demolitionBurstDelay = 1000,
}

local defaultDemolitionBurstOffsets = {
	{ 0, 0, 0 },
	{ -6, 0, 3 },
	{ 6, 1, 2 },
	{ 0, 0, -4 },
}

local yt1300DemolitionBurstOffsets = {
	{ 0, 2, 0 },
	{ -12, 4, 8 },
	{ 12, 3, 5 },
	{ 0, 7, -10 },
}

local atatDemolitionBurstOffsets = {
	{ 0, 5, -20 },
	{ -12, 10, 10 },
	{ 12, 15, 0 },
	{ 0, 20, 25 },
}

-- A second, simultaneous blast tier on the accepted tall mission structures.
-- Coordinates are building-relative x/z/y (height is the second component).
-- Keep the original lower burst positions and all event timing unchanged.
local upperDemolitionBurstOffsets = {
	["object/building/player/force_ascendant_mission_yt1300.iff"] = {
		{ 0, 10, 0 }, { -8, 10, -8 }, { 10, 10, 10 }, { 0, 11, 8 },
	},
	["object/building/player/force_ascendant_mission_atat.iff"] = {
		{ 0, 27, -8 }, { -3, 27, 0 }, { 3, 27, 9 }, { -2, 23, 21 },
	},
	["object/building/player/force_ascendant_mission_jabbas.iff"] = {
		{ 0, 25, 0 }, { -3, 25, -15 }, { 3, 25, 10 }, { 0, 25, 18 },
	},
}

local function getScenarioLayout(pBuilding)
	if (pBuilding == nil) then
		return defaultDemolitionBurstOffsets, 18
	end

	local buildingTemplate = SceneObject(pBuilding):getTemplateObjectPath()
	if (buildingTemplate == "object/building/player/force_ascendant_mission_yt1300.iff") then
		return yt1300DemolitionBurstOffsets, 40
	elseif (buildingTemplate == "object/building/player/force_ascendant_mission_atat.iff") then
		return atatDemolitionBurstOffsets, 80
	elseif (buildingTemplate == "object/building/player/force_ascendant_mission_jabbas.iff") then
		return { {0, 8, 0}, {-3, 15, -15}, {3, 16, 10}, {0, 18, 18} }, 60
	elseif (buildingTemplate == "object/building/player/force_ascendant_mission_sandcrawler.iff") then
		return { {0, 5, 0}, {-8, 8, -8}, {8, 12, 8}, {0, 14, 15} }, 50
	elseif (buildingTemplate == "object/building/general/bunker_rebel_01.iff") then
		return defaultDemolitionBurstOffsets, 100
	elseif (buildingTemplate == "object/building/general/bunker_imperial_01.iff") then
		return defaultDemolitionBurstOffsets, 40
	end

	return defaultDemolitionBurstOffsets, 18
end

ForceAscendantFactionBunkerTerminalMenuComponent = { }

local function isAuthorizedFactionBunkerPlayer(pTerminal, pPlayer)
	if (pTerminal == nil or pPlayer == nil) then
		return false
	end

	local ownerID = SceneObject(pTerminal):getContainerOwnerID()
	if (ownerID == 0) then
		return false
	end

	if (SceneObject(pPlayer):getObjectID() == ownerID) then
		return true
	end

	local pOwner = getSceneObject(ownerID)
	return pOwner ~= nil and CreatureObject(pPlayer):isGroupedWith(pOwner)
end

local function getRemainingMissionDefenders(pTerminal)
	if (pTerminal == nil) then return -1 end
	local pCell = SceneObject(pTerminal):getParent()
	local pBuilding = pCell ~= nil and SceneObject(pCell):getParent() or nil
	if (pBuilding == nil or not SceneObject(pBuilding):isBuildingObject()) then return -1 end
	return BuildingObject(pBuilding):getLivingMissionDefenderCount()
end

function ForceAscendantFactionBunkerTerminalMenuComponent:fillObjectMenuResponse(pTerminal, pMenuResponse, pPlayer)
	if (pTerminal == nil or pMenuResponse == nil or pPlayer == nil) then
		return
	end

	if (isAuthorizedFactionBunkerPlayer(pTerminal, pPlayer)) then
		local menuResponse = LuaObjectMenuResponse(pMenuResponse)
		local remaining = getRemainingMissionDefenders(pTerminal)
		local label = "Plant Demolition Charge"
		if (remaining > 0) then
			label = "Demolition Locked: " .. remaining .. " Defenders Remaining"
		elseif (remaining < 0) then
			label = "Demolition Controls Unavailable"
		end
		menuResponse:addRadialMenuItem(20, 3, label)
	end
end

function ForceAscendantFactionBunkerTerminalMenuComponent:handleObjectMenuSelect(pTerminal, pPlayer, selectedID)
	if (pTerminal == nil or pPlayer == nil or selectedID ~= 20) then
		return
	end

	if (SceneObject(pPlayer):getParentID() ~= SceneObject(pTerminal):getParentID() or
			not CreatureObject(pPlayer):isInRangeWithObject(pTerminal, 4)) then
		CreatureObject(pPlayer):sendSystemMessage("You must be next to the target control terminal to plant the charge.")
		return
	end

	if (not isAuthorizedFactionBunkerPlayer(pTerminal, pPlayer)) then
		CreatureObject(pPlayer):sendSystemMessage("Only the mission owner or a member of the owner's current group can arm this charge.")
		return
	end

	local terminalID = SceneObject(pTerminal):getObjectID()
	-- Recheck on selection: an already-open radial must never bypass the gate.
	local remaining = getRemainingMissionDefenders(pTerminal)
	if (remaining ~= 0) then
		local message = "Demolition controls are unavailable. The defender roster could not be verified."
		if (remaining > 0) then
			message = "Defeat all mission defenders before planting the charge. " .. remaining .. " remain."
		end
		CreatureObject(pPlayer):sendSystemMessage(message)
		return
	end
	local prefix = "forceAscendantFactionBunker:" .. terminalID
	if (readData(prefix .. ":armed") == 1) then
		CreatureObject(pPlayer):sendSystemMessage("The demolition charge is already armed.")
		return
	end

	local countdown = ForceAscendantFactionBunkerMission.countdownSeconds
	local pCell = SceneObject(pTerminal):getParent()
	local pBuilding = pCell ~= nil and SceneObject(pCell):getParent() or nil
	if (pBuilding ~= nil) then
		local buildingTemplate = SceneObject(pBuilding):getTemplateObjectPath()
		if (buildingTemplate == "object/building/general/bunker_rebel_01.iff" or
				buildingTemplate == "object/building/general/bunker_imperial_01.iff") then
			countdown = ForceAscendantFactionBunkerMission.largeBunkerCountdownSeconds
		end
	end

	writeData(prefix .. ":armed", 1)
	writeData(prefix .. ":seconds", countdown)
	writeData(prefix .. ":planter", SceneObject(pPlayer):getObjectID())
	CreatureObject(pPlayer):sendSystemMessage("Demolition charge armed. Detonation in " ..
		countdown .. " seconds!")
	createEvent(1000, ForceAscendantFactionBunkerMission.scriptName, "demolitionTick", pTerminal, "")
end

function ForceAscendantFactionBunkerMission:demolitionTick(pTerminal)
	if (pTerminal == nil) then
		return
	end

	local terminal = SceneObject(pTerminal)
	local terminalID = terminal:getObjectID()
	local prefix = "forceAscendantFactionBunker:" .. terminalID

	if (terminal:getZoneName() == "") then
		deleteData(prefix .. ":armed")
		deleteData(prefix .. ":seconds")
		deleteData(prefix .. ":planter")
		return
	end

	local seconds = readData(prefix .. ":seconds") - 1
	writeData(prefix .. ":seconds", seconds)

	local planterID = readData(prefix .. ":planter")
	local pPlanter = getSceneObject(planterID)
	if (pPlanter ~= nil and (seconds == 5 or seconds <= 3) and seconds > 0) then
		CreatureObject(pPlanter):sendSystemMessage("Demolition charge detonates in " .. seconds .. " seconds.")
	end

	if (seconds > 0) then
		createEvent(1000, self.scriptName, "demolitionTick", pTerminal, "")
		return
	end

	local pCell = terminal:getParent()
	local pBuilding = nil
	if (pCell ~= nil) then
		pBuilding = SceneObject(pCell):getParent()
	end

	local players = terminal:getPlayersInRange(192)
	if (pBuilding ~= nil and SceneObject(pBuilding):isBuildingObject()) then
		local building = SceneObject(pBuilding)
		local _, evacuationDistance = getScenarioLayout(pBuilding)
		local blastX = building:getWorldPositionX()
		local blastZ = building:getWorldPositionZ()
		local blastY = building:getWorldPositionY()
		local exitX = blastX
		local exitY = blastY - evacuationDistance
		local exitZ = getTerrainHeight(pBuilding, exitX, exitY)

		if (players ~= nil) then
			-- Move every player out of the transient cells before the terminal's
			-- removal completes the mission and deletes the building.
			for i = 1, #players do
				local pNearbyPlayer = players[i]
				if (SceneObject(pNearbyPlayer):isASubChildOf(pBuilding)) then
					SceneObject(pNearbyPlayer):teleport(exitX, exitZ, exitY, 0)
				end
			end

		end
	end

	-- Every burst is recomputed from the building's world position. Nothing is
	-- attached to the planter or played at the terminal's cell-local position.
	self:playDemolitionBurst(pTerminal, "1")

end

function ForceAscendantFactionBunkerMission:playDemolitionBurst(pTerminal, burstNumberString)
	if (pTerminal == nil) then
		return
	end

	local terminal = SceneObject(pTerminal)
	if (terminal:getZoneName() == "") then
		return
	end

	local pCell = terminal:getParent()
	local pBuilding = nil
	if (pCell ~= nil) then
		pBuilding = SceneObject(pCell):getParent()
	end

	if (pBuilding == nil or not SceneObject(pBuilding):isBuildingObject()) then
		return
	end

	local burstNumber = tonumber(burstNumberString) or 1
	local burstOffsets = getScenarioLayout(pBuilding)
	if (burstNumber < 1 or burstNumber > #burstOffsets) then
		return
	end

	local building = SceneObject(pBuilding)
	local offset = burstOffsets[burstNumber]
	local blastX = building:getWorldPositionX() + offset[1]
	local blastZ = building:getWorldPositionZ() + offset[2]
	local blastY = building:getWorldPositionY() + offset[3]
	local upperOffsets = upperDemolitionBurstOffsets[building:getTemplateObjectPath()]
	local upperOffset = upperOffsets ~= nil and upperOffsets[burstNumber] or nil
	local players = building:getPlayersInRange(192)

	if (players ~= nil) then
		for i = 1, #players do
			local viewer = SceneObject(players[i])
			viewer:sendClientEffectLoc("clienteffect/combat_explosion_lair_large.cef",
				terminal:getZoneName(), blastX, blastZ, blastY, 0)
			if (upperOffset ~= nil) then
				-- Same callback/viewer as the lower blast, never a delayed chain or
				-- an effect attached to an occupant. Do not double camera shake.
				viewer:sendClientEffectLoc("clienteffect/combat_explosion_lair_large.cef",
					terminal:getZoneName(), building:getWorldPositionX() + upperOffset[1],
					building:getWorldPositionZ() + upperOffset[2],
					building:getWorldPositionY() + upperOffset[3], 0)
			end

			-- The later impacts layer the shipped heavy damage/shake effect over
			-- the large blast so the sequence escalates audibly and visually.
			if (burstNumber > 1) then
				viewer:sendClientEffectLoc("clienteffect/lair_damage_heavy_shake.cef",
					terminal:getZoneName(), blastX, blastZ, blastY, 0)
			end
		end
	end

	if (burstNumber < #burstOffsets) then
		createEvent(self.demolitionBurstDelay, self.scriptName, "playDemolitionBurst",
			pTerminal, tostring(burstNumber + 1))
	else
		-- Queue the final impact before removing the transient facility. The
		-- short delay keeps the effect packet visible while making cleanup
		-- appear simultaneous with the last explosion.
		createEvent(150, self.scriptName, "finishDemolition", pTerminal, "")
	end
end

function ForceAscendantFactionBunkerMission:finishDemolition(pTerminal)
	if (pTerminal == nil) then
		return
	end

	local terminal = SceneObject(pTerminal)
	local terminalID = terminal:getObjectID()
	local prefix = "forceAscendantFactionBunker:" .. terminalID

	deleteData(prefix .. ":armed")
	deleteData(prefix .. ":seconds")
	deleteData(prefix .. ":planter")

	if (terminal:getZoneName() ~= "") then
		terminal:destroyObjectFromWorld()
	end
end

registerScreenPlay(ForceAscendantFactionBunkerMission.scriptName, false)
