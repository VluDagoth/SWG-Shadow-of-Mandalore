-- Additive Vlu loot, calibrated from the currently loaded Vlu definitions.
-- Never copy upstream balance numbers or distribute the exclusive boss motor.
local function copy(value)
    if type(value) ~= "table" then return value end
    local result = {}
    for key, entry in pairs(value) do result[key] = copy(entry) end
    return result
end

local function variant(id, base, label, modifiers)
    assert(type(base) == "table", "Missing Vlu loot baseline: " .. id)
    local item = copy(base)
    item.customObjectName = label
    for _, property in ipairs(item.craftingValues or {}) do
        local multiplier = modifiers[property[1]]
        if multiplier then
            property[2] = property[2] * multiplier
            property[3] = property[3] * multiplier
            -- Avoid changing integer precision into an invalid sub-unit range.
            if (property[4] or 0) == 0 then
                property[2] = math.floor(property[2] + 0.5)
                property[3] = math.floor(property[3] + 0.5)
            end
        end
    end
    _G[id] = item
    addLootItemTemplate(id, item)
    return id
end

local function group(id, rows)
    local items, total = {}, 0
    for _, row in ipairs(rows) do
        local entry = {weight = row[2]}
        entry[row[3] or "itemTemplate"] = row[1]
        items[#items + 1] = entry
        total = total + row[2]
    end
    assert(total == 10000000, "Invalid Vlu loot weights: " .. id)
    local value = {description = "", minimumLevel = 0, maximumLevel = 0, lootItems = items}
    _G[id] = value
    addLootGroupTemplate(id, value)
end

-- Each family trades one quality for another. Counts remain exactly the Vlu
-- baseline. Generic level/rarity scaling still happens once in LootManager.
local families = {
    {"death_watch", "Death Watch Siege", {mindamage=1.10, maxdamage=1.10, attackspeed=0.90}},
    {"black_sun", "Black Sun Precision", {mindamage=0.95, maxdamage=0.95, midrangemod=1.10, attackspeed=1.05}},
    {"aakuan", "Aa'kuan Battle", {mindamage=1.10, maxdamage=1.10, hitpoints=0.90}},
    {"binayre", "Binayre Quickfire", {mindamage=0.90, maxdamage=0.90, attackspeed=1.10}},
    {"hutt", "Hutt Reinforced", {hitpoints=1.10, attackspeed=0.90}},
    {"sennex", "Sennex Wounding", {mindamage=0.95, maxdamage=0.95, woundchance=1.10, attackspeed=1.05}},
    {"rorgungan", "Rorgungan War", {mindamage=1.10, maxdamage=1.10, hitpoints=0.90}},
}
local bases = {
    {"barrel", blaster_rifle_barrel_advanced, "Rifle Barrel"},
    {"power_handler", blaster_power_handler_advanced, "Power Handler"},
    {"sword_core", sword_core_advanced, "Sword Core"},
}
for _, family in ipairs(families) do
    local rows = {}
    for i, base in ipairs(bases) do
        local id = variant("vlu_diversity_" .. family[1] .. "_" .. base[1],
            base[2], family[2] .. " " .. base[3], family[3])
        -- Duplicate components have a real existing arms-dealer salvage route.
        _G[id].junkDealerTypeNeeded = JUNKARMS
        _G[id].junkMinValue = 250
        _G[id].junkMaxValue = 500
        addLootItemTemplate(id, _G[id])
        rows[#rows+1] = {id, i == 1 and 3333334 or 3333333}
    end
    group("vlu_diversity_" .. family[1] .. "_components", rows)
end

-- Dormant reference component identities, rebalanced to current Vlu counterparts
-- rather than reviving the donor's damage/charges. Stable IDs retained for groups.
local relics = {
    {"legendary_bones", acklay_bones_rare, "Ancient Reinforcement Bones"},
    {"legendary_bone_shards", gorax_bone_shards_rare, "Ancient Feed Mechanism Shards"},
    {"legendary_tissue", krayt_dragon_tissue_rare, "Ancient Power Handler Tissue"},
    {"legendary_tooth", rancor_tooth, "Ancient Weapon Tooth"},
    {"legendary_vibro_unit", vibro_unit_advanced, "Ancient Vibro Unit"},
    {"mythosaur_tissue", krayt_dragon_tissue_rare, "Mythosaur Tissue"},
    {"mythosaur_scales", kimogila_scales, "Mythosaur Scales"},
    {"mythosaur_bone_segment", kimogila_bone_segment, "Mythosaur Bone Segment"},
}
local relicRows = {}
for _, row in ipairs(relics) do
    variant(row[1], row[2], row[3], {})
    relicRows[#relicRows+1] = {row[1],1125000}
end
relicRows[#relicRows+1] = {"vlu_catalogue_named_crystals",1000000,"groupTemplate"}
group("vlu_diversity_relic_components", relicRows)

-- Functional variants use real native crafting stats, not cosmetic affix text.
-- Armorbreaker has a dedicated Heavy-AP server template with stock appearance.
-- Siegebreaker is raw firepower, not a fictitious vehicle-damage multiplier.
variant("vlu_diversity_overcharged", carbine_e11, "Overcharged E-11 Carbine",
    {mindamage=1.15, maxdamage=1.15, attackhealthcost=1.20, attackactioncost=1.20, attackmindcost=1.20})
variant("vlu_diversity_quickdraw", pistol_dl44, "Quickdraw DL-44 Pistol",
    {mindamage=0.90, maxdamage=0.90, attackspeed=0.85})
variant("vlu_diversity_efficient", carbine_e11, "Efficient E-11 Carbine",
    {mindamage=0.95, maxdamage=0.95, attackhealthcost=0.80, attackactioncost=0.80, attackmindcost=0.80})
variant("vlu_diversity_hunter", rifle_t21, "Hunter's T-21 Rifle",
    {mindamage=0.95, maxdamage=0.95, attackspeed=1.10})
vlu_diversity_hunter.skillMods = {{"rifle_accuracy", 15}}
-- Re-register after adding the native-supported accuracy property.
addLootItemTemplate("vlu_diversity_hunter", vlu_diversity_hunter)
variant("vlu_diversity_armorbreaker", carbine_e11, "Armorbreaker E-11 Carbine",
    {mindamage=0.85, maxdamage=0.85, attackactioncost=1.15})
vlu_diversity_armorbreaker.directObjectTemplate = "object/weapon/ranged/carbine/vlu_armorbreaker_e11.iff"
addLootItemTemplate("vlu_diversity_armorbreaker", vlu_diversity_armorbreaker)
variant("vlu_diversity_siegebreaker", rifle_t21, "Siegebreaker T-21 Rifle",
    {mindamage=1.20, maxdamage=1.20, attackspeed=1.25, attackactioncost=1.20})
group("vlu_diversity_weapons", {
    {"vlu_diversity_overcharged",1666667}, {"vlu_diversity_quickdraw",1666667},
    {"vlu_diversity_efficient",1666667}, {"vlu_diversity_hunter",1666667},
    {"vlu_diversity_armorbreaker",1666666}, {"vlu_diversity_siegebreaker",1666666},
})
group("vlu_diversity_weapon_selection", {
    {"vlu_diversity_weapons",5000000,"groupTemplate"},
    {"vlu_catalogue_weapon_drops",5000000,"groupTemplate"},
})

variant("vlu_diversity_fortified", composite_armor_chest_plate, "Fortified Composite Chest Plate",
    {armor_integrity=1.25, armor_health_encumbrance=1.15, armor_action_encumbrance=1.15, armor_mind_encumbrance=1.15})
variant("vlu_diversity_scout", composite_armor_chest_plate, "Scout Composite Chest Plate",
    {armor_integrity=0.80, armor_health_encumbrance=0.80, armor_action_encumbrance=0.80, armor_mind_encumbrance=0.80})
variant("vlu_diversity_sentinel", composite_armor_chest_plate, "Sentinel Composite Chest Plate",
    {armor_integrity=0.90})
vlu_diversity_sentinel.skillMods = {{"block", 10}}
addLootItemTemplate("vlu_diversity_sentinel", vlu_diversity_sentinel)
group("vlu_diversity_armor", {{"vlu_diversity_fortified",3333334},
    {"vlu_diversity_scout",3333333}, {"vlu_diversity_sentinel",3333333}})

-- Existing functioning kits, buffs and decoration routes; no new fake schematics
-- or claim that a treasure-map loot group creates an encounter/intel item.
group("vlu_diversity_collectibles", {{"loot_kit_parts",7000000,"groupTemplate"},
    {"RIS_diagram",1000000}, {"vlu_tarkin_decorations",1000000,"groupTemplate"},
    {"vlu_catalogue_decoration_drops",1000000,"groupTemplate"}})
group("vlu_diversity_galaxy", {{"vlu_diversity_weapon_selection",2500000,"groupTemplate"},
    {"vlu_diversity_armor",1000000,"groupTemplate"},
    {"vlu_diversity_collectibles",3000000,"groupTemplate"},
    {"wearables_rare",1000000,"groupTemplate"},
    {"skill_buffs",1000000,"groupTemplate"}, {"holocron_group",500000,"groupTemplate"},
    {"vlu_tarkin_catalogue_schematics",500000,"groupTemplate"},
    {"treasure_map",500000}})
for _, family in ipairs(families) do
    group("vlu_diversity_" .. family[1], {
        {"vlu_diversity_" .. family[1] .. "_components",6500000,"groupTemplate"},
        {"vlu_diversity_weapon_selection",2000000,"groupTemplate"},
        {"vlu_diversity_collectibles",1000000,"groupTemplate"},
        {"skill_buffs",500000,"groupTemplate"},
    })
end
group("vlu_diversity_hoth", {{"weapon_component_advanced",6000000,"groupTemplate"},
    {"vlu_diversity_collectibles",2500000,"groupTemplate"}, {"skill_buffs",1500000,"groupTemplate"}})
group("vlu_diversity_chandrila", {{"vlu_diversity_collectibles",6000000,"groupTemplate"},
    {"chemistry_component_advanced",2500000,"groupTemplate"}, {"skill_buffs",1500000,"groupTemplate"}})
group("vlu_diversity_mandalore", {{"vlu_diversity_death_watch_components",6000000,"groupTemplate"},
    {"vlu_diversity_weapon_selection",2500000,"groupTemplate"}, {"vlu_diversity_collectibles",1500000,"groupTemplate"}})
group("vlu_diversity_hutta", {{"vlu_diversity_hutt_components",6000000,"groupTemplate"},
    {"chemistry_component_advanced",2500000,"groupTemplate"}, {"vlu_diversity_collectibles",1500000,"groupTemplate"}})
group("vlu_diversity_named", {{"vlu_diversity_weapon_selection",4000000,"groupTemplate"},
    {"vlu_diversity_collectibles",2000000,"groupTemplate"}, {"holocron_group",2000000,"groupTemplate"},
    {"vlu_diversity_armor",1000000,"groupTemplate"},
    {"vlu_diversity_relic_components",500000,"groupTemplate"},
    {"vlu_tarkin_catalogue_schematics",500000,"groupTemplate"}})

-- Keep all old rare-table entries and their relative weights. Allocate 20% of
-- that existing roll to variety, rather than increasing global drop frequency.
local expanded = copy(rarelootsystem)
local total = 0
for _, row in ipairs(expanded.lootItems) do
    row.weight = math.floor(row.weight * 0.8)
    total = total + row.weight
end
expanded.lootItems[#expanded.lootItems+1] = {groupTemplate="vlu_diversity_galaxy", weight=10000000-total}
addLootGroupTemplate("rarelootsystem", expanded)
