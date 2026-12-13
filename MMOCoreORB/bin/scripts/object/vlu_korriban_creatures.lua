-- Both Valley creatures use their original shared appearance templates.
for _, name in ipairs({"wod_mutant_rancor_boss", "col_forage_carnivorous_worm"}) do
	local clientPath = "object/mobile/shared_" .. name .. ".iff"
	local creature = SharedCreatureObjectTemplate:new {clientTemplateFileName = clientPath}
	ObjectTemplates:addClientTemplate(creature, clientPath)
	ObjectTemplates:addTemplate(creature:new {gameObjectType = 1024}, "object/mobile/" .. name .. ".iff")
end
