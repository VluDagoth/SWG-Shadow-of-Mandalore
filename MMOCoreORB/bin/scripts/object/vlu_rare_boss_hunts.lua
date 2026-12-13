-- Use the fourth-generation lightsaber rules with the published hilt appearances.
local base = object_weapon_melee_sword_crafted_saber_sword_lightsaber_one_handed_gen4
ObjectTemplates:addTemplate(base:new {
    clientTemplateFileName="object/weapon/melee/sword/shared_sword_lightsaber_adeen.iff"
}, "object/weapon/melee/sword/vlu_hunt_adeen.iff")
ObjectTemplates:addTemplate(base:new {
    clientTemplateFileName="object/weapon/melee/sword/crafted_saber/shared_sword_lightsaber_one_handed_gen4_must.iff"
}, "object/weapon/melee/sword/vlu_hunt_mustafar.iff")

local chassis = SharedCreatureObjectTemplate:new {
    clientTemplateFileName="object/mobile/som/shared_cww8_battle_droid.iff"
}
ObjectTemplates:addClientTemplate(chassis, chassis.clientTemplateFileName)
ObjectTemplates:addTemplate(chassis:new {gameObjectType=1024}, "object/mobile/vlu_hunt_cww8.iff")
