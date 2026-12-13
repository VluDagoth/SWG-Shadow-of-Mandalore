universalFrsTrainerConvoTemplate = ConvoTemplate:new {
	initialScreen = "intro",
	templateType = "Lua",
	luaClassHandler = "universalFrsTrainerConvHandler",
	screens = {}
}

local intro = ConvoScreen:new {
	id = "intro",
	leftDialog = "",
	customDialogText = "I train eligible Jedi in earned Force ranks.",
	stopConversation = "false",
	options = {{"Discuss my earned Force rank.", "train"}}
}
universalFrsTrainerConvoTemplate:addScreen(intro)

local train = ConvoScreen:new {
	id = "train", leftDialog = "", customDialogText = "Review the training offer.",
	stopConversation = "true", options = {}
}
universalFrsTrainerConvoTemplate:addScreen(train)

local unavailable = ConvoScreen:new {
	id = "unavailable",
	leftDialog = "",
	customDialogText = "I cannot offer you Force-rank training.",
	stopConversation = "true", options = {}
}
universalFrsTrainerConvoTemplate:addScreen(unavailable)

addConversationTemplate("universalFrsTrainerConvoTemplate", universalFrsTrainerConvoTemplate)
