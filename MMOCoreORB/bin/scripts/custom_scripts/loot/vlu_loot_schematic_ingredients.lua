-- Ingredients retain Vlu component budgets; original loot groups remain untouched.
addLootItemTemplate("jedi_treatment_01",{["craftingValues"]={{"useCount",1,6,0}},["customObjectName"]="Jedi Fabric Treatment",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/clothing/clothing_jedi_treatment_01.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("vlu_custom_veh_autopilot_control_module",{["craftingValues"]={},["customObjectName"]="Vehicle Autopilot Control Module",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_autopilot_control_module.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("vlu_custom_veh_body_panel",{["craftingValues"]={},["customObjectName"]="Vehicle Body Panel",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_body_panel.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("custom_veh_chassis_brace",{["craftingValues"]={{"useCount",1,3,0}},["customObjectName"]="Vehicle Chassis Brace",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_chassis_brace.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("vlu_custom_veh_engine_casing",{["craftingValues"]={},["customObjectName"]="Vehicle Engine Casing",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_engine_casing.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("vlu_custom_veh_gravity_pump",{["craftingValues"]={},["customObjectName"]="Vehicle Gravity Pump",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_gravity_pump.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("custom_veh_steering_mech",{["craftingValues"]={},["customObjectName"]="Vehicle Steering Mechanism",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_steering_mech.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("custom_veh_turbine",{["craftingValues"]={},["customObjectName"]="Vehicle Turbine",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_turbine.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("vlu_custom_veh_turbine_control_module",{["craftingValues"]={},["customObjectName"]="Vehicle Turbine Control Module",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/vehicle/custom_veh_turbine_control_module.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootItemTemplate("ancient_blackwing_pack",{["craftingValues"]={{"mindamage",30,150,0},{"maxdamage",45,225,0},{"attackspeed",-0.2,-0.7,1},{"woundchance",3,15,1}},["customObjectName"]="Ancient Blackwing Crystal Pack",["customizationStringNames"]={},["customizationValues"]={},["directObjectTemplate"]="object/tangible/component/weapon/lightsaber/lightsaber_refined_blackwing_pack.iff",["maximumLevel"]=-1,["minimumLevel"]=0})
addLootGroupTemplate("vlu_catalogue_schematic_ingredients",{["description"]="",["lootItems"]={{["itemTemplate"]="jedi_treatment_01",["weight"]=1000000},{["itemTemplate"]="vlu_custom_veh_autopilot_control_module",["weight"]=1000000},{["itemTemplate"]="vlu_custom_veh_body_panel",["weight"]=1000000},{["itemTemplate"]="custom_veh_chassis_brace",["weight"]=1000000},{["itemTemplate"]="vlu_custom_veh_engine_casing",["weight"]=1000000},{["itemTemplate"]="vlu_custom_veh_gravity_pump",["weight"]=1000000},{["itemTemplate"]="custom_veh_steering_mech",["weight"]=1000000},{["itemTemplate"]="custom_veh_turbine",["weight"]=1000000},{["itemTemplate"]="vlu_custom_veh_turbine_control_module",["weight"]=1000000},{["itemTemplate"]="ancient_blackwing_pack",["weight"]=1000000}},["maximumLevel"]=0,["minimumLevel"]=0})
vlu_diversity_equipment_selection={["description"]="",["lootItems"]={{["groupTemplate"]="vlu_diversity_weapon_selection",["weight"]=8000000},{["groupTemplate"]="vlu_catalogue_schematic_ingredients",["weight"]=2000000}},["maximumLevel"]=0,["minimumLevel"]=0}
addLootGroupTemplate("vlu_diversity_equipment_selection",vlu_diversity_equipment_selection)
local function copy(value)
if type(value) ~= "table" then return value end
local result={};for key,entry in pairs(value) do result[key]=copy(entry) end;return result
end
local galaxy=copy(vlu_diversity_galaxy);assert(galaxy ~= nil)
local changed=0
for _,entry in ipairs(galaxy.lootItems) do
if entry.groupTemplate == "vlu_diversity_weapon_selection" then
assert(entry.weight == 2500000);entry.groupTemplate="vlu_diversity_equipment_selection";changed=changed+1
end
end
assert(changed == 1)
vlu_diversity_galaxy=galaxy;addLootGroupTemplate("vlu_diversity_galaxy",galaxy)
