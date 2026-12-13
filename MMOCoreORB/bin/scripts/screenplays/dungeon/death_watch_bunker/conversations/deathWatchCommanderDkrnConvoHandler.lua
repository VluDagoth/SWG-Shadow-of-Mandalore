local ObjectManager = require("managers.object.object_manager")

deathWatchCommanderDkrnConvoHandler = conv_handler:new {}

function deathWatchCommanderDkrnConvoHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	local convoTemplate = LuaConversationTemplate(pConvTemplate)

	if (CreatureObject(pPlayer):isOnLeave() or not CreatureObject(pPlayer):isImperial()) then
		return convoTemplate:getScreen("wrong_faction")
	elseif (CreatureObject(pPlayer):hasScreenPlayState(2, "death_watch_bunker_imperial_sidequest")) then
		return convoTemplate:getScreen("quest_already_completed")
	elseif (CreatureObject(pPlayer):hasScreenPlayState(1, "death_watch_bunker_imperial_sidequest")) then
		return convoTemplate:getScreen("return_intro")
	else
		return convoTemplate:getScreen("intro")
	end
end

function deathWatchCommanderDkrnConvoHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	local pGhost = CreatureObject(pPlayer):getPlayerObject()

	if (pGhost == nil) then
		return pConvScreen
	end

	local screen = LuaConversationScreen(pConvScreen)
	local screenID = screen:getScreenID()

	local pConvScreen = screen:cloneScreen()
	local clonedConversation = LuaConversationScreen(pConvScreen)
	if (screenID == "good_now_go") then
		CreatureObject(pPlayer):setScreenPlayState(1, "death_watch_bunker_imperial_sidequest")
	elseif (screenID == "return_intro") then
		local pInventory =  CreatureObject(pPlayer):getSlottedObject("inventory")

		if (pInventory ~= nil) then
			local pSample = getContainerObjectByTemplate(pInventory, "object/tangible/loot/dungeon/death_watch_bunker/blood_vial.iff", true)
			if (pSample ~= nil) then
				local slotsRemaining = SceneObject(pInventory):getContainerVolumeLimit() - SceneObject(pInventory):getContainerObjectsSize()

				-- Consuming the vial frees one slot, so nine free slots are enough
				-- for the guaranteed ten-piece armor set.
				if slotsRemaining >= 9 then
					clonedConversation:addOption("@conversation/death_watch_imperial_herald:s_4f1e472e", "excellent_reward")
				else
					CreatureObject(pPlayer):sendSystemMessage("You need at least 9 free inventory slots to turn in the blood sample and receive the full Death Watch Mandalorian armor set.")
				end
			end
		end
		clonedConversation:addOption("@conversation/death_watch_imperial_herald:s_dc839e59", "very_well_be_quick")
		clonedConversation:addOption("@conversation/death_watch_imperial_herald:s_55aa1278", "more_info")
		clonedConversation:addOption("@conversation/death_watch_imperial_herald:s_f70821a3", "sorry_to_hear")
	elseif (screenID == "sorry_to_hear") then
		CreatureObject(pPlayer):removeScreenPlayState(1, "death_watch_bunker_imperial_sidequest")
	elseif (screenID == "excellent_reward") then
		local pInventory = CreatureObject(pPlayer):getSlottedObject("inventory")

		if pInventory ~= nil then
			local pSample = getContainerObjectByTemplate(pInventory, "object/tangible/loot/dungeon/death_watch_bunker/blood_vial.iff", true)
			local slotsRemaining = SceneObject(pInventory):getContainerVolumeLimit() - SceneObject(pInventory):getContainerObjectsSize()

			if pSample ~= nil and slotsRemaining >= 9 then
				SceneObject(pSample):destroyObjectFromWorld()
				SceneObject(pSample):destroyObjectFromDatabase(true)
				createLootSet(pInventory, "death_watch_overlord_armor_reward_set", 0, true, 10)
				PlayerObject(pGhost):increaseFactionStanding("imperial", 50000)
				CreatureObject(pPlayer):setScreenPlayState(2, "death_watch_bunker_imperial_sidequest")
				CreatureObject(pPlayer):sendSystemMessage("Mission complete: you received a full Death Watch Mandalorian armor set and 50,000 Imperial faction points.")
			end
		end
	end

	return pConvScreen
end
