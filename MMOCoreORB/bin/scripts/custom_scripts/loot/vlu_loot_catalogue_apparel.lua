-- Existing Vlu wearable templates and equip restrictions remain unchanged.
-- These identities contain no additional crafting stats or skill modifiers.
local rows = {
    {"backpack_smc", "custom_loot/items/backpacks/", "Singing Mountain Clan Backpack"},
    {"snowtrooper", "custom_loot/items/backpacks/", "Snowtrooper Backpack"},
    {"cloak_of_hate", "custom_loot/items/wearables/", "Cloak of Hate"},
    {"cloak_of_hate_hood", "custom_loot/items/wearables/", "Hooded Cloak of Hate"},
    {"shatterpoint_cloak", "custom_loot/items/wearables/", "Shatterpoint Cloak"},
    {"shatterpoint_cloak_hood", "custom_loot/items/wearables/", "Hooded Shatterpoint Cloak"},
    {"nightsister01", "items/", "Nightsister Headdress: First Pattern"},
    {"nightsister02", "items/", "Nightsister Headdress: Second Pattern"},
    {"nightsister03", "items/", "Nightsister Headdress: Third Pattern"},
    {"nightsister04", "items/", "Singing Mountain Clan Headdress: First Pattern"},
    {"nightsister05", "items/", "Singing Mountain Clan Headdress: Second Pattern"},
    {"nightsister06", "items/", "Singing Mountain Clan Mask"},
}
local patterns = {"I", "II", "III", "IV", "V"}
for i, pattern in ipairs(patterns) do
    rows[#rows + 1] = {"robe" .. i, "custom_loot/items/wearables/", "Dark Jedi Robe: Pattern " .. pattern}
    rows[#rows + 1] = {"robe" .. (i + 5), "custom_loot/items/wearables/", "Light Jedi Robe: Pattern " .. pattern}
end
for _, row in ipairs(rows) do
    assert(_G[row[1]] == nil, "Apparel identity already loaded: " .. row[1])
    includeFile(row[2] .. row[1] .. ".lua")
    local item = assert(_G[row[1]], "Apparel source did not load")
    if row[2] == "custom_loot/items/wearables/" then
        -- Legacy JUNKCLOTHESANDJEWELLERY is Vlu's JUNKFINERY (same value).
        -- Do not import the donor-wide junk constants, which differ elsewhere.
        item.junkDealerTypeNeeded = JUNKFINERY
    end
    assert(next(item.craftingValues or {}) == nil and next(item.skillMods or {}) == nil,
        "Unexpected apparel stat override")
    item.customObjectName = row[3]
    addLootItemTemplate(row[1], item)
end
