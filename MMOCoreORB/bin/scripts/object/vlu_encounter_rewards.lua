local reflection="object/tangible/furniture/decorative/shared_vlu_keeper_reflection.iff"
local projected=SharedTangibleObjectTemplate:new{clientTemplateFileName=reflection}
ObjectTemplates:addClientTemplate(projected,reflection)
ObjectTemplates:addTemplate(projected:new{}, "object/tangible/furniture/decorative/vlu_keeper_reflection.iff")
local hull="object/tangible/furniture/decorative/shared_vlu_warrens_hull.iff"
local clientHull=SharedTangibleObjectTemplate:new{clientTemplateFileName=hull}
ObjectTemplates:addClientTemplate(clientHull,hull)
ObjectTemplates:addTemplate(clientHull:new{}, "object/tangible/furniture/decorative/vlu_warrens_hull.iff")
local harpoonDraft="object/draft_schematic/weapon/shared_vlu_warden_harpoon.iff"
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_shared_lance_vibro:new{clientTemplateFileName=harpoonDraft},harpoonDraft)
-- Each prize reuses its parent's client art and native object type.
local function reward(key,name,parent,attributes)
    local props={}
    for k,v in pairs(attributes or {}) do props[k]=v end
    props.customName=name
    ObjectTemplates:addTemplate(assert(parent,"Missing reward base for "..key):new(props),"object/tangible/vlu_encounter/"..key..".iff")
end
reward("harpoon_weapon","Pit Warden's Harpoon",object_weapon_melee_polearm_lance_vibrolance,
    {minDamage=6100,maxDamage=13700,armorPiercing=HEAVY})
ObjectTemplates:addTemplate(object_draft_schematic_weapon_lance_vibro:new{
    targetTemplate="object/tangible/vlu_encounter/harpoon_weapon.iff",
    customObjectName="Pit Warden's Harpoon",clientTemplateFileName="object/draft_schematic/weapon/shared_vlu_warden_harpoon.iff"
},"object/draft_schematic/weapon/vlu_warden_harpoon.iff")
reward("harpoon","Pit Warden's Harpoon Schematic",object_tangible_loot_quest_shared_lance_nightsister_schematic,
    {templateType=LOOTSCHEMATIC,objectMenuComponent="LootSchematicMenuComponent",attributeListComponent="LootSchematicAttributeListComponent",requiredSkill="crafting_weaponsmith_master",targetUseCount=1,targetDraftSchematic="object/draft_schematic/weapon/vlu_warden_harpoon.iff"})
local menu={objectMenuComponent="VluEncounterPrizeMenu"}
reward("lift","Warrens Cage Lift",object_tangible_loot_misc_cage_s01,menu)
reward("whistle","Huntmaster's Whistle",object_tangible_loot_tool_comlink_naboo_broken,menu)
reward("hide","Scarred Hide Pattern",object_tangible_wearables_robe_robe_s01,menu)
reward("crucible","Glowing Foundry Crucible",object_tangible_furniture_ep3_rewards_ritual_fire_pit)
reward("mantle","Frostmaw Tracking Mantle",object_tangible_wearables_robe_robe_s01,{skillMods={{"creature_knowledge",20},{"camouflage",15}}})
reward("comlink","Survey Expedition Wall Comlink",object_tangible_loot_tool_comlink_naboo_broken,menu)
reward("signet","Broken-Clan Signet",object_tangible_wearables_ring_ring_s01,menu)
reward("banner","Oathbreaker's Scorched Clan Banner",object_tangible_event_perk_banner_generic_s01)
reward("reliquary","Whispering Reliquary",object_tangible_loot_misc_holocron_splinters_sith_s01,menu)
for _,name in ipairs({"clan_hall","reliquary_tomb"}) do
    ObjectTemplates:addTemplate(object_building_yavin_shared_temple_exar_kun:new{
        publicStructure=1,lotSize=0,baseMaintenanceRate=0,childObjects={},skillMods={},
        customName=name=="clan_hall" and "Broken-Clan Hall" or "The Whispering Reliquary"
    },"object/building/general/vlu_encounter_"..name..".iff")
end
reward("beacon","Survey Echo Beacon",object_tangible_loot_tool_comlink_naboo_broken,menu)
for _,key in ipairs({"crane","yardcrane","drum","water","roof","lift","magnet","shell","light","log","roots","skeleton","skull"}) do
    local path="object/tangible/furniture/decorative/"
    local shared=path.."shared_vlu_frontier_"..key..".iff"
    local parent=SharedTangibleObjectTemplate:new{clientTemplateFileName=shared}
    ObjectTemplates:addClientTemplate(parent,shared)
    local template=parent:new{}
    ObjectTemplates:addTemplate(template,path.."vlu_frontier_"..key..".iff")
    _G["object_tangible_furniture_decorative_vlu_frontier_"..key]=template
end
for key,item in pairs(dofile("scripts/screenplays/vlu_frontier_prizes.lua")) do
    if item[2] and item[3]~="material" then
        local attributes=item[3] and menu or nil
        if key=="headset" then attributes={skillMods={{"steadyaim",15},{"ranged_defense",15}}} end
        reward(key,item[1],_G[item[2]],attributes)
    end
end
local draft="object/draft_schematic/item/shared_vlu_identity_scrambler.iff"
ObjectTemplates:addClientTemplate(object_draft_schematic_item_shared_item_survey_tool_mineral:new{clientTemplateFileName=draft},draft)
ObjectTemplates:addTemplate(object_draft_schematic_item_item_survey_tool_mineral:new{
    clientTemplateFileName=draft,customObjectName="Underworld Identity Scrambler",targetTemplate="object/tangible/vlu_encounter/scrambler.iff"
},"object/draft_schematic/item/vlu_identity_scrambler.iff")
reward("scrambler","Underworld Identity Scrambler",object_tangible_loot_tool_comlink_naboo_broken,menu)
reward("scramblerDraft","Underworld Identity Scrambler Schematic",object_tangible_loot_quest_shared_lance_nightsister_schematic,
    {templateType=LOOTSCHEMATIC,objectMenuComponent="LootSchematicMenuComponent",attributeListComponent="LootSchematicAttributeListComponent",targetUseCount=1,requiredSkill="crafting_artisan_novice",targetDraftSchematic="object/draft_schematic/item/vlu_identity_scrambler.iff"})

local frontierBuildings={freighter={"object/building/player/shared_yt1300_house.iff","Salvage Freighter"},
    auction={"object/building/player/shared_player_house_naboo_large_style_01.iff","Auction House of Names"}}
for key,data in pairs(frontierBuildings) do
    ObjectTemplates:addTemplate(SharedBuildingObjectTemplate:new{clientTemplateFileName=data[1],publicStructure=1,
        customName=data[2],childObjects={},baseMaintenanceRate=0,lotSize=0},"object/building/general/vlu_frontier_"..key..".iff")
end

local scenery={repair_cradle="Frozen AT-ST Repair Cradle",recoil_rail="Battery Recoil Rail",seal_chains="Sarcophagus Chains",banquet_table="Black Stone Banquet Table"}
for key,label in pairs({repair_cradle=scenery.repair_cradle,recoil_rail=scenery.recoil_rail,seal_chains=scenery.seal_chains,banquet_table=scenery.banquet_table,walker_head="Garrison Zero AT-ST Head",funerary_mask="Whispering Funerary Mask",battery_breech="Cycling Turbolaser Breech"}) do
    local path="object/tangible/vlu_bunker/"
    local shared=path.."shared_"..key..".iff"
    local parent=SharedTangibleObjectTemplate:new{clientTemplateFileName=shared}
    ObjectTemplates:addClientTemplate(parent,shared)
    ObjectTemplates:addTemplate(parent:new{customName=label,objectMenuComponent=scenery[key] and "TangibleObjectMenuComponent" or "VluBunkerTrophyMenu"},path..key..".iff")
end

-- Reuse the released Basilisk appearance with a creature's containment and AI.
local basilisk=SharedCreatureObjectTemplate:new{clientTemplateFileName="object/mobile/vehicle/shared_basilisk_war_droid.iff"}
ObjectTemplates:addTemplate(basilisk:new{gameObjectType=1024},"object/mobile/vlu_bunker_basilisk.iff")
