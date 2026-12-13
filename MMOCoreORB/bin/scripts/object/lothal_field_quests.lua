-- Both server templates inherit client art, sounds and native behavior from shipped objects.
ObjectTemplates:addTemplate(object_weapon_ranged_carbine_carbine_dh17:new {
    customName = "Fourth Shift Riveter", damageType = KINETIC, armorPiercing = MEDIUM,
    minDamage = 1450, maxDamage = 3100, attackSpeed = 2.2
}, "object/weapon/ranged/carbine/fourth_shift_riveter.iff")

ObjectTemplates:addTemplate(object_tangible_loot_tool_binoculars_broken_s1:new {
    customName = "Rainline Survey Glass", objectMenuComponent = "LothalSurveyGlassMenu"
}, "object/tangible/loot/tool/rainline_survey_glass.iff")
