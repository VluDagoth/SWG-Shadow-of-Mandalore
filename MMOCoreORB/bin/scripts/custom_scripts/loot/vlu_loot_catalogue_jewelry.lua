-- Narrowly load the reviewed jewelry catalogue. Original source/license retained.
-- Existing jewelry and random loot modifiers are not changed.
local rows = {
    {"bracelet_leftpower", "Bracelet of Dark Power"},
    {"bracelet_rightcrafting", "Bracelet of Force Crafting"},
    {"bracelet_s06_l_LST", "Bracelet of Master Bela Kiwiiks"},
    {"bracelet_s06_r_JT", "Bracelet of Master Orgus Din"},
    {"ch_earing", "Beast Master Earring"},
    {"earingJT", "Jedi Endurance Earring"},
    {"earingLST", "Lightsaber Resilience Earring"},
    {"jedi_neck_1", "Jedi Endurance Pendant"},
    {"jedi_neck_2", "Lightsaber Resilience Locket"},
    {"necklace_jediform", "Graceful Form Master Pendant"},
    {"ring_resistance", "Resistance Aura Signet"},
    {"ring_resolve", "Colossal Resolve Ring"},
    {"ring_s01_LST", "Ring of Master Kit Fisto"},
    {"ring_s02_JT", "Ring of Master Agen Kolar"},
}
for _, row in ipairs(rows) do
    assert(_G[row[1]] == nil, "Jewelry identity already loaded: " .. row[1])
    includeFile("custom_loot/items/wearables/jewelry/" .. row[1] .. ".lua")
    local item = assert(_G[row[1]], "Jewelry source did not load")
    item.customObjectName = row[2]
    if row[1] == "bracelet_leftpower" then
        -- No Vlu combat consumer uses force_choke. Retain the six functioning
        -- command-accuracy bonuses, without advertising a nonfunctional bonus.
        local mods = {}
        for _, mod in ipairs(item.skillMods) do
            if mod[1] ~= "force_choke" then mods[#mods + 1] = mod end
        end
        item.skillMods = mods
    end
    addLootItemTemplate(row[1], item)
end
