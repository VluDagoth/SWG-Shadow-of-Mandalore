CoronetGreeterConvoHandler = {
	greeting = "",
	itemTemplate = "",
	npcKey = "",
	takenMessage = "Here you go! Safe travels.",
	alreadyTakenMessage = "You've already got your gift from me. Safe travels!",
}

local function cloneCoronetHandler(fields)
	local handler = {}

	for k, v in pairs(CoronetGreeterConvoHandler) do
		handler[k] = v
	end

	for k, v in pairs(fields) do
		handler[k] = v
	end

	return handler
end

function CoronetGreeterConvoHandler:getNextConversationScreen(pConvTemplate, pPlayer, selectedOption, pNpc)
	local convsession = CreatureObject(pPlayer):getConversationSession()
	local lastConvScreen = nil

	if (convsession ~= nil) then
		local session = LuaConversationSession(convsession)
		lastConvScreen = session:getLastConversationScreen()
	end

	local conv = LuaConversationTemplate(pConvTemplate)
	local nextConvScreen

	if (lastConvScreen ~= nil) then
		local luaLastConvScreen = LuaConversationScreen(lastConvScreen)
		local optionLink = luaLastConvScreen:getOptionLink(selectedOption)

		nextConvScreen = conv:getScreen(optionLink)

		if nextConvScreen == nil then
			nextConvScreen = self:getInitialScreen(pPlayer, pNpc, pConvTemplate)
		end
	else
		nextConvScreen = self:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	end

	return nextConvScreen
end

function CoronetGreeterConvoHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	local convTemplate = LuaConversationTemplate(pConvTemplate)
	return convTemplate:getInitialScreen()
end

function CoronetGreeterConvoHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	local screen = LuaConversationScreen(pConvScreen)
	local screenID = screen:getScreenID()
	local pConvScreen = screen:cloneScreen()
	local clonedScreen = LuaConversationScreen(pConvScreen)

	if (screenID == "initial") then
		clonedScreen:setCustomDialogText(self.greeting)
		clonedScreen:addOption("Take the deed!", "give_item")
	end

	if (screenID == "give_item") then
		local playerID = SceneObject(pPlayer):getObjectID()
		local dataKey = "CoronetGreeter:" .. self.npcKey .. ":" .. playerID

		if (readStringData(dataKey) == "1") then
			clonedScreen:setCustomDialogText(self.alreadyTakenMessage)
		else
			local pInventory = SceneObject(pPlayer):getSlottedObject("inventory")

			if (pInventory ~= nil and not SceneObject(pInventory):isContainerFullRecursive()) then
				local pItem = giveItem(pInventory, self.itemTemplate, -1)

				if (pItem ~= nil) then
					writeStringData(dataKey, "1")
					clonedScreen:setCustomDialogText(self.takenMessage)
				else
					clonedScreen:setCustomDialogText("Something went wrong, please try again.")
				end
			else
				clonedScreen:setCustomDialogText("Your inventory is full - make some room and come back.")
			end
		end
	end

	return pConvScreen
end

CoronetCrumbConvoHandler = cloneCoronetHandler({
	greeting = "Welcome to SWG: Shadow of Mandalore. Please type /find cantina and make your way there to get buffs from Nioobie.",
	itemTemplate = "object/tangible/deed/vehicle_deed/barc_speeder_deed.iff",
	npcKey = "crumb",
})

CoronetObiwanConvoHandler = cloneCoronetHandler({
	greeting = "Want to join a rebel guild? PM Xix.",
	itemTemplate = "object/tangible/deed/vehicle_deed/landspeeder_av21_deed.iff",
	npcKey = "obiwan",
})

CoronetPalpatineConvoHandler = cloneCoronetHandler({
	greeting = "No, Obi-Wan. This new player wants to join an Imperial Guild - they should send Nasty a /tell.",
	itemTemplate = "object/tangible/deed/vehicle_deed/speederbike_flash_deed.iff",
	npcKey = "palpatine",
})

CoronetGreeterCrumbConvoTemplate = ConvoTemplate:new {
	initialScreen = "initial",
	templateType = "Lua",
	luaClassHandler = "CoronetCrumbConvoHandler",
	screens = {}
}

coronetInitial = ConvoScreen:new {
	id = "initial",
	customDialogText = "",
	stopConversation = "false",
	options = {}
}
CoronetGreeterCrumbConvoTemplate:addScreen(coronetInitial)

coronetGiveItem = ConvoScreen:new {
	id = "give_item",
	customDialogText = "",
	stopConversation = "true",
	options = {}
}
CoronetGreeterCrumbConvoTemplate:addScreen(coronetGiveItem)

addConversationTemplate("CoronetGreeterCrumbConvoTemplate", CoronetGreeterCrumbConvoTemplate)

CoronetGreeterObiwanConvoTemplate = CoronetGreeterCrumbConvoTemplate:new {
	luaClassHandler = "CoronetObiwanConvoHandler"
}
addConversationTemplate("CoronetGreeterObiwanConvoTemplate", CoronetGreeterObiwanConvoTemplate)

CoronetGreeterPalpatineConvoTemplate = CoronetGreeterCrumbConvoTemplate:new {
	luaClassHandler = "CoronetPalpatineConvoHandler"
}
addConversationTemplate("CoronetGreeterPalpatineConvoTemplate", CoronetGreeterPalpatineConvoTemplate)
