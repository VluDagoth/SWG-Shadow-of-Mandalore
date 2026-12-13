-- Keep the server template identities used by the field-base support bindings.
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_desk_map_table:new {
    customName="Squad Tactical Map Table", maxCondition=50000,
    noBuildRadius=0, pvpStatusBitmask=0, optionsBitmask=0,
    objectMenuComponent="VluSquadBaseCoreMenu",
},"object/tangible/furniture/all/vlu_squad_base_core.iff")

local stations={
    medical={object_tangible_camp_camp_cot_s3, "Squad Triage Cot"},
    resupply={object_tangible_container_drum_large_plain_crate_s02, "Squad Ration Crate"},
    repair={object_tangible_furniture_all_frn_all_toolchest_lg_s01, "Squad Armorer's Tool Chest"},
    recon={object_tangible_furniture_all_frn_all_desk_radar_topology_screen, "Squad Recon Scope"},
    uplink={object_tangible_furniture_all_frn_all_command_console, "Squad Field Comms Console"},
}
for kind,station in pairs(stations) do
    ObjectTemplates:addTemplate(station[1]:new {
        customName=station[2], maxCondition=20000, noBuildRadius=0,
        pvpStatusBitmask=0, optionsBitmask=0, containerVolumeLimit=0,
        objectMenuComponent="VluSquadBaseServiceMenu",
    },"object/tangible/furniture/all/vlu_squad_module_"..kind..".iff")
end

local fixtures={
    shelter={object_tangible_camp_camp_tent_s4, "Squad Field Shelter"},
    pavilion={object_tangible_camp_camp_pavilion_s2, "Squad Command Pavilion"},
    manifest={object_tangible_camp_camp_crate_s1, "Quartermaster's Manifest Crate"},
    lamp={object_tangible_camp_camp_light_s3, "Squad Perimeter Light"},
    seat={object_tangible_camp_camp_chair_s3, "Squad Briefing Chair"},
    stores={object_tangible_container_drum_large_plain_crate_s03, "Squad Transit Case"},
    arms={object_tangible_furniture_gcw_gcw_weapon_rack_01, "Squad Arms Rack"},
    imperial={object_tangible_event_perk_shared_banner_imperial_style_01, "Imperial Field Standard"},
    rebel={object_tangible_event_perk_shared_banner_rebel_style_01, "Rebel Field Standard"},
    watch={object_tangible_camp_camp_control_panel, "Squad Watch Post"},
}
local raidEquipment={
    dish={object_tangible_furniture_all_frn_all_desk_radar_topology_screen, "Tracking Array"},
    cipher={object_tangible_camp_camp_control_panel, "Scrambled Access Panel"},
    scanner={object_tangible_furniture_all_frn_all_desk_map_table, "Biometric Reader"},
    regulator={object_tangible_furniture_all_frn_all_toolchest_lg_s01, "Shield Power Regulator"},
    override={object_tangible_furniture_all_frn_all_command_console, "Command Override Console"},
}
for kind,fixture in pairs(raidEquipment) do fixtures[kind]=fixture end
for kind,fixture in pairs(fixtures) do
    ObjectTemplates:addTemplate(fixture[1]:new {
        customName=fixture[2], maxCondition=20000, noBuildRadius=0,
        pvpStatusBitmask=0, optionsBitmask=0, containerVolumeLimit=0,
        objectMenuComponent=raidEquipment[kind] and "FieldRaidMenu" or (kind=="manifest" or kind=="watch") and "VluSquadBaseServiceMenu" or "VluSquadBaseInertMenu",
    },"object/tangible/camp/vlu_squad_"..kind..".iff")
end
ObjectTemplates:addTemplate(object_tangible_container_drum_large_plain_crate_s01:new {
    customName="Squad Reinforced Barricade",maxCondition=50000,noBuildRadius=0,
    pvpStatusBitmask=0,optionsBitmask=0,containerVolumeLimit=0,
    objectMenuComponent="VluSquadBaseInertMenu",
},"object/tangible/container/drum/vlu_squad_barricade.iff")
ObjectTemplates:addTemplate(object_weapon_ranged_turret_turret_tower_large:new {
    customName="Squad Sentry Cannon",minDamage=750,maxDamage=1200,
    attackSpeed=3,maxRange=100,
},"object/weapon/ranged/turret/vlu_squad_sentry_weapon.iff")
ObjectTemplates:addTemplate(object_installation_turret_turret_tower_large:new {
    customName="Squad Limited Sentry",maxCondition=50000,noBuildRadius=0,
    pvpStatusBitmask=0,optionsBitmask=0,rating=HEAVY,vulnerability=0,
    kinetic=75,energy=75,electricity=75,stun=75,blast=75,heat=75,cold=75,acid=75,lightSaber=75,
    chanceHit=1,weapon="object/weapon/ranged/turret/vlu_squad_sentry_weapon.iff",
    objectMenuComponent="VluSquadBaseInertMenu",
},"object/installation/turret/vlu_squad_sentry.iff")

ObjectTemplates:addTemplate(object_tangible_camp_camp_crate_s1:new {
    customName="Headquarters Munitions Crate", containerVolumeLimit=0,
    objectMenuComponent="FieldHeadquartersStoresMenu",
}, "object/tangible/camp/vlu_headquarters_munitions.iff")

-- Quest cargo uses the stock client appearances and a distinct server identity.
for key,row in pairs({
    transmission={object_tangible_loot_misc_picture_handheld_s01,"Recovered Alderaanian Transmission"},
    consignment={object_tangible_camp_camp_crate_s1,"Sealed Bestine Market Consignment"},
    patrol_log={object_tangible_loot_misc_picture_handheld_s01,"Civil Patrol Log"},
}) do
    ObjectTemplates:addTemplate(row[1]:new{customName=row[2],noTrade=1,containerVolumeLimit=0},
        "object/tangible/loot/misc/vlu_field_"..key..".iff")
end
