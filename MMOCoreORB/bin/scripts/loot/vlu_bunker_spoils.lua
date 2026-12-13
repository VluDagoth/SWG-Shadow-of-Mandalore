local function gun(min,max,speed)
    return {{"mindamage",min,min,0},{"maxdamage",max,max,0},{"attackspeed",speed,speed,2},{"midrangemod",35,35,0}}
end
local component={{"mindamage",165,210,0},{"maxdamage",260,380,0},{"attackspeed",-.5,-.35,2},{"hitpoints",550,850,0},{"useCount",1,1,0}}
local spoils={
    mandalore={{"Kord's Beskar Breaker","weapon/melee/2h_sword/2h_sword_maul",gun(19500,30000,1.8)},
        {"Basilisk Siege Capacitor","tangible/component/weapon/blaster_power_handler",component},{"Scorched Clan Banner","tangible/event_perk/banner_generic_s01"}},
    hoth={{"Garrison Zero Repeater","weapon/ranged/heavy/garrison_zero_repeater",gun(16000,26000,1.15)},
        {"Frost-scored Officer's Breastplate","tangible/wearables/armor/stormtrooper/armor_stormtrooper_chest_plate",
        {{"armor_effectiveness",76,80,0},{"armor_integrity",62000,85000,0}}},{"Garrison Zero AT-ST Head","tangible/vlu_bunker/walker_head"}},
    hutta={{"Gilded Fang","weapon/melee/knife/knife_vibroblade",gun(15000,23500,1.0)},
        {"Assassin Droid Targeting Eye","tangible/component/weapon/scope_weapon_advanced",component},{"Black Stone Banquet Table","tangible/vlu_bunker/banquet_table"}},
    moraband={{"Orvek's Chainblade","weapon/melee/2h_sword/2h_sword_sith",gun(18200,29500,1.6)},
        {"Ninth Seal Saber Crystal","tangible/component/weapon/lightsaber/lightsaber_module_force_crystal",
        {{"mindamage",180,240,0},{"maxdamage",250,390,0},{"quality",7,7,0},{"hitpoints",100000,100000,0}}},
        {"Whispering Funerary Mask","tangible/vlu_bunker/funerary_mask"}},
    mustafar={{"Ash Battery Rotary Cannon","weapon/ranged/heavy/ash_battery_rotary_cannon",gun(19000,31000,1.55)},
        {"Overpressure Recoil Assembly","tangible/component/weapon/projectile_feed_mechanism",component},{"Cycling Turbolaser Breech","tangible/vlu_bunker/battery_breech"}}
}
for planet,items in pairs(spoils) do
    local group="vlu_bunker_"..planet
    local drops={}
    for index,item in ipairs(items) do
        local key=group.."_prize"..index
        addLootItemTemplate(key,{minimumLevel=0,maximumLevel=-1,customObjectName=item[1],
            directObjectTemplate="object/"..item[2]..".iff",craftingValues=item[3] or {},customizationStringNames={},customizationValues={}})
        table.insert(drops,{itemTemplate=key,weight=({4500000,3500000,2000000})[index]})
    end
    addLootGroupTemplate(group,{description="",minimumLevel=0,maximumLevel=-1,lootItems=drops})
end
