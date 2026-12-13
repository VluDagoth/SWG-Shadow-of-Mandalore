-- Append one guaranteed discovery slot; preserve every original slot and field.
-- Eligibility uses the pre-decoration definition so empty-loot actors stay empty,
-- except wilderness/turf actors already explicitly enabled by the prior decorator.
VluHuntRewards = {}
local factions = {
    {"death_watch", "death_watch", "deathwatch"}, {"black_sun", "black_sun", "blacksun"},
    {"aakuan", "aakuan"}, {"binayre", "binayre"}, {"hutt", "hutt", "jabba"},
    {"sennex", "sennex"}, {"rorgungan", "rorgungan"},
}
local function token(text, word)
    return ("_" .. text .. "_"):find("_" .. word .. "_", 1, true) ~= nil
end
function VluHuntRewards.profile(obj, id)
    id = id:lower()
    local identity = id .. "_" .. (obj.socialGroup or ""):lower() .. "_" .. (obj.faction or ""):lower()
    if (obj.level or 0) < 1 or (obj.pvpBitmask or 0) & ATTACKABLE == 0 or
       (obj.optionsBitmask or 0) & INVULNERABLE ~= 0 then return nil end
    if (obj.creatureBitmask or 0) & BABY ~= 0 then return nil end
    for _, part in ipairs({"pet", "baby", "recruiter", "trainer", "vendor", "merchant", "townsperson",
                           "summon", "summoned", "support", "escort", "hologram"}) do
        if token(identity, part) then return nil end
    end
    if #(obj.lootGroups or {}) == 0 and #VluLootDiversity.groupsFor(obj, id) == 0 then return nil end
    if token(id, "dwb") or token(id, "bunker") then return "vlu_hunt_bunker" end
    if token(id, "exar") or token(id, "catacomb") then return "vlu_hunt_temple" end
    if token(id, "dungeon") or token(id, "cave") then return "vlu_hunt_dungeon" end
    -- Black Sun bunker actors can share Death Watch's social group. Their actual
    -- faction must win, rather than whichever family appears first in the list.
    for _, source in ipairs({(obj.faction or ""):lower(), (obj.socialGroup or ""):lower(), id}) do
        for _, family in ipairs(factions) do
            for i = 2, #family do
                if token(source, family[i]) then return "vlu_hunt_" .. family[1] end
            end
        end
    end
    for _, planet in ipairs({"hoth", "chandrila", "mandalore", "hutta", "tatooine", "corellia", "naboo",
                             "rori", "talus", "dantooine", "dathomir", "endor", "yavin4", "lok", "taanab"}) do
        if id:match("^" .. planet .. "_") or id:match("^vlu_" .. planet .. "_") then
            return "vlu_hunt_planet_" .. planet
        end
    end
    -- Existing dungeon-tagged definitions often have ordinary names rather than
    -- a cave/bunker prefix. Use their established loot marker, not guessed location.
    for _, slot in ipairs(obj.lootGroups or {}) do
        for _, row in ipairs(slot.groups or {}) do
            if row.group == "vlu_dungeon_catalogue_rare" then return "vlu_hunt_dungeon" end
        end
    end
    if token(identity, "spider") or token(identity, "snake") then return "vlu_hunt_venomous" end
    if (obj.meatType or "") ~= "" or (obj.hideType or "") ~= "" or (obj.boneType or "") ~= "" then
        if obj.diet == HERBIVORE then return "vlu_hunt_herbivore" end
        return "vlu_hunt_creature"
    end
    return "vlu_hunt_general"
end
local priorDecorate = VluLootDiversity.decorate
function VluLootDiversity.decorate(obj, id)
    local selected = VluHuntRewards.profile(obj, id)
    local decorated = priorDecorate(obj, id)
    if not selected then return decorated end
    for _, slot in ipairs(decorated.lootGroups or {}) do
        for _, row in ipairs(slot.groups or {}) do
            if row.group:match("^vlu_hunt_") then return decorated end
        end
    end
    local result, slots = {}, {}
    for key, value in pairs(decorated) do result[key] = value end
    for i, slot in ipairs(decorated.lootGroups or {}) do slots[i] = slot end
    slots[#slots + 1] = {lootChance = 10000000, groups = {{group = selected, chance = 10000000}}}
    result.lootGroups = slots
    return setmetatable(result, getmetatable(decorated))
end
