-- Not included by serverobjects until the paired adventure release is ready.
for key,definition in pairs(dofile("scripts/screenplays/vlu_dungeon_catalogue.lua")) do
    ObjectTemplates:addTemplate(object_tangible_veteran_reward_frn_vet_display_stand:new {
        customName=definition.name.." Victory Display",objectMenuComponent="TangibleObjectMenuComponent",
    },"object/tangible/furniture/decorative/vlu_"..key.."_trophy.iff")
end
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Galactic Activity Journal",containerVolumeLimit=0,
    objectMenuComponent="VluActivityJournalMenu",
},"object/tangible/loot/misc/vlu_activity_journal.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Companion Contract Objective",objectMenuComponent="VluBeastContractMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_beast_contract_marker.iff")
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Field Companion Training Manual",useCount=1,maxCondition=1000,
    objectMenuComponent="VluBeastSupplyMenu",
},"object/tangible/loot/misc/vlu_beast_manual.iff")
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Master Handler Field Kit",containerVolumeLimit=0,objectMenuComponent="VluBeastFieldKitMenu",
},"object/tangible/loot/misc/vlu_beast_field_kit.iff")
ObjectTemplates:addTemplate(object_tangible_veteran_reward_frn_vet_display_stand:new {
    customName="Companion Sanctuary Display",objectMenuComponent="TangibleObjectMenuComponent",
},"object/tangible/furniture/decorative/vlu_beast_sanctuary_display.iff")
ObjectTemplates:addTemplate(object_tangible_event_perk_shared_banner_generic_s01:new {
    customName="Stronghold Rally Standard",objectMenuComponent="VluUnderworldStrongholdMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_underworld_stronghold.iff")
for _,recipe in pairs(dofile("scripts/screenplays/vlu_underworld_rules.lua").recipes) do
    local parent=_G[recipe.parent]
    assert(parent,"War Forge weapon parent must be registered first")
    ObjectTemplates:addTemplate(parent:new {customName=recipe.name,
        minDamage=recipe.minDamage,maxDamage=recipe.maxDamage,attackSpeed=recipe.attackSpeed,
        armorPiercing=HEAVY,maxCondition=100000,
    },recipe.template)
end
for _,weapon in ipairs(dofile("scripts/screenplays/vlu_adventure_weapon_rewards.lua")) do
    local parent=_G[weapon.parent]
    assert(parent,"Expedition weapon parent must be registered first: "..weapon.id)
    ObjectTemplates:addTemplate(parent:new {customName=weapon.name,
        minDamage=weapon.minDamage,maxDamage=weapon.maxDamage,attackSpeed=weapon.attackSpeed,
        armorPiercing=HEAVY,maxCondition=100000,
    },"object/weapon/vlu_adventure_"..weapon.id..".iff")
end
for _,row in ipairs({
    {"corvette",object_building_general_shared_space_dungeon_corellian_corvette,"Captured Shipment Corvette"},
    {"mansion",object_building_player_shared_player_house_naboo_large_style_01,"Obsidian Vault Estate"},
    {"temple",object_building_yavin_shared_temple_exar_kun,"Lost Mandalorian Archive"},
}) do
    assert(row[2],"Private expedition building parent must be registered first")
    ObjectTemplates:addTemplate(row[2]:new {customName=row[3],publicStructure=0,lotSize=0,
        baseMaintenanceRate=0,childObjects={},skillMods={},},
        "object/building/general/vlu_adventure_"..row[1]..".iff")
end
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Expedition Operations Console",objectMenuComponent="VluAdventureInteriorMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_adventure_interior_console.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Archaeological Survey Console",objectMenuComponent="VluExcavationMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_excavation_console.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Expedition Bureau",objectMenuComponent="VluAdventureBrokerMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_adventure_broker.iff")
-- Reward names belong to the delivered objects, not just their shop rows.
ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
    customName="Revenant Signal Kit",objectMenuComponent="VluNemesisSignalMenu",
    containerVolumeLimit=0,
},"object/tangible/loot/misc/vlu_nemesis_signal_kit.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Contested Cargo Beacon",objectMenuComponent="VluContestedSalvageMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_salvage_beacon.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Great Hunt Trail Marker",objectMenuComponent="VluGreatHuntMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_hunt_marker.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Convoy Rescue Beacon",objectMenuComponent="VluHothExpeditionMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_hoth_beacon.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Intercepted Command Signal",objectMenuComponent="VluAdventureNemesisMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_nemesis_marker.iff")
ObjectTemplates:addTemplate(object_tangible_furniture_all_frn_all_command_console:new {
    customName="Guild Campaign Field Console",objectMenuComponent="VluGuildExpeditionMenu",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/furniture/all/vlu_guild_campaign_console.iff")
ObjectTemplates:addTemplate(object_tangible_camp_camp_tent_s1:new {
    customName="Expedition Forward Camp",objectMenuComponent="TangibleObjectMenuComponent",
    maxCondition=10000,noBuildRadius=0,pvpStatusBitmask=0,optionsBitmask=0,
    containerVolumeLimit=0,
},"object/tangible/camp/vlu_adventure_field_tent.iff")
for _,row in ipairs({
    {"display",object_tangible_veteran_reward_frn_vet_display_stand,"Expedition Display Stand"},
    {"lounge",object_tangible_furniture_modern_couch_modern_style_02,"Vault Expedition Lounge"},
    {"standard",object_tangible_event_perk_shared_banner_generic_s01,"Boarding Victory Standard"},
    {"archive",object_tangible_veteran_reward_frn_vet_display_stand,"Archaeologist's Archive Display"},
    {"nemesis_trophy",object_tangible_veteran_reward_frn_vet_display_stand,"Revenant Command Trophy"},
}) do
    assert(row[2],"Adventure reward parent must be registered first: "..row[1])
    ObjectTemplates:addTemplate(row[2]:new {customName=row[3],objectMenuComponent="TangibleObjectMenuComponent"},
        "object/tangible/furniture/decorative/vlu_adventure_"..row[1]..".iff")
end
