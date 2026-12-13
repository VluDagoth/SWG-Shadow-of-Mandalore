-- Everyday discoveries are separate from the existing rare jackpot pools.
-- Do not redirect private crate snapshots back to acquisition groups.
local function group(name, choices)
    local value = {description = "", minimumLevel = 0, maximumLevel = -1, lootItems = {}}
    local total = 0
    for _, choice in ipairs(choices) do
        local weight = choice[2] * 100000
        total = total + weight
        value.lootItems[#value.lootItems + 1] = {groupTemplate = choice[1], weight = weight}
    end
    assert(total == 10000000, name)
    addLootGroupTemplate(name, value)
end
group("vlu_hunt_decorations", {
    {"vlu_tarkin_decorations", 60}, {"vlu_catalogue_decoration_drops", 25},
    {"vlu_supply_artifactreward", 15},
})
group("vlu_hunt_common", {
    {"vlu_hunt_decorations", 35}, {"vlu_variation_components", 30},
    {"vlu_diversity_armor_schematic_selection", 15},
    {"vlu_variation_apparel", 10}, {"vlu_variation_armor", 10},
})
group("vlu_hunt_rare", {
    {"vlu_catalogue_named_crystals", 25}, {"vlu_diversity_relic_components", 20},
    {"vlu_variation_utility", 20}, {"vlu_catalogue_supply_crates", 10},
    {"vlu_diversity_armor_schematic_selection", 15}, {"holocron_group", 10},
})
local function profile(name, theme, share, rare)
    group("vlu_hunt_" .. name, {
        {"vlu_hunt_common", 100 - share - rare}, {theme, share}, {"vlu_hunt_rare", rare},
    })
end
profile("general", "vlu_variation_components", 15, 5)
profile("creature", "chemistry_component_advanced", 25, 5)
profile("venomous", "chemistry_component_advanced", 40, 5)
profile("herbivore", "tailor_components", 30, 5)
profile("dungeon", "vlu_catalogue_schematic_ingredients", 25, 10)
profile("bunker", "vlu_diversity_death_watch_components", 30, 10)
profile("temple", "vlu_catalogue_named_crystals", 15, 10)
for _, faction in ipairs({"death_watch", "black_sun", "aakuan", "binayre", "hutt", "sennex", "rorgungan"}) do
    profile(faction, "vlu_diversity_" .. faction .. "_components", 30, 5)
end
for _, planet in ipairs({
    {"hoth", "weapon_component_advanced", 30},
    {"chandrila", "vlu_hunt_decorations", 30},
    {"mandalore", "vlu_diversity_death_watch_components", 30},
    {"hutta", "vlu_diversity_hutt_components", 30},
    {"tatooine", "vlu_catalogue_schematic_ingredients", 25},
    {"corellia", "vlu_variation_attachments", 25},
    {"naboo", "vlu_variation_apparel", 25},
    {"rori", "chemistry_component_advanced", 25},
    {"talus", "weapon_component_advanced", 25},
    {"dantooine", "vlu_variation_components", 30},
    {"dathomir", "chemistry_component_advanced", 35},
    {"endor", "tailor_components", 25},
    {"yavin4", "vlu_hunt_decorations", 35},
    {"lok", "vlu_catalogue_schematic_ingredients", 30},
    {"taanab", "vlu_variation_components", 25},
}) do
    profile("planet_" .. planet[1], planet[2], planet[3], 5)
end
