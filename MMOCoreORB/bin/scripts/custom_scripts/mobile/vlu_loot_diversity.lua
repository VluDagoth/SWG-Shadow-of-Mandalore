-- Called only at template registration. Copies loot slots; never changes stats,
-- faction relationships, contract completion, or an inherited parent's arrays.
VluLootDiversity = {}
local factionPatterns = {
    {"death_watch", {"death_watch", "deathwatch"}},
    {"black_sun", {"black_sun", "blacksun"}},
    {"aakuan", {"aakuan"}}, {"binayre", {"binayre"}},
    {"hutt", {"hutt", "jabba"}}, {"sennex", {"sennex"}},
    {"rorgungan", {"rorgungan"}},
}
local named = {
    axkva_min=true, nightsister_elder=true, death_watch_overlord=true,
    black_sun_overlord=true, vlu_big_tooth=true, meatlump_king=true,
}
local function copy(v)
    if type(v) ~= "table" then return v end
    local result = {}
    for k, x in pairs(v) do result[k] = copy(x) end
    return result
end
local function token(text, word)
    return ("_" .. text .. "_"):find("_" .. word .. "_", 1, true) ~= nil
end
function VluLootDiversity.groupsFor(obj, id)
    -- Exclude service NPCs and pets even if they share faction labels. Ordinary
    -- low-level mobs keep their old loot. Dedicated high-level planet/turf mobs
    -- may have no existing loot; their new rolls are intentional.
    if (obj.level or 0) < 80 then return {} end
    local identity = id .. "_" .. (obj.socialGroup or "") .. "_" .. (obj.faction or "")
    for _, part in ipairs({"pet", "recruiter", "trainer", "vendor", "merchant", "townsperson"}) do
        if token(identity, part) then return {} end
    end
    if (obj.pvpBitmask or 0) & ATTACKABLE == 0 then return {} end
    if (obj.optionsBitmask or 0) & INVULNERABLE ~= 0 then return {} end
    local planetGroup
    for _, planet in ipairs({"hoth", "chandrila", "mandalore", "hutta"}) do
        if id:match("^" .. planet .. "_") or id:match("^vlu_" .. planet .. "_") then
            planetGroup = "vlu_diversity_" .. planet
            break
        end
    end
    -- Empty-loot support summons/contract actors must not become a loot farm.
    -- Only the expressly selected wilderness/turf families gain a first table.
    if #(obj.lootGroups or {}) == 0 and not planetGroup and not id:match("^vlu_turf_") then return {} end
    local result = {}
    -- Actual faction/social identity outranks location prefixes (for example,
    -- Black Sun infiltrators inside the Death Watch bunker).
    for _, source in ipairs({(obj.socialGroup or "") .. "_" .. (obj.faction or ""), id}) do
        for _, family in ipairs(factionPatterns) do
            for _, pattern in ipairs(family[2]) do
                if token(source, pattern) then
                    result[#result+1] = {"vlu_diversity_" .. family[1], 800000}
                    break
                end
            end
            if #result > 0 then break end
        end
        if #result > 0 then break end
    end
    if planetGroup then result[#result+1] = {planetGroup, 400000} end
    if named[id] or id:match("^vlu_turf_%w+_commander$") then
        result[#result+1] = {"vlu_diversity_named", 400000}
    end
    return result
end
function VluLootDiversity.decorate(obj, id)
    local selected = VluLootDiversity.groupsFor(obj, id)
    if #selected == 0 then return obj end
    local slots = copy(obj.lootGroups or {})
    local existing = {}
    for _, slot in ipairs(slots) do
        for _, row in ipairs(slot.groups or {}) do existing[row.group] = true end
    end
    for _, choice in ipairs(selected) do
        if not existing[choice[1]] then
            slots[#slots+1] = {lootChance=choice[2], groups={{group=choice[1], chance=10000000}}}
        end
    end
    -- A shallow field copy with the original inheritance chain retains ordinary
    -- Creature fields; only lootGroups is a new deep-copied value.
    local result = {}
    for key, value in pairs(obj) do result[key] = value end
    result.lootGroups = slots
    return setmetatable(result, getmetatable(obj))
end
