-- Additive reward identities. Keep stock appearances, certifications, sounds
-- and animation bindings; do not overwrite crafted or existing reward items.
ObjectTemplates:addTemplate(object_tangible_slicing_slicing_flow_analyzer:new {
    customName="Black Sun Precision Slicer Toolkit", effectiveness=30,
},"object/tangible/slicing/vlu_black_sun_precision_toolkit.iff")

for _,row in ipairs({
    {"executive","landspeeder_x34","Black Sun Executive Landspeeder",5},
    {"interceptor","speederbike_swoop","Black Sun Interceptor Swoop",10},
}) do
    local name,base,label,decay=row[1],row[2],row[3],row[4]
    ObjectTemplates:addTemplate(_G["object_mobile_vehicle_"..base]:new {
        customName=label,decayRate=decay,
    },"object/mobile/vehicle/vlu_black_sun_"..name..".iff")
    ObjectTemplates:addTemplate(_G["object_intangible_vehicle_"..base.."_pcd"]:new {
        customName=label,
    },"object/intangible/vehicle/vlu_black_sun_"..name.."_pcd.iff")
    ObjectTemplates:addTemplate(_G["object_tangible_deed_vehicle_deed_"..base.."_deed"]:new {
        customName=label.." Deed",
        generatedObjectTemplate="object/mobile/vehicle/vlu_black_sun_"..name..".iff",
        controlDeviceObjectTemplate="object/intangible/vehicle/vlu_black_sun_"..name.."_pcd.iff",
    },"object/tangible/deed/vehicle_deed/vlu_black_sun_"..name.."_deed.iff")
end

-- Earned finishes use isolated client identities and saddle mappings. Their
-- stock jetpack rig, rider pose, sound/effects and geometry are unchanged.
for _,finish in ipairs({"ember","dusk"}) do
    local stem="vlu_death_watch_jetpack_"..finish
    local label="Death Watch "..(finish=="ember" and "Ember-Forged" or "Dusk-Forged").." Jetpack"
    local shared=object_mobile_vehicle_shared_jetpack:new {
        clientTemplateFileName="object/mobile/vehicle/shared_"..stem..".iff",
        appearanceFilename="appearance/pv_"..stem..".sat",
    }
    ObjectTemplates:addClientTemplate(shared,"object/mobile/vehicle/shared_"..stem..".iff")
    ObjectTemplates:addTemplate(shared:new {templateType=VEHICLE,customName=label,decayRate=25,decayCycle=600},
        "object/mobile/vehicle/"..stem..".iff")
    ObjectTemplates:addTemplate(object_intangible_vehicle_jetpack_pcd:new {customName=label},
        "object/intangible/vehicle/"..stem.."_pcd.iff")
    ObjectTemplates:addTemplate(object_tangible_deed_vehicle_deed_jetpack_deed:new {
        customName=label.." Deed",generatedObjectTemplate="object/mobile/vehicle/"..stem..".iff",
        controlDeviceObjectTemplate="object/intangible/vehicle/"..stem.."_pcd.iff",
    },"object/tangible/deed/vehicle_deed/"..stem.."_deed.iff")
end

for _,row in ipairs({
    {"stormbreaker","object_weapon_ranged_rifle_rifle_t21","ranged/rifle", "Death Watch Stormbreaker",25000,40000,3.2,BLAST,64},
    {"executioner","object_weapon_melee_baton_baton_stun","melee/baton", "Death Watch Executioner's Baton",18000,28000,1.4,STUN,5},
    {"ghost","object_weapon_ranged_rifle_rifle_t21","ranged/rifle", "Death Watch Ghost Rifle",22000,34000,2.0,ENERGY,64},
}) do
    ObjectTemplates:addTemplate(_G[row[2]]:new {
        customName=row[4],minDamage=row[5],maxDamage=row[6],attackSpeed=row[7],
        armorPiercing=HEAVY,damageType=row[8],maxRange=row[9],maxCondition=50000,
        idealAccuracy=row[1]=="ghost" and 80 or 25,maxRangeAccuracy=row[1]=="ghost" and 40 or 0,
    },"object/weapon/"..row[3].."/vlu_death_watch_"..row[1]..".iff")
end
