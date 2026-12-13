-- Bind the three client creature appearances to native mobile server templates.
for id, model in pairs({tulrus="tulrus", xandank="xandank", flea="lava_flea"}) do
    local shared = SharedCreatureObjectTemplate:new {
        clientTemplateFileName="object/mobile/som/shared_" .. model .. ".iff"
    }
    ObjectTemplates:addClientTemplate(shared, shared.clientTemplateFileName)
    ObjectTemplates:addTemplate(shared:new {gameObjectType=1024}, "object/mobile/vlu_frontier_" .. id .. ".iff")
end
