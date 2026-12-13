for _,kind in ipairs({"healing","resupply","shield","ammunition"}) do
    local names={healing="GCW Field Healing Station",resupply="GCW Field Resupply Station",
        shield="GCW Defensive Shield Generator",ammunition="GCW Field Ammunition Cache"}
    local name=names[kind]
    ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
        customName=name.." Controller",objectMenuComponent="VluGcwSupportControllerMenu",
    },"object/tangible/loot/misc/vlu_gcw_support_"..kind..".iff")
    ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
        customName=name,objectMenuComponent="VluGcwSupportStationMenu",maxCondition=100000,
        pvpStatusBitmask=0,
    },"object/tangible/furniture/all/vlu_gcw_support_"..kind..".iff")
end
ObjectTemplates:addTemplate(object_tangible_medicine_stimpack_sm_s1:new {
    gameObjectType=8236,
    customName="GCW Field First Aid Kit",effectiveness=1000,useCount=10,
},"object/tangible/medicine/vlu_gcw_field_first_aid.iff")
