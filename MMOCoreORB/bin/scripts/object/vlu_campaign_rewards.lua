-- New server identities use known working stock appearances and certifications.
-- Existing items, crafting rolls, and weapon sounds are not rewritten.
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName='Talus Campaign Operations Console',objectMenuComponent='VluCampaignConsoleMenu',
    pvpStatusBitmask=0,
},'object/tangible/furniture/all/vlu_campaign_console.iff')
-- Each field objective keeps the campaign radial on a stock, selectable prop.
local fieldEquipment = {
    map_table = object_tangible_furniture_all_frn_all_desk_map_table,
    field_radio = object_tangible_furniture_decorative_radio,
    shield_generator = object_tangible_furniture_tatooine_uber_must_generator,
    munitions_chest = object_tangible_furniture_all_frn_all_toolchest_lg_s01,
    ration_crate = object_tangible_camp_camp_crate_s1,
}
for key, prototype in pairs(fieldEquipment) do
    ObjectTemplates:addTemplate(prototype:new {
        objectMenuComponent = 'VluCampaignConsoleMenu', pvpStatusBitmask = 0,
    }, 'object/tangible/furniture/all/vlu_campaign_'..key..'.iff')
end
local weapons={
    {'siegebreaker',object_weapon_ranged_rifle_rifle_t21,'Siegebreaker Campaign Rifle',ENERGY,10000,22000,1.5},
    {'last_light',object_weapon_ranged_pistol_pistol_dl44,'Last Light Campaign Pistol',KINETIC,8000,18000,1.0},
    {'stormwarden',object_weapon_melee_polearm_lance_staff_wood_s1,'Stormwarden Campaign Staff',ELECTRICITY,10000,24000,1.5},
}
for _,row in ipairs(weapons) do
    ObjectTemplates:addTemplate(row[2]:new {
        customName=row[3],damageType=row[4],minDamage=row[5],maxDamage=row[6],attackSpeed=row[7],
        armorPiercing=HEAVY,maxCondition=100000,
    },'object/weapon/vlu_campaign_'..row[1]..'.iff')
end
local armors={
    {'marshal','Marshal of Talus Battleplate',{{'ranged_defense',40},{'melee_defense',40},{'dodge',30}}},
    {'pathfinder','Pathfinder of Talus Battleplate',{{'rifle_accuracy',40},{'pistol_accuracy',40},{'carbine_accuracy',40}}},
    {'lifeline','Lifeline of Talus Battleplate',{{'healing_injury_treatment',40},{'healing_wound_treatment',40},{'healing_injury_speed',30}}},
}
for _,row in ipairs(armors) do
    ObjectTemplates:addTemplate(object_tangible_wearables_armor_composite_armor_composite_chest_plate:new {
        customName=row[2],rating=HEAVY,vulnerability=0,specialResists=0,
        kinetic=90,energy=90,electricity=90,stun=90,blast=90,heat=90,cold=90,acid=90,lightSaber=90,
        healthEncumbrance=75,actionEncumbrance=75,mindEncumbrance=75,maxCondition=100000,skillMods=row[3],
    },'object/tangible/wearables/armor/composite/vlu_gcw_campaign_'..row[1]..'.iff')
end
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_desk_map_table:new {
    customName='Talus Campaign Victor\'s War Table',
},'object/tangible/furniture/all/vlu_campaign_war_table.iff')
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName='Talus Veteran\'s Command Display',
},'object/tangible/furniture/all/vlu_campaign_command_display.iff')
