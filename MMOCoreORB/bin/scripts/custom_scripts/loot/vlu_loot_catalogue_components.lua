-- Supply-pool component identities follow current Vlu balance. No exclusive
-- boss components, donor damage values or existing player objects are changed.
local function copy(value)
    if type(value) ~= "table" then return value end
    local result = {}
    for key, field in pairs(value) do result[key] = copy(field) end
    return result
end
local rows = {
    {"mokk_blood", "vlu_tarkin_mokk_blood", "Mokk Blood"},
    {"mokk_hide", "vlu_tarkin_mokk_hide", "Mokk Hide"},
    {"mythosaur_pearl", "krayt_dragon_pearl", "Mythosaur Pearl"},
    {"krayt_dragon_pearl_premium", "krayt_dragon_pearl", "Premium Krayt Dragon Pearl"},
    {"krayt_dragon_pearl_flawless", "krayt_dragon_pearl", "Flawless Krayt Dragon Pearl"},
    {"kimogila_tissue", "krayt_dragon_tissue_rare", "Kimogila Tissue"},
}
for _, row in ipairs(rows) do
    assert(_G[row[1]] == nil, "Component identity already loaded: " .. row[1])
    local item = copy(assert(_G[row[2]], "Missing current Vlu component balance"))
    item.customObjectName = row[3]
    _G[row[1]] = item
    addLootItemTemplate(row[1], item)
end
-- Premium/flawless grades are enforced by the exact-identity native crystal
-- policy. Their stats still come from Vlu's current crystal-generation tables.
