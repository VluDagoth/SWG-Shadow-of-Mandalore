-- Preserve native component identity so existing crafting slots and sockets
-- accept the rewards. The loot factory supplies functional experimentation data.
local materials={
 segment={"Heat-Scored Armor Segment","tangible/component/armor/armor_segment_composite",
    {{"armor_effectiveness",17,20,10},{"armor_special_type",32,32,0},{"armor_special_effectiveness",30,42,10},
    {"armor_integrity",1500,2400,0},{"useCount",1,1,0}}},
 focus={"Cracked Saber Focusing Component","tangible/component/weapon/lightsaber/lightsaber_module_force_crystal",
    {{"mindamage",55,75,0},{"maxdamage",85,110,0},{"attackspeed",-1,-.5,5},{"woundchance",4,8,5},
    {"hitpoints",100000,100000,0},{"forcecost",0,3,0},{"quality",7,7,0}}}
}
for key,item in pairs(materials) do
    local name="vlu_encounter_"..key
    addLootItemTemplate(name.."_item",{minimumLevel=0,maximumLevel=-1,customObjectName=item[1],
        directObjectTemplate="object/"..item[2]..".iff",craftingValues=item[3],customizationStringNames={},customizationValues={}})
    addLootGroupTemplate(name,{description="",minimumLevel=0,maximumLevel=-1,lootItems={{itemTemplate=name.."_item",weight=10000000}}})
end
for key,item in pairs(dofile("scripts/screenplays/vlu_frontier_prizes.lua")) do
    if item[3]=="material" then
        local values=key=="resonator" and {{"hit_points",2200,3600,0},{"useCount",1,1,0}}
            or {{"mindamage",100,190,0},{"maxdamage",180,320,0},{"attackspeed",-.65,-.35,1},{"hitpoints",420,650,0},{"useCount",1,1,0}}
        local group="vlu_encounter_"..key
        addLootItemTemplate(group.."_item",{minimumLevel=0,maximumLevel=-1,customObjectName=item[1],craftingValues=values,
            directObjectTemplate="object/tangible/component/"..item[2]..".iff",customizationStringNames={},customizationValues={}})
        addLootGroupTemplate(group,{description="",minimumLevel=0,maximumLevel=-1,lootItems={{itemTemplate=group.."_item",weight=10000000}}})
    end
end
