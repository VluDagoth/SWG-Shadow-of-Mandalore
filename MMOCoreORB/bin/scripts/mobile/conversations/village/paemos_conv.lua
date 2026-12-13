paemosConvoTemplate = ConvoTemplate:new {
	initialScreen = "intro",
	templateType = "Lua",
	luaClassHandler = "paemosConvoHandler",
	screens = {}
}

intro = ConvoScreen:new {
	id = "intro",
	leftDialog = "@conversation/fs_experience_converter:s_962f82a6",
	stopConversation = "false",
	options = {
		{"How do I earn Force-sensitive experience?", "earn_fs"},
		{"@conversation/fs_experience_converter:s_e4c01185", "what_aspects"}
	}
}
paemosConvoTemplate:addScreen(intro);

earn_fs = ConvoScreen:new {
	id = "earn_fs",
	customDialogText = "Once you have unlocked Force-sensitive training, earn experience directly through combat, completed items or practice crafts, and meaningful healing or support of other players. Practice crafts give the same FS experience as finished items. I no longer convert your ordinary experience. Speak with the Old Man to train your Force-sensitive disciplines.",
	stopConversation = "true",
	options = {}
}
paemosConvoTemplate:addScreen(earn_fs);

what_aspects = ConvoScreen:new {
	id = "what_aspects",
	leftDialog = "@conversation/fs_experience_converter:s_7abe0196",
	stopConversation = "true",
	options = {}
}
paemosConvoTemplate:addScreen(what_aspects);

cant_convert = ConvoScreen:new {
	id = "cant_convert",
	leftDialog = "@conversation/fs_experience_converter:s_37fbfae6",
	stopConversation = "true",
	options = {}
}
paemosConvoTemplate:addScreen(cant_convert);

addConversationTemplate("paemosConvoTemplate", paemosConvoTemplate);
