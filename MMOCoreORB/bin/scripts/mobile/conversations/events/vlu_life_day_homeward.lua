local template = ConvoTemplate:new {initialScreen="greet", templateType="Lua", luaClassHandler="VluHomewardConversation", screens={}}
template:addScreen(ConvoScreen:new {id="greet",customDialogText="There is room at the fire. Will you stay a moment?",stopConversation="false",options={{"Tell me more.","talk"}}})
template:addScreen(ConvoScreen:new {id="talk",customDialogText="Come closer, friend.",stopConversation="true",options={}})
addConversationTemplate("vluHomewardConversation",template)
