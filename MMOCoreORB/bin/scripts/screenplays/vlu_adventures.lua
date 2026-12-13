-- Single startup owner: the individual route controllers are registered inert.
includeFile("vlu_excavation.lua")
includeFile("vlu_underworld_strongholds.lua")
includeFile("vlu_adventure_travel.lua")
includeFile("vlu_great_hunts.lua")
includeFile("vlu_beast_contracts.lua")
includeFile("vlu_hoth_expeditions.lua")
includeFile("vlu_adventure_nemesis.lua")
includeFile("vlu_guild_expeditions.lua")
includeFile("vlu_contested_salvage.lua")
includeFile("vlu_adventure_interiors.lua")
includeFile("vlu_dungeons.lua")
includeFile("vlu_walker_boarding.lua")
includeFile("vlu_cantina_intelligence.lua")
includeFile("vlu_moving_convoys.lua")
includeFile("vlu_live_bounty_capture.lua")
includeFile("vlu_adventure_broker.lua")
includeFile("vlu_activity_journal.lua")
includeFile("vlu_journal_trail_sites.lua")
includeFile("vlu_adventure_progression.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local WA=dofile("scripts/screenplays/vlu_adventure_world_adapter.lua")
VluAdventures=ScreenPlay:new{screenplayName="VluAdventures"}
registerScreenPlay("VluAdventures",true)
local routes={"VluExcavation","VluGreatHunts","VluHothExpeditions","VluAdventureNemesis",
    "VluGuildExpeditions","VluContestedSalvage","VluWalkerBoarding","VluConvoyEscort","VluConvoyRaid","VluCantinaIntelligence","VluBoardingRaid","VluObsidianHeist","VluRuinsChallenge","VluShipmentFinale",
    "VluBeastExperiment","VluBeastRescue","VluBeastPack","VluBeastTrial"}
for _,definition in pairs(dofile("scripts/screenplays/vlu_dungeon_catalogue.lua")) do routes[#routes+1]=definition.handler end
-- Native collision/terrain admission chooses an outdoor field office near each
-- travel hub; no guessed floor height, occupied interior or player-city site.
local hubs={
    {planet="tatooine",x=3528,y=-4804},
    {planet="lok",x=-1900,y=-3000},
    {planet="mandalore",anchor=8565355,template="object/building/military/outpost_starport.iff",guard="VluMandaloreWorld"},
    {planet="chandrila",anchor=35791472,template="object/building/corellia/starport_corellia.iff",guard="VluChandrilaWorld"},
    {planet="hoth",anchor=6452775,template="object/building/military/outpost_starport.iff",guard="VluHothWorld"},
}
local function siteValid(zone,point)
    if type(point)~="table" or #point~=3 then return false end
    for _,n in ipairs(point) do
        if type(n)~="number" or n~=n or math.abs(n)>7900 then return false end
    end
    return not (point[1]==0 and point[2]==0 and point[3]==0) and
        getCityRegionAt(zone,point[1],point[3])==nil and getPlayerCitySpawnStatus(zone,point[1],point[3])==0
end
function VluAdventures:office(zone)
    local p=getSceneObject(readData("VluAdventures:office:"..zone))
    if p and SceneObject(p):getZoneName()==zone and SceneObject(p):getParentID()==0 and
        TangibleObject(p):getLuaStringData("vlu_adventure_broker")=="1" then return p end
end
function VluAdventures:spawnOffice(hub)
    if not isZoneEnabled(hub.planet) then return true end
    if self:office(hub.planet) then return true end
    if getPlayerCitySpawnStatus(hub.planet,0,0)<0 then return false end
    local x,y=hub.x,hub.y
    if hub.anchor then
        local guard=_G[hub.guard]
        local anchor=getSceneObject(hub.anchor)
        if not guard or not guard:isReady() or not anchor or SceneObject(anchor):getZoneName()~=hub.planet or
            SceneObject(anchor):getTemplateObjectPath()~=hub.template then return false end
        x,y=SceneObject(anchor):getWorldPositionX(),SceneObject(anchor):getWorldPositionY()
    end
    for attempt=1,4 do
        local point=getSpawnPoint(hub.planet,x,y,800,1600,false)
        if siteValid(hub.planet,point) then
            local office=spawnSceneObject(hub.planet,"object/tangible/furniture/all/frn_all_desk_map_table.iff",
                point[1],point[2],point[3],0,0)
            if not office then return false end
            SceneObject(office):setObjectMenuComponent("VluAdventureBrokerMenu")
            SceneObject(office):setCustomObjectName("Expedition Bureau Map Table")
            TangibleObject(office):setLuaStringData("vlu_adventure_broker","1")
            SceneObject(office):setContainerInheritPermissionsFromParent(false)
            for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
                SceneObject(office):clearContainerDefaultAllowPermission(permission)
                SceneObject(office):setContainerDefaultDenyPermission(permission)
            end
            writeData("VluAdventures:office:"..hub.planet,SceneObject(office):getObjectID())
            print("Vlu expeditions: field office ready on "..hub.planet.." at "..point[1]..","..point[3])
            return true
        end
    end
    return false
end
function VluAdventures:start()
    if type(readVluAdventureWorld)~="function" or type(commitVluAdventureWorld)~="function" or
        type(readVluAdventureGuild)~="function" then
        printLuaError("Vlu expeditions: paired native journal unavailable; startup disabled")
        return
    end
    VluJournalTrailSites:start()
    local ready=true
    for _,name in ipairs(routes) do
        local handler=_G[name]
        assert(handler,"Missing expedition controller: "..name)
        handler:start()
        if not getSceneObject(readData(handler:worldKey("controller"))) then ready=false end
    end
    if type(syncVluStronghold)=="function" and type(closeVluStronghold)=="function" and
        type(canEnrollVluStronghold)=="function" and
        type(readVluStrongholdPresence)=="function" and type(readVluUnderworldWorld)=="function" and
        type(commitVluUnderworldWorld)=="function" and type(POSTURECHANGED)=="number" then
        VluUnderworldStrongholds:start()
        if not getSceneObject(readData("VluUnderworldStrongholds:controller")) then ready=false end
    elseif readData("VluUnderworldStrongholds:missingNative")==0 then
        writeData("VluUnderworldStrongholds:missingNative",1)
        printLuaError("Vlu strongholds: paired combat and journal support unavailable; stronghold entry disabled")
    end
    if ready and readData("VluBeastContracts:startupLogged")==0 then
        writeData("VluBeastContracts:startupLogged",1)
        print("Vlu companion contracts: four controllers and durable rewards ready.")
    end
    if ready then
        for _,hub in ipairs(hubs) do if not self:spawnOffice(hub) then ready=false end end
    end
    if ready and readData("VluActivityJournal:startupLogged")==0 then
        writeData("VluActivityJournal:startupLogged",1)
        print("Vlu Activity Journal: twenty-three routes and five dungeon controllers ready.")
    end
    if not ready then
        local attempt=readData("VluAdventures:startAttempts")+1
        writeData("VluAdventures:startAttempts",attempt)
        local anchor=getSceneObject(readData("VluAdventureWilderness:controller"))
        if anchor and attempt<10 then createEvent(30000,self.screenplayName,"start",anchor,"")
        else printLuaError("Vlu expeditions: incomplete startup; inspect controller/field office diagnostics") end
    end
end
function VluAdventures:navigate(p)
    if not p or not SceneObject(p):isPlayerCreature() then return end
    local ghost=CreatureObject(p):getPlayerObject()
    if not ghost or not PlayerObject(ghost):isOnline() then return end
    local count=0
    for _,hub in ipairs(hubs) do
        local office=self:office(hub.planet)
        if office then
            local key="office_waypoint_"..hub.planet
            local old=tonumber(readScreenPlayData(p,"VluAdventureNavigation",key))
            if old and old>0 then PlayerObject(ghost):removeWaypoint(old,true) end
            local waypoint=PlayerObject(ghost):addWaypoint(hub.planet,"Expedition Bureau",
                "Start expeditions, view collections and claim expedition rewards here.",
                SceneObject(office):getWorldPositionX(),SceneObject(office):getWorldPositionY(),WAYPOINTGREEN,false,true,0,0)
            if waypoint and waypoint>0 then
                writeScreenPlayData(p,"VluAdventureNavigation",key,string.format("%d",waypoint));count=count+1
            end
        end
    end
    if count>0 and readScreenPlayData(p,"VluAdventureNavigation","introduced")~="1" then
        CreatureObject(p):sendSystemMessage("Expedition Bureau locations are now in your datapad. Visit one for archaeological expeditions, faction operations, Great Hunts, Hoth rescues and collection rewards.")
        writeScreenPlayData(p,"VluAdventureNavigation","introduced","1")
    end
end
function VluAdventures:onLogin(p)
    if not p or not SceneObject(p):isPlayerCreature() then return end
    VluAdventureTravel:onLogin(p)
    -- Claims belong to the frozen participant, not their current guild/group.
    -- A failed checkpoint retains the earned claim for broker recovery.
    local world=WA.load(WA.native(p),C)
    local owner=string.format("%d",SceneObject(p):getObjectID())
    if world and world.claims[owner] then WA.claim(WA.native(p),C,owner) end
    VluAdventureProgression:reconcile(p)
    VluAdventureNemesis:arm(p)
    createEvent(5000,self.screenplayName,"navigate",p,"")
end
