-- Final distribution pass over the already released catalogue. No item, mobile,
-- drop-slot or crate-handler changes. Keep the private supply snapshot immutable:
-- routing it back through live crate acquisition would introduce recursion.
local function group(name, choices)
    local rows, total = {}, 0
    for _, choice in ipairs(choices) do
        local weight = choice[2] * 100000
        assert(weight > 0 and weight == math.floor(weight))
        rows[#rows + 1] = {[choice[3] == "item" and "itemTemplate" or "groupTemplate"] = choice[1], weight = weight}
        total = total + weight
    end
    assert(total == 10000000, "Invalid Vlu variation weights: " .. name)
    local value = {description = "", minimumLevel = 0, maximumLevel = 0, lootItems = rows}
    _G[name] = value
    addLootGroupTemplate(name, value)
end

-- Six enhanced variants previously consumed half of weapon selections. Keep
-- them uncommon, with most selections spread across the full released models.
group("vlu_diversity_weapon_selection", {
    {"vlu_diversity_weapons", 10}, {"vlu_catalogue_weapon_drops", 70},
    {"vlu_weapon_collection", 18}, {"vlu_weapon_designs", 2},
})
group("vlu_diversity_collectibles", {
    {"loot_kit_parts", 15}, {"RIS_diagram", 5},
    {"vlu_tarkin_decorations", 35}, {"vlu_catalogue_decoration_drops", 20},
    {"vlu_supply_artifactreward", 15}, {"vlu_catalogue_supply_crates", 10},
})
group("vlu_variation_apparel", {
    {"wearables_rare", 40}, {"vlu_supply_backpacks_b02", 30},
    {"vlu_supply_jedi_jewelry", 30},
})
group("vlu_variation_components", {
    {"weapon_component_advanced", 35}, {"chemistry_component_advanced", 25},
    {"vlu_catalogue_schematic_ingredients", 30}, {"tailor_components", 10},
})
group("vlu_variation_crystals", {
    {"vlu_catalogue_named_crystals", 40}, {"named_color_crystals", 30},
    {"power_crystals", 20}, {"color_crystals", 10},
})
group("vlu_variation_utility", {
    {"vlu_supply_vehicledeedsnormal", 40}, {"vlu_supply_vehicledeedsrare", 10},
    {"vlu_supply_nge_house_loot_deed_01", 30},
    {"vlu_supply_nge_house_loot_deed_windowed", 20},
})
group("vlu_variation_armor", {
    {"armor_all", 60}, {"vlu_diversity_armor", 40},
})
group("vlu_variation_attachments", {
    {"armor_attachments", 50}, {"clothing_attachments", 50},
})
group("vlu_diversity_galaxy", {
    {"vlu_diversity_complete_weapon_selection", 18},
    {"vlu_diversity_collectibles", 20},
    {"vlu_diversity_armor_schematic_selection", 12},
    {"vlu_variation_components", 12}, {"vlu_variation_apparel", 8},
    {"vlu_variation_armor", 7}, {"vlu_variation_crystals", 7},
    {"vlu_variation_utility", 4}, {"vlu_variation_attachments", 4},
    {"skill_buffs", 4}, {"holocron_group", 2}, {"treasure_map", 2, "item"},
})

-- Retain each faction's identity, without three components taking 65% of
-- every faction selection. All existing signature drops live in other slots.
for _, faction in ipairs({"death_watch", "black_sun", "aakuan", "binayre", "hutt", "sennex", "rorgungan"}) do
    group("vlu_diversity_" .. faction, {
        {"vlu_diversity_" .. faction .. "_components", 40}, {"vlu_diversity_galaxy", 60},
    })
end
for _, planet in ipairs({
    {"hoth", "weapon_component_advanced"},
    {"chandrila", "vlu_diversity_collectibles"},
    {"mandalore", "vlu_diversity_death_watch_components"},
    {"hutta", "vlu_diversity_hutt_components"},
}) do
    group("vlu_diversity_" .. planet[1], {
        {planet[2], 40}, {"vlu_diversity_galaxy", 60},
    })
end
group("vlu_diversity_named", {
    {"vlu_diversity_galaxy", 50}, {"vlu_diversity_complete_weapon_selection", 20},
    {"vlu_diversity_relic_components", 10}, {"holocron_group", 10},
    {"vlu_diversity_armor_schematic_selection", 10},
})

-- The existing native rare roll reaches successful loot-generating enemies
-- galaxy-wide, including low-level ones. Preserve its chance and luck cap.
-- The original table remains in this global (the older pass registered a copy).
local rareRows, total = {}, 0
for _, entry in ipairs(rarelootsystem.lootItems) do
    assert(entry.groupTemplate ~= "vlu_diversity_galaxy", "Rare-pool baseline changed")
    local row = {}
    for key, value in pairs(entry) do row[key] = value end
    total = total + row.weight
    row.weight = math.floor(row.weight * 0.4)
    rareRows[#rareRows + 1] = row
end
assert(total == 10000000, "Rare-pool baseline weights changed")
local retained = 0
for _, row in ipairs(rareRows) do retained = retained + row.weight end
rareRows[#rareRows + 1] = {groupTemplate = "vlu_diversity_galaxy", weight = 10000000 - retained}
addLootGroupTemplate("rarelootsystem", {
    description = "", minimumLevel = 0, maximumLevel = 0, lootItems = rareRows,
})
