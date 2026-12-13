local sites=dofile("scripts/screenplays/vlu_journal_trails.lua")
local catalogue=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local directory=dofile("scripts/screenplays/vlu_activity_directory.lua")
local dungeons=dofile("scripts/screenplays/vlu_dungeon_catalogue.lua")
local dungeonRelease=dofile("scripts/screenplays/vlu_dungeon_release.lua")
local roles={"first","second","dressing"}
local function slot(key,role) return "VluJournalTrails:"..key..":"..role end

VluJournalTrailSites=VluAdventureBroker:new{screenplayName="VluJournalTrailSites"}
registerScreenPlay("VluJournalTrailSites",false)

function VluJournalTrailSites:object(key,role)
    local s=sites[key]
    if not s or not s[role] then return end
    local obj=getSceneObject(readData(slot(key,role)))
    if obj and SceneObject(obj):getZoneName()==s.planet and SceneObject(obj):getParentID()==0 and
        SceneObject(obj):getTemplateObjectPath()==s[role].template and
        TangibleObject(obj):getLuaStringData("journalTrail")==key and
        TangibleObject(obj):getLuaStringData("journalRole")==role then return obj end
end

local function ground(zone,x,y)
    if getCityRegionAt(zone,x,y) or getPlayerCitySpawnStatus(zone,x,y)~=0 then return end
    return getVluMansionSpawnPoint(zone,x,y,0,0)
end

-- Survey the complete site before placing anything. Try the same pitches in
-- the same order across boots so saved waypoints normally remain accurate.
local function pitch(s)
    for _,radius in ipairs({0,80,180,340,520,760}) do
        for bearing=0,(radius==0 and 0 or 7) do
            local angle=bearing*math.pi/4
            local x=s.x+radius*math.cos(angle)
            local y=s.y+radius*math.sin(angle)
            local a=ground(s.planet,x,y)
            if a then
                for turn=0,3 do
                    local heading=angle+turn*math.pi/2
                    local dx,dy=math.cos(heading),math.sin(heading)
                    local b=ground(s.planet,x+42*dx,y+42*dy)
                    local c=b and ground(s.planet,x+42*dx-5*dy,y+42*dy+5*dx)
                    if c and math.abs(a[2]-b[2])<11 and math.abs(b[2]-c[2])<2 then
                        return {first=a,second=b,dressing=c}
                    end
                end
            end
        end
    end
end
function VluJournalTrailSites:place(key)
    local s=sites[key]
    if self:object(key,"first") and self:object(key,"second") and self:object(key,"dressing") then return true end
    for _,role in ipairs(roles) do
        local old=self:object(key,role)
        if old then SceneObject(old):destroyObjectFromWorld() end
        deleteData(slot(key,role))
    end
    if getPlayerCitySpawnStatus(s.planet,0,0)<0 then return false end
    local points=pitch(s)
    if not points then return false end
    local placed={}
    for _,role in ipairs(roles) do
        local def,at=s[role],points[role]
        local obj=spawnSceneObject(s.planet,def.template,at[1],at[2],at[3],0,0)
        if not obj then
            for _,previous in pairs(placed) do SceneObject(previous):destroyObjectFromWorld() end
            return false
        end
        placed[role]=obj
        SceneObject(obj):setCustomObjectName(def.name)
        SceneObject(obj):setContainerInheritPermissionsFromParent(false)
        for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
            SceneObject(obj):clearContainerDefaultAllowPermission(permission)
            SceneObject(obj):setContainerDefaultDenyPermission(permission)
        end
        TangibleObject(obj):setPvpStatusBitmask(0)
        TangibleObject(obj):setLuaStringData("journalTrail",key)
        TangibleObject(obj):setLuaStringData("journalRole",role)
        if def.verb then SceneObject(obj):setObjectMenuComponent("VluJournalTrailMenu") end
    end
    for role,obj in pairs(placed) do writeData(slot(key,role),SceneObject(obj):getObjectID()) end
    return true
end
function VluJournalTrailSites:start()
    if readData("VluJournalTrails:surveyStarted")==1 then return end
    writeData("VluJournalTrails:surveyStarted",1)
    createEvent(5000,self.screenplayName,"survey",nil,"")
end
function VluJournalTrailSites:survey()
    local missing={}
    for key,s in pairs(sites) do
        if isZoneEnabled(s.planet) and not self:place(key) then missing[#missing+1]=key end
    end
    if #missing>0 then
        table.sort(missing)
        print("Journal field sites awaiting placement: "..table.concat(missing,", "))
        createEvent(30000,self.screenplayName,"survey",nil,"")
    end
end
local function markRescue(p,stage)
    local role=({[0]="dispatch",[2]="hatch",[3]="aerial",[4]="trauma",[5]="home"})[stage]
    if stage==1 then role=ParkRewards.get(p,"bearing1")=="" and "bearing1" or "bearing2" end
    if stage==5 then
        local id=ParkRewards.get(p,"patient")
        local patient=id~="" and getSceneObject(id)
        if not patient or ParkRewards.tag(patient,"rescuer")~=ParkRewards.id(p) then role="trauma" end
    end
    if stage==6 then VluJournalTrailSites:message(p,"The Kestrel surveyor is home.");return end
    local obj=role and ParkRewards.object(role)
    if obj then VluActivityJournal:placeWaypoint(p,obj,SceneObject(obj):getDisplayedName(),"Kestrel rescue")
    else VluJournalTrailSites:message(p,"The Kestrel rescue signal is unavailable.") end
end

function VluJournalTrailSites:description(p,key)
    local s=sites[key]
    local planet=directory.planetNames[s.planet] or s.planet
    local found=readScreenPlayData(p,self.screenplayName,key)=="found"
    if key=="dead_air" and (tonumber(ParkRewards.get(p,"rescue")) or 0)>0 then
        return "Your Journal can mark the next step of the Kestrel rescue on "..planet.."."
    end
    return s.name.." on "..planet..". Look for "..(found and s.second.name or s.first.name).."."
end
function VluJournalTrailSites:track(p,key)
    local s=sites[key]; if not s then return end
    if key=="dead_air" then
        local stage=tonumber(ParkRewards.get(p,"rescue")) or 0
        if stage>0 then return markRescue(p,stage) end
    end
    local role=readScreenPlayData(p,self.screenplayName,key)=="found" and "second" or "first"
    local obj=self:object(key,role)
    if not obj then self:message(p,s.name.." is currently unavailable on "..s.planet..".");return end
    VluActivityJournal:placeWaypoint(p,obj,s.name.." — "..s[role].name,s[role].verb)
end
function VluJournalTrailSites:identify(p,obj)
    if not obj or not p or not SceneObject(p):isPlayerCreature() then return end
    local key=TangibleObject(obj):getLuaStringData("journalTrail")
    local role=TangibleObject(obj):getLuaStringData("journalRole")
    if (role~="first" and role~="second") or self:object(key,role)~=obj then return end
    if SceneObject(p):getParentID()~=0 or SceneObject(p):getZoneName()~=sites[key].planet or
        not SceneObject(p):isInRangeWithObject(obj,8) then return end
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost and PlayerObject(ghost):isOnline() and not CreatureObject(p):isDead() and
        not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isInCombat() then return key,role end
end
function VluJournalTrailSites:ready(p,obj)
    local key,role=self:identify(p,obj)
    return role=="second" and readScreenPlayData(p,self.screenplayName,key)=="found"
end
function VluJournalTrailSites:inspect(p,obj)
    local key,role=self:identify(p,obj)
    if not key then return end
    local s=sites[key]
    if role=="first" then
        self:message(p,s.clue)
        writeScreenPlayData(p,self.screenplayName,key,"found")
        self:track(p,key)
    elseif not self:ready(p,obj) then
        self:message(p,"Start with the "..s.first.name.." at "..s.name..".")
        self:track(p,key)
    else
        local choices={{label=s.second.verb,action="follow"}}
        if key=="bounty_hunting" then choices[#choices+1]={label="Review Hunter’s Guild field warrants",action="warrants"} end
        if key=="defectors" then choices[#choices+1]={label="Mark active extractions",action="find"} end
        local note=s.clue
        if key=="salvage" then note=note.." This is an overt PvP operation. Review the terms before accepting." end
        if key=="defectors" or key=="strongholds" then note=note.." Enrollment for local PvP takes place at the rally standard." end
        self:menu(p,obj,s.name,note,choices)
    end
end
function VluJournalTrailSites:action(p,args)
    local host,action=args:match("^(%d+):([%w_]+)$")
    local obj=host and getSceneObject(host)
    if not self:ready(p,obj) then return end
    local key=TangibleObject(obj):getLuaStringData("journalTrail")
    if action=="home" then self:inspect(p,obj);return end
    if action=="salvage_accept" and key=="salvage" then return VluAdventureBroker.action(self,p,args) end
    if action=="warrants" and key=="bounty_hunting" then
        if not VluHunterGuild:ready(p) then self:message(p,"These field warrants require Hunter’s Guild training.");return end
        return VluHunterContracts:showMenu(p)
    end
    if action=="find" and key=="defectors" then return VluUnderworldStrongholds:markDefectors(p) end
    if action~="follow" then return end
    if catalogue.routes[key] then
        if key:match("^beast_") then
            if not VluBeastContracts:ready(p) then
                self:message(p,"A Master Creature Handler and a living selected companion in command range are required.");return
            end
            local handler=VluActivityJournal:controller(key)
            if not handler:queue("request",p) then self:message(p,"The companion contract is unavailable.") end
            return
        end
        if dungeons[key] and not dungeonRelease.admissions then self:message(p,"Dungeon admission is temporarily closed.");return end
        local request=dungeons[key] and "begin_"..key or (key=="excavation" and "survey" or key)
        return VluAdventureBroker.action(self,p,host..":"..request)
    end
    if key=="strongholds" or key=="defectors" then
        if not (VluFactionMembership:isMember(p,"black_sun") or VluFactionMembership:isMember(p,"death_watch")) then
            self:message(p,"A Black Sun or Death Watch contact must vouch for you first.");return
        end
        if not VluUnderworldStrongholds:queue(key=="defectors" and "defector" or "request",p,nil,"") then
            self:message(p,"No rally can be requested at present.")
        end
    elseif key=="dead_air" then markRescue(p,tonumber(ParkRewards.get(p,"rescue")) or 0)
    elseif key=="gcw" then VluGcwCampaign:waypoints(p)
    elseif key=="exploration" then
        VluActivityJournal:markPosition(p,"corellia",1387,3749,"Agrilat Swamp","Walk the survey to the meeting of the channels.")
    else
        local destination=directory.destination(key,p)
        if destination then VluActivityJournal:placeWaypoint(p,destination,directory.get(key).name,sites[key].second.verb)
        else self:message(p,"The destination could not be confirmed. Check back at "..sites[key].second.name..".") end
    end
end
VluJournalTrailMenu={}
function VluJournalTrailMenu:fillObjectMenuResponse(obj,menu,p)
    local key,role=VluJournalTrailSites:identify(p,obj)
    if key then LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,sites[key][role].verb) end
end
function VluJournalTrailMenu:handleObjectMenuSelect(obj,p,n)
    if n==20 then VluJournalTrailSites:inspect(p,obj) end
    return 0
end
