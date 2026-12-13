-- Isolated client-data binding: correct Hoth sounds without changing existing pets.
local shared = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_vlu_hoth_wampa.iff",
	gameObjectType = 1024,
}
ObjectTemplates:addClientTemplate(shared, "object/mobile/shared_vlu_hoth_wampa.iff")
ObjectTemplates:addTemplate(shared:new {}, "object/mobile/vlu_hoth_wampa.iff")
