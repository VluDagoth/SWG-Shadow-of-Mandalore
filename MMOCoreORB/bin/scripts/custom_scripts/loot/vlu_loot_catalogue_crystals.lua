-- Named crystal identities use Vlu's existing rare-crystal balance and its
-- already-supported color variants. No new crystal stats or slot rules.
local function copy(value)
    if type(value) ~= "table" then return value end
    local result = {}
    for key, entry in pairs(value) do result[key] = copy(entry) end
    return result
end

local identities = {
    "baass_wisdom", "banes_heart", "bnars_sacrifice", "bondaras_folly",
    "dawn_of_dagobah", "gallias_intuition", "horns_future", "kenobis_legacy",
    "kits_ferocity", "mauls_vengence", "mundis_response", "prowess_of_plo_koon",
    "qui_gons_devotion", "quintessence_of_the_force", "strength_of_luminaria",
    "ulics_redemption", "windus_guile", "sunriders_destiny",
}
assert(type(force_crystal_kuns_blood) == "table", "Missing Vlu rare-crystal baseline")
local entries = {}
local weight = math.floor(10000000 / #identities)
local remainder = 10000000 - weight * #identities
for index, suffix in ipairs(identities) do
    local color = _G["force_color_" .. suffix]
    assert(type(color) == "table" and color.customObjectName ~= "", "Missing Vlu named crystal color")
    local colorValue
    for _, property in ipairs(color.craftingValues) do
        if property[1] == "color" then colorValue = copy(property) end
    end
    assert(colorValue and colorValue[2] == colorValue[3] and colorValue[2] >= 0 and colorValue[2] <= 30)
    local value = copy(force_crystal_kuns_blood)
    value.customObjectName = color.customObjectName
    if suffix == "mauls_vengence" then value.customObjectName = "Maul's Vengeance" end
    if suffix == "strength_of_luminaria" then value.customObjectName = "Strength of Luminara" end
    local replaced = false
    for i, property in ipairs(value.craftingValues) do
        if property[1] == "color" then value.craftingValues[i] = colorValue; replaced = true end
    end
    assert(replaced, "Vlu crystal baseline has no color property")
    local identity = "force_crystal_" .. suffix
    _G[identity] = value
    addLootItemTemplate(identity, value)
    entries[#entries + 1] = {itemTemplate = identity, weight = weight + (index <= remainder and 1 or 0)}
end
addLootGroupTemplate("vlu_catalogue_named_crystals", {
    description = "", minimumLevel = 0, maximumLevel = 0, lootItems = entries
})
