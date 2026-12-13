vluHollowSignalConvoTemplate = ConvoTemplate:new {
	initialScreen = "welcome", templateType = "Lua", luaClassHandler = "VluHollowSignalConvoHandler", screens = {}
}
local welcome = ConvoScreen:new {
	id = "welcome", customDialogText = "The Hutts promised a harmless festival. Now our celebration broadcasts are coming back from places with no transmitters. Share a tale, collect a keepsake, or help us follow the Hollow Signal.",
	stopConversation = "false", options = {{"Show me the festival activities and rewards.", "menu"}}
}
local menu = ConvoScreen:new {
	id = "menu", customDialogText = "Keep your friends close and your commlink closer. The festival ledger has the details.",
	stopConversation = "true", options = {}
}
vluHollowSignalConvoTemplate:addScreen(welcome)
vluHollowSignalConvoTemplate:addScreen(menu)
addConversationTemplate("vluHollowSignalConvoTemplate", vluHollowSignalConvoTemplate)
