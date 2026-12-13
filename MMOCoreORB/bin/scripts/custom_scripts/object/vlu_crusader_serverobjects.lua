-- Native shared-template and server-template registration for the existing
-- Crusader Mark II/III recipes. Stable IFF paths/CRCs are intentionally retained.
local pieces = {"belt", "bicep_l", "bicep_r", "boots", "bracer_l", "bracer_r",
    "chest_plate", "gloves", "helmet", "leggings"}
for _, variant in ipairs({"rebel", "imperial"}) do
    for _, piece in ipairs(pieces) do
        local name = "armor_appearance_mandalorian_" .. variant .. "_" .. piece
        local path = "object/draft_schematic/armor/shared_" .. name .. ".iff"
        local shared = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = path}
        _G["object_draft_schematic_armor_shared_" .. name] = shared
        ObjectTemplates:addClientTemplate(shared, path)
        includeFile("draft_schematic/armor/" .. name .. ".lua")
    end
end
