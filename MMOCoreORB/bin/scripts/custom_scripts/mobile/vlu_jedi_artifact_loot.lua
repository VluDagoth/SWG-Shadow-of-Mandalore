-- Registration-time policy: exact identities, not a substring or level match.
-- Some mission IDs contain "master" even when the actor is an Initiate/Knight.
VluJediArtifactLoot = {}
local eligible = {
    light_jedi_master = true,
    dark_jedi_master = true,
    bh_dark_jedi_master = true,
    dolac_dark_jedi_master = true,
    force_ascendant_mission_light_jedi_master = true,
    force_ascendant_mission_dark_jedi_master = true,
    fa_regular_global_light_jedi_master_neutral_none_hard_5 = true,
    fa_regular_global_dark_jedi_master_neutral_none_hard_5 = true,
    master_prophet_of_the_dark_side = true,
    roaming_jedi_npc = true,
    bh_luke_skywalker = true,
    bh_mara_jade = true,
    exar_kun = true,
}

function VluJediArtifactLoot.isEligible(obj, id)
    return eligible[id] == true
        and (obj.level or 0) > 0
        and (obj.pvpBitmask or 0) & ATTACKABLE ~= 0
        and (obj.optionsBitmask or 0) & INVULNERABLE == 0
        and (obj.creatureBitmask or 0) & BABY == 0
        and #(obj.lootGroups or {}) > 0
end

local priorDecorate = VluLootDiversity.decorate
function VluLootDiversity.decorate(obj, id)
    local selected = VluJediArtifactLoot.isEligible(obj, id)
    local decorated = priorDecorate(obj, id)
    if not selected then return decorated end
    for _, slot in ipairs(decorated.lootGroups or {}) do
        for _, row in ipairs(slot.groups or {}) do
            if row.group == "vlu_jedi_master_artifacts" then return decorated end
        end
    end
    -- Do not mutate parents: generated mission children share inherited arrays.
    local result, slots = {}, {}
    for key, value in pairs(decorated) do result[key] = value end
    for i, slot in ipairs(decorated.lootGroups or {}) do slots[i] = slot end
    -- Live globalLootChanceMultiplier is 3.0: 1% base => 3% effective total,
    -- NOT 3% per artifact. Validator deliberately fails if that setting changes.
    slots[#slots + 1] = {
        lootChance = 100000,
        groups = {{group = "vlu_jedi_master_artifacts", chance = 10000000}},
    }
    result.lootGroups = slots
    return setmetatable(result, getmetatable(decorated))
end
