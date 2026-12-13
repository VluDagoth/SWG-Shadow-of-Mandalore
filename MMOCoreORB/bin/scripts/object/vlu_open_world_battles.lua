-- A mobile chassis uses the published freight speeder appearance and NPC movement.
local freightChassis=object_mobile_vehicle_shared_tcg_military_transport
if not freightChassis then
    freightChassis=SharedCreatureObjectTemplate:new {clientTemplateFileName="object/mobile/vehicle/shared_tcg_military_transport.iff"}
    ObjectTemplates:addClientTemplate(freightChassis,freightChassis.clientTemplateFileName)
end
ObjectTemplates:addTemplate(freightChassis:new {
    gameObjectType=1024
}, "object/mobile/vlu_battle_freighter.iff")
for _,piece in ipairs({
    {object_tangible_wearables_armor_rebel_snow_armor_rebel_snow_helmet,"helmet","Scorched Pilot's Helmet","Rebel"},
    {object_tangible_wearables_armor_stormtrooper_armor_stormtrooper_chest_plate,"chest_plate","Walker Commander's Chestplate","Imperial"}
}) do
    ObjectTemplates:addTemplate(piece[1]:new{
        customName=piece[3],faction=piece[4],rating=HEAVY,vulnerability=0,specialResists=0,
        kinetic=80,energy=80,blast=80,stun=80,heat=80,cold=80,acid=80,electricity=80,lightSaber=80,
        healthEncumbrance=45,actionEncumbrance=45,mindEncumbrance=45,maxCondition=100000,
        skillMods={{"ranged_defense",20},{"melee_defense",20}}
    },"object/tangible/wearables/armor/vlu_icefield_"..piece[2]..".iff")
end
local siegeChassis=SharedCreatureObjectTemplate:new {clientTemplateFileName="object/mobile/shared_hailfire_droid.iff"}
ObjectTemplates:addClientTemplate(siegeChassis,siegeChassis.clientTemplateFileName)
ObjectTemplates:addTemplate(siegeChassis:new{gameObjectType=1024},"object/mobile/vlu_causeway_tank.iff")
