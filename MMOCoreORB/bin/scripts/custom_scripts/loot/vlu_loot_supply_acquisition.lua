-- Supply containers share the new collectible allocation; old mobile slots and
-- original reward pools retain their weights. Paired atomic native support is required.
local rows = {
    {itemTemplate="vlu_supply_cache_common", weight=3500000},
    {itemTemplate="resource_crate", weight=2000000},
    {itemTemplate="rareloot1", weight=2000000},
    {itemTemplate="rareloot2", weight=1000000},
    {itemTemplate="rareloot3", weight=250000},
    {itemTemplate="artifact1", weight=500000},
    {itemTemplate="world", weight=250000},
    {itemTemplate="eventplayer", weight=100000},
    {itemTemplate="vlu_supply_cache_rare", weight=300000},
    {itemTemplate="vlu_supply_cache_event", weight=100000},
}
local total = 0
for _, row in ipairs(rows) do total = total + row.weight end
assert(total == 10000000)
addLootGroupTemplate("vlu_catalogue_supply_crates", {
    description="", minimumLevel=0, maximumLevel=0, lootItems=rows,
})
local function copy(value)
    if type(value) ~= "table" then return value end
    local result = {}
    for key, entry in pairs(value) do result[key] = copy(entry) end
    return result
end
local collectibles = copy(vlu_diversity_collectibles)
assert(collectibles ~= nil and #collectibles.lootItems == 4)
assert(collectibles.lootItems[1].groupTemplate == "loot_kit_parts")
assert(collectibles.lootItems[1].weight == 7000000)
collectibles.lootItems[1].weight = 6000000
collectibles.lootItems[#collectibles.lootItems+1] = {
    groupTemplate="vlu_catalogue_supply_crates", weight=1000000,
}
vlu_diversity_collectibles = collectibles
addLootGroupTemplate("vlu_diversity_collectibles", collectibles)
