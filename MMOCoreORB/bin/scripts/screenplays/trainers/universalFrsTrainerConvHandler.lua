universalFrsTrainerConvHandler = conv_handler:new {}

function universalFrsTrainerConvHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	local conversation = LuaConversationTemplate(pConvTemplate)
	if (EarnedFrsTrainer:mayDiscuss(pPlayer, pNpc)) then
		return conversation:getScreen("intro")
	end
	return conversation:getScreen("unavailable")
end

function universalFrsTrainerConvHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	if (LuaConversationScreen(pConvScreen):getScreenID() == "train") then
		EarnedFrsTrainer:open(pPlayer, pNpc)
	end
	return pConvScreen
end
