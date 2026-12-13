CoronetWelcomeGreeters = {
	planetName = "corellia",
	baseX = -171,
	baseZ = 28,
	baseY = -4723,
	cycleIntervalMs = 5 * 60 * 1000, -- every 5 minutes
	lineGapMs = 6 * 1000,
}

registerScreenPlay("CoronetWelcomeGreeters", true)

function CoronetWelcomeGreeters:start()
	self.crumbObj = spawnMobile(self.planetName, "coronet_greeter_crumb", 0, self.baseX, self.baseZ, self.baseY, 0, 0)
	self.obiwanObj = spawnMobile(self.planetName, "coronet_greeter_obiwan", 0, self.baseX - 3, self.baseZ, self.baseY, 0, 0)
	self.palpatineObj = spawnMobile(self.planetName, "coronet_greeter_palpatine", 0, self.baseX + 3, self.baseZ, self.baseY, 0, 0)

	if (self.crumbObj ~= nil) then
		createObserver(OBJECTRADIALOPENED, "CoronetWelcomeGreeters", "grantCrumbDeed", self.crumbObj)
	end

	if (self.obiwanObj ~= nil) then
		createObserver(OBJECTRADIALOPENED, "CoronetWelcomeGreeters", "grantObiwanDeed", self.obiwanObj)
	end

	if (self.palpatineObj ~= nil) then
		createObserver(OBJECTRADIALOPENED, "CoronetWelcomeGreeters", "grantPalpatineDeed", self.palpatineObj)
	end

	self:runDialogueCycle()
end

function CoronetWelcomeGreeters:grantDeed(pNpc, pPlayer, stateName, itemTemplate, npcSayLine)
	if (pNpc == nil or pPlayer == nil) then
		return 0
	end

	local player = CreatureObject(pPlayer)

	if player:hasScreenPlayState(1, stateName) then
		player:sendSystemMessage("You've already received this gift. Safe travels!")
		return 0
	end

	local pInventory = SceneObject(pPlayer):getSlottedObject("inventory")

	if (pInventory == nil) then
		return 0
	end

	local slotsRemaining = SceneObject(pInventory):getContainerVolumeLimit() - SceneObject(pInventory):getContainerObjectsSize()

	if (slotsRemaining < 1) then
		player:sendSystemMessage("You need one free inventory slot to receive this gift.")
		return 0
	end

	local inventorySize = SceneObject(pInventory):getContainerObjectsSize()
	local pItem = giveItem(pInventory, itemTemplate, -1)

	if (pItem == nil or SceneObject(pInventory):getContainerObjectsSize() < inventorySize + 1) then
		player:sendSystemMessage("Something went wrong issuing your gift. Please contact staff.")
		return 0
	end

	player:setScreenPlayState(1, stateName)
	player:sendSystemMessage("You received a gift!")
	spatialChat(pNpc, npcSayLine)

	return 0
end

function CoronetWelcomeGreeters:grantCrumbDeed(pNpc, pPlayer)
	return self:grantDeed(pNpc, pPlayer, "coronet_greeter_crumb_deed", "object/tangible/deed/vehicle_deed/barc_speeder_deed.iff", "Here you go! Safe travels.")
end

function CoronetWelcomeGreeters:grantObiwanDeed(pNpc, pPlayer)
	return self:grantDeed(pNpc, pPlayer, "coronet_greeter_obiwan_deed", "object/tangible/deed/vehicle_deed/landspeeder_av21_deed.iff", "May the Force be with you.")
end

function CoronetWelcomeGreeters:grantPalpatineDeed(pNpc, pPlayer)
	return self:grantDeed(pNpc, pPlayer, "coronet_greeter_palpatine_deed", "object/tangible/deed/vehicle_deed/speederbike_flash_deed.iff", "Serve the Empire well.")
end

function CoronetWelcomeGreeters:runDialogueCycle(pObject, args)
	if (self.crumbObj ~= nil) then
		spatialChat(self.crumbObj, "Welcome to SWG: Shadow of Mandalore. Please type /find cantina and make your way there to get buffs from Nioobie.")
	end

	createEvent(self.lineGapMs, "CoronetWelcomeGreeters", "obiwanLine", nil, "")
end

function CoronetWelcomeGreeters:obiwanLine(pObject, args)
	if (self.obiwanObj ~= nil) then
		spatialChat(self.obiwanObj, "Want to join a rebel guild? PM Xix.")
	end

	createEvent(self.lineGapMs, "CoronetWelcomeGreeters", "palpatineLine", nil, "")
end

function CoronetWelcomeGreeters:palpatineLine(pObject, args)
	if (self.palpatineObj ~= nil) then
		spatialChat(self.palpatineObj, "No, Obi-Wan. This new player wants to join an Imperial Guild - they should send Nasty a /tell.")
	end

	createEvent(self.cycleIntervalMs, "CoronetWelcomeGreeters", "runDialogueCycle", nil, "")
end

return CoronetWelcomeGreeters
