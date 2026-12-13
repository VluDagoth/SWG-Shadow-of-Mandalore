-- Portable journal entry. Menu callbacks reuse the Bureau's server-owned,
-- expiring one-use choices. Fixed dungeon-entry requests go through each
-- controller's normal admission checks; browsing never grants progress/rewards.
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local D=dofile("scripts/screenplays/vlu_dungeon_catalogue.lua")
local Directory=dofile("scripts/screenplays/vlu_activity_directory.lua")
local trails=dofile("scripts/screenplays/vlu_journal_trails.lua")
local template="object/tangible/loot/misc/vlu_activity_journal.iff"
local handlers={convoy_escort="VluConvoyEscort",convoy_raid="VluConvoyRaid",cantina_hunt="VluCantinaIntelligence",walker_boarding="VluWalkerBoarding",excavation="VluExcavation",hunt="VluGreatHunts",hoth="VluHothExpeditions",
    nemesis="VluAdventureNemesis",guild="VluGuildExpeditions",salvage="VluContestedSalvage",
    boarding="VluBoardingRaid",heist="VluObsidianHeist",challenge="VluRuinsChallenge",finale="VluShipmentFinale",
    beast_experiment="VluBeastExperiment",beast_rescue="VluBeastRescue",beast_pack="VluBeastPack",beast_trial="VluBeastTrial"}
for key,definition in pairs(D) do handlers[key]=definition.handler end
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
VluActivityJournal=VluAdventureBroker:new{screenplayName="VluActivityJournal"}
registerScreenPlay("VluActivityJournal",false)
function VluActivityJournal:ready(p,obj)
    if not p or not obj or not SceneObject(p):isPlayerCreature() or
        SceneObject(obj):getTemplateObjectPath()~=template then return false end
    local inventory=SceneObject(p):getSlottedObject("inventory")
    local ghost=CreatureObject(p):getPlayerObject()
    return inventory and SceneObject(obj):getParentID()==SceneObject(inventory):getObjectID()
        and ghost and PlayerObject(ghost):isOnline() and not CreatureObject(p):isDead()
        and (not CreatureObject(p):isIncapacitated() or (type(vluBountyCustody)=="function" and vluBountyCustody("status",p,nil)=="captive"))
end
function VluActivityJournal:show(p,obj)
    if self:ready(p,obj) then VluAdventureBroker.action(self,p,id(obj)..":journal_1") end
end
function VluActivityJournal:action(p,args)
    local hostId,action=args:match("^(%d+):([%w_]+)$")
    local obj=hostId and getSceneObject(hostId)
    if not action or not self:ready(p,obj) then return end
    if action=="home" then self:show(p,obj)
    elseif action=="directory" then
        local choices={}
        for _,row in ipairs(Directory.rows) do choices[#choices+1]={label=row.name,action="guide_"..row.id} end
        choices[#choices+1]={label="Expeditions and private dungeons",action="journal_1"}
        self:menu(p,obj,"Galactic Activity Directory","Faction campaigns, public dungeons and exploration. Select an entry for requirements and supported progress.",choices)
    elseif action:match("^guide_[a-z_]+$") then
        local key=action:sub(7);local text=Directory.detail(p,key)
        if text then
            local choices={{label="Return",action="directory"}}
            local site=trails[key]
            text=VluJournalTrailSites:description(p,key).."\n\n"..text
            table.insert(choices,1,{label=key=="dead_air" and "Track the Kestrel rescue" or "Mark "..site.name,action="locate_"..key})
            if key=="defectors" then
                table.insert(choices,2,{label="Mark active defector operations",action="defector_find"})
            end
            self:menu(p,obj,"Galactic Activity Directory",text,choices)
        end
    elseif action:match("^locate_[a-z_]+$") then
        local key=action:sub(8)
        if Directory.get(key) then VluJournalTrailSites:track(p,key) end
    elseif action=="cantina_gather" then
        VluCantinaIntelligence:gather(p)
    elseif action=="bounty_capture" then
        if VluLiveBountyCapture then VluLiveBountyCapture:request(p) end
    elseif action=="bounty_escape" then
        if VluLiveBountyCapture then VluLiveBountyCapture:escape(p) end
    elseif action=="defector_find" or action:match("^journal_%d+$") or action:match("^activity_[a-z_]+$") then
        VluAdventureBroker.action(self,p,args)
    elseif action:match("^track_[a-z_]+$") then
        self:track(p,action:sub(7))
    end
end
function VluActivityJournal:controller(route)
    return _G[handlers[route] or ""]
end
function VluActivityJournal:track(p,route)
    if not C.routes[route] then return end
    local backend=A.native(p);local journal=backend and A.load(backend,id(p),C)
    if not journal then self:message(p,"Your activity record could not be verified.");return end
    local destination
    if journal.active and journal.active.route==route then
        local controller=self:controller(route)
        local state=controller and controller:load()
        for owner,run in pairs(state and state.runs or {}) do
            if run.generation==journal.active.generation and
                (owner==id(p) or (run.members and run.members[id(p)])) and not run.closing then
                destination=getSceneObject(run.console)
                if run.convoy and run.convoy.phase=="moving" then
                    for n=1,4 do
                        local slot=tostring(n)
                        local courier=run.convoy.cargo[slot]=="aboard" and getSceneObject(run.couriers[slot])
                        if courier and not CreatureObject(courier):isDead() then destination=courier;break end
                    end
                end
                break
            end
        end
        if not destination then self:message(p,"The objective is unavailable. Use expedition recovery at a Bureau.");return end
        if SceneObject(destination):getParentID()~=0 then
            local name=SceneObject(destination):getDisplayedName()
            local cell=getSceneObject(SceneObject(destination):getParentID())
            local building=cell and getSceneObject(SceneObject(cell):getParentID())
            if building and SceneObject(building):getParentID()==0 then
                self:placeWaypoint(p,building,C.routes[route].name,"Find "..name.." inside.")
            end
            self:message(p,"Inside this operation, find "..name.." in the objective room.")
            return
        end
        self:placeWaypoint(p,destination,C.routes[route].name,SceneObject(destination):getDisplayedName())
    else
        VluJournalTrailSites:track(p,route)
    end
end
function VluActivityJournal:placeWaypoint(p,destination,name,description)
    local scene=SceneObject(destination)
    self:markPosition(p,scene:getZoneName(),scene:getWorldPositionX(),scene:getWorldPositionY(),name,description)
end
function VluActivityJournal:markPosition(p,planet,x,y,name,description)
    local ghost=CreatureObject(p):getPlayerObject()
    if not ghost then return end
    local waypoint=PlayerObject(ghost):addWaypoint(planet,name,description,x,y,WAYPOINTGREEN,true,true,0,0)
    if not waypoint or waypoint==0 then self:message(p,"The waypoint could not be added. Check your datapad capacity.");return end
    local old=readScreenPlayData(p,self.screenplayName,"waypoint")
    writeScreenPlayData(p,self.screenplayName,"waypoint",string.format("%d",waypoint))
    if old and tonumber(old) and tonumber(old)~=waypoint then PlayerObject(ghost):removeWaypoint(tonumber(old),true) end
    self:message(p,"Activity waypoint added to your datapad.")
end
VluActivityJournalMenu={}
function VluActivityJournalMenu:fillObjectMenuResponse(obj,response,p)
    if VluActivityJournal:ready(p,obj) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,"Galactic Activity Journal")
        LuaObjectMenuResponse(response):addRadialMenuItem(21,3,"Locate the rescue frequency")
    end
end
function VluActivityJournalMenu:handleObjectMenuSelect(obj,p,selection)
    if selection==21 and VluActivityJournal:ready(p,obj) then VluJournalTrailSites:track(p,"dead_air") end
    if selection==20 and VluActivityJournal:ready(p,obj) then VluActivityJournal:show(p,obj) end
    return 0
end
