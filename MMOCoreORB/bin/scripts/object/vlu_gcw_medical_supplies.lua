-- Guaranteed requisition supplies. Native pharmaceutical templates initialize
-- power, charges and treatment requirements without a crafting roll.
-- Existing client identities and ordinary medical skill/usage checks retained.
local supplies = {
    {"stimpack", "GCW Field Trauma Kit", object_tangible_medicine_stimpack_sm_s1, 5000},
    {"cure_poison", "GCW Poison Treatment Kit", object_tangible_medicine_medpack_cure_poison, 1000},
    {"cure_disease", "GCW Disease Treatment Kit", object_tangible_medicine_medpack_cure_disease, 1000},
    {"wound_health", "GCW Health Wound Kit", object_tangible_medicine_medpack_wound_health, 1000},
    {"wound_action", "GCW Action Wound Kit", object_tangible_medicine_medpack_wound_action, 1000},
    {"wound_strength", "GCW Strength Wound Kit", object_tangible_medicine_medpack_wound_strength, 1000},
    {"wound_constitution", "GCW Constitution Wound Kit", object_tangible_medicine_medpack_wound_constitution, 1000},
    {"wound_quickness", "GCW Quickness Wound Kit", object_tangible_medicine_medpack_wound_quickness, 1000},
    {"wound_stamina", "GCW Stamina Wound Kit", object_tangible_medicine_medpack_wound_stamina, 1000},
}
for _, row in ipairs(supplies) do
    local template = row[3]:new {
        -- Native SharedObjectTemplate iterates raw Lua keys, not inherited
        -- fields. Without this, the client generic-medicine type (8205)
        -- survives and ObjectManager cannot instantiate the paid reward.
        gameObjectType = row[3].gameObjectType,
        customName = row[2],
        useCount = 50,
        effectiveness = row[4],
    }
    ObjectTemplates:addTemplate(template, "object/tangible/medicine/vlu_gcw_"..row[1]..".iff")
end
