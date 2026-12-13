-- Existing Vlu utility objects; no vehicle, storage or house stats changed.
-- The complete deed/product/control-device chains pass static asset closure.
local backpacks = {
    "armored_backpack", "galactic_marine", "imperial_ace", "imperial_endor_backpack",
    "neutral_ace", "nym_backpack", "rebel_ace", "rebel_endor_backpack",
    "rebel_snow", "recon_backpack",
}
for _, identity in ipairs(backpacks) do
    assert(_G[identity] == nil, "Utility identity already loaded: " .. identity)
    includeFile("custom_loot/items/backpacks/" .. identity .. ".lua")
end
local vehicles = {
    {"vehicle2", "BARC Speeder Deed"},
    {"vehicle18", "STAP Speeder Deed"},
    {"rarevehicle4", "Sith Speeder Deed"},
    {"rarevehicle16", "Jetpack Deed"},
}
for _, row in ipairs(vehicles) do
    assert(_G[row[1]] == nil, "Utility identity already loaded: " .. row[1])
    includeFile("items/vehicle/" .. row[1] .. ".lua")
    local item = assert(_G[row[1]])
    item.customObjectName = row[2]
    addLootItemTemplate(row[1], item)
end
assert(atat_house_loot_deed == nil, "AT-AT blueprint already loaded")
includeFile("custom_loot/items/player_house_deeds/atat_house_loot_deed.lua")
for _, identity in ipairs({"bespin_house_loot_deed", "musty_house_loot_deed",
        "vehicle_house_loot_deed", "yt1300_house_loot_deed"}) do
    assert(_G[identity] == nil, "House blueprint already loaded: " .. identity)
    includeFile("custom_loot/items/player_house_deeds/" .. identity .. ".lua")
end

-- Do not include the old table.lua: its global `table` replaces Lua's standard
-- library. Register these stock identities from local data without global writes.
local stock = {
    {"resource_deed", "object/tangible/veteran_reward/resource.iff", "Resource Deed", -1, false},
    {"orb", "object/tangible/loot/quest/lifeday_orb.iff", "Life Day Orb", -1, true},
    {"table", "object/tangible/event_perk/lifeday_holo_table.iff", "Life Day Holographic Table", -1, true},
    {"decorative_computer_console_02", "object/tangible/tcg/series1/decorative_computer_console_02.iff", "Decorative Computer Console: Wide", 0, false},
}
for _, row in ipairs(stock) do
    local item = {minimumLevel=0, maximumLevel=row[4], directObjectTemplate=row[2],
        customObjectName=row[3], craftingValues={}, customizationStringNames={}, customizationValues={}}
    if row[5] then item.skillMods = {} end
    addLootItemTemplate(row[1], item)
end
