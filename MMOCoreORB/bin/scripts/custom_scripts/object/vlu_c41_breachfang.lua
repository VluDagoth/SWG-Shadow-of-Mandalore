-- C41 private test: base gameplay/crafting fields unchanged, materialized for native readers.
local function copyValue(value)
    if type(value) ~= "table" then return value end
    local out = {}
    for key, entry in pairs(value) do out[key] = copyValue(entry) end
    return out
end
local function fromBase(base, overrides)
    local fields = {}
    for key, value in pairs(base) do
        if key ~= "__index" and type(value) ~= "function" then fields[key] = copyValue(value) end
    end
    for key, value in pairs(overrides) do fields[key] = value end
    return base:new(fields)
end
local weapon = "object/weapon/ranged/carbine/"
local draft = "object/draft_schematic/weapon/"
local name = "C41 Breachfang Carbine"
ObjectTemplates:addClientTemplate(SharedWeaponObjectTemplate:new {
    clientTemplateFileName = weapon .. "shared_vlu_c41_breachfang.iff"
}, weapon .. "shared_vlu_c41_breachfang.iff")
ObjectTemplates:addTemplate(fromBase(object_weapon_ranged_carbine_ep3_carbine_dc15, {
    clientTemplateFileName = weapon .. "shared_vlu_c41_breachfang.iff", customName = name
}), weapon .. "vlu_c41_breachfang.iff")
ObjectTemplates:addClientTemplate(SharedDraftSchematicObjectTemplate:new {
    clientTemplateFileName = draft .. "shared_vlu_c41_breachfang.iff"
}, draft .. "shared_vlu_c41_breachfang.iff")
ObjectTemplates:addTemplate(fromBase(object_draft_schematic_weapon_carbine_dc15, {
    clientTemplateFileName = draft .. "shared_vlu_c41_breachfang.iff", customObjectName = name,
    targetTemplate = weapon .. "vlu_c41_breachfang.iff"
}), draft .. "vlu_c41_breachfang.iff")
