-- Three mutually exclusive chest-slot specializations, in three fixed tiers.
-- No existing armor is mutated, consumed or silently replaced by a purchase.
local roles = {
    {"assault", "Assault", {"rifle_accuracy", "pistol_accuracy", "carbine_accuracy", "onehandmelee_accuracy", "twohandmelee_accuracy", "polearm_accuracy"}},
    {"defender", "Defender", {"melee_defense", "ranged_defense", "dodge", "block", "counterattack"}},
    {"medic", "Field Medic", {"healing_injury_treatment", "healing_wound_treatment", "healing_injury_speed", "healing_wound_speed"}},
}
local tiers = {
    {"standard", "Standard", 80, 10},
    {"elite", "Elite", 85, 20},
    {"legendary", "Legendary", 90, 30},
}
for _, tier in ipairs(tiers) do
    for _, role in ipairs(roles) do
        local mods = {}
        for _, name in ipairs(role[3]) do mods[#mods+1] = {name, tier[4]} end
        local template = object_tangible_wearables_armor_composite_armor_composite_chest_plate:new {
            customName = "GCW "..tier[2].." "..role[2].." Breastplate",
            rating = HEAVY,
            vulnerability = 0,
            specialResists = 0,
            kinetic = tier[3], energy = tier[3], electricity = tier[3],
            stun = tier[3], blast = tier[3], heat = tier[3], cold = tier[3],
            acid = tier[3], lightSaber = tier[3],
            healthEncumbrance = 100, actionEncumbrance = 100, mindEncumbrance = 100,
            maxCondition = 50000,
            skillMods = mods,
        }
        ObjectTemplates:addTemplate(template,
            "object/tangible/wearables/armor/composite/vlu_gcw_"..tier[1].."_"..role[1]..".iff")
    end
end
