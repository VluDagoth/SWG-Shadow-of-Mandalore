local designs = dofile("scripts/custom_scripts/vlu_weapon_designs.lua")
local drops = {}
local weight = math.floor(10000000 / #designs)
local remainder = 10000000 % #designs
for index, row in ipairs(designs) do
    local item = "vlu_weapon_design_" .. row[1]
    addLootItemTemplate(item, {
        minimumLevel = 0, maximumLevel = -1,
        customObjectName = row[6] .. " Schematic",
        directObjectTemplate = "object/tangible/loot/loot_schematic/vlu_weapon_designs/" .. row[1] .. ".iff",
        craftingValues = {}, customizationStringNames = {}, customizationValues = {}
    })
    drops[index] = {itemTemplate = item, weight = weight + (index <= remainder and 1 or 0)}
end
addLootGroupTemplate("vlu_weapon_designs", {
    description = "", minimumLevel = 0, maximumLevel = 0, lootItems = drops
})
