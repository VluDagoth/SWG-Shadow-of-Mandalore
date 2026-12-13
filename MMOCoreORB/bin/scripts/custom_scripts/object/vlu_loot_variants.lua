-- New server identity, existing stock client appearance/certification. The real
-- Heavy AP field is isolated to this loot variant; ordinary E-11s are unchanged.
local function copy(value)
    if type(value) ~= "table" then return value end
    local out = {}
    for key, entry in pairs(value) do
        if key ~= "__index" and type(entry) ~= "function" then out[key] = copy(entry) end
    end
    return out
end
local base = assert(object_weapon_ranged_carbine_carbine_e11)
local fields = copy(base)
fields.clientTemplateFileName = "object/weapon/ranged/carbine/shared_carbine_e11.iff"
fields.customName = "Armorbreaker E-11 Carbine"
fields.armorPiercing = HEAVY
ObjectTemplates:addTemplate(base:new(fields), "object/weapon/ranged/carbine/vlu_armorbreaker_e11.iff")
