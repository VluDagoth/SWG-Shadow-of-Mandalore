-- Narrow mission-only derivatives of active stock client identities.
-- No deed, player ownership, storage, city/guild registration, buffs or signs.
local guildhall = object_building_player_shared_player_guildhall_generic_style_01:new {
    gameObjectType = 512,
    zoneComponent = "StructureZoneComponent",
    childObjects = {}, skillMods = {}, shopSigns = {},
    baseMaintenanceRate = 0, lotSize = 0,
}
ObjectTemplates:addTemplate(guildhall, "object/building/player/force_ascendant_mission_guildhall.iff")

local cantina = object_building_player_city_shared_cantina_tatooine:new {
    gameObjectType = 512,
    zoneComponent = "StructureZoneComponent",
    childObjects = {}, skillMods = {}, shopSigns = {},
    baseMaintenanceRate = 0, lotSize = 0,
}
ObjectTemplates:addTemplate(cantina, "object/building/player/force_ascendant_mission_cantina.iff")

local research = object_building_general_shared_bunker_research_facility_01:new {
    gameObjectType = 512,
    zoneComponent = "StructureZoneComponent",
    childObjects = {}, skillMods = {},
}
ObjectTemplates:addTemplate(research, "object/building/general/force_ascendant_mission_research.iff")

-- Vlu does not load the four dormant player-house shared definitions. Register
-- only the required client identities and isolated NPC mission derivatives.
-- Do not enable the dormant player-house/deed catalogue or placement policy.
for _, name in ipairs({"yt1300", "atat", "jabbas", "sandcrawler"}) do
    local clientPath = "object/building/player/shared_" .. name .. "_house.iff"
    local shared = SharedBuildingObjectTemplate:new { clientTemplateFileName = clientPath }
    ObjectTemplates:addClientTemplate(shared, clientPath)
    local mission = shared:new {
        gameObjectType = 512, zoneComponent = "StructureZoneComponent",
        childObjects = {}, skillMods = {}, shopSigns = {}, allowedZones = {},
        baseMaintenanceRate = 0, lotSize = 0, publicStructure = 1,
    }
    ObjectTemplates:addTemplate(mission, "object/building/player/force_ascendant_mission_" .. name .. ".iff")
end
