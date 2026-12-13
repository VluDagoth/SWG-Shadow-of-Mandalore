-- Deliberately not included in screenplays.lua until paired native, world and
-- asset validation is complete. No public command or vendor grants this yet.
local Catalogue=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local Fields=dofile("scripts/screenplays/vlu_journal_field_objects.lua")
local Adapter=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local Notoriety=dofile("scripts/screenplays/vlu_living_notoriety.lua")
local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
VluExcavation=ScreenPlay:new{screenplayName="VluExcavation",routeId="excavation",
    label="Excavation",fieldMenu="VluExcavationMenu"}
registerScreenPlay("VluExcavation",false)
local planets={tatooine=true,lok=true,mandalore=true,chandrila=true,hoth=true}
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function finite(n) return type(n)=="number" and n==n and math.abs(n)<math.huge end
local function key(self,p) return self.screenplayName..":"..id(p) end
function VluExcavation:worldKey(suffix) return self.screenplayName..":"..suffix end
function VluExcavation:route() return Catalogue.routes[self.routeId] end
function VluExcavation:decorateEnemy() end
function VluExcavation:enemyTemplate() return "vlu_excavation_raider" end
function VluExcavation:enemyCount(r) return self:route().stages[r.stage].kills or 0 end
function VluExcavation:admitPlanet(zone) return planets[zone]==true end
function VluExcavation:canUse() return true end
function VluExcavation:channelSeconds(r) return self:route().stages[r.stage].seconds end
function VluExcavation:pulse() return true end
function VluExcavation:findSite(p,zone)
    return getSpawnPoint(zone,SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY(),200,400,false)
end
function VluExcavation:startContext(p,generation,journal)
    return {now=os.time(),generation=generation,roster={[id(p)]=true},guild=""}
end
function VluExcavation:advance(owner,r,evidence)
    local p=getSceneObject(owner);local backend=p and Adapter.native(p)
    if not backend then return nil end
    local committed=Adapter.transition(backend,owner,Catalogue,"progress",evidence)
    if committed and not committed.active and Notoriety.isRaid(self.routeId) then
        local profile=Notoriety.profile(committed)
        if VluAdventureNemesis then VluAdventureNemesis:arm(p) end
        self:message(p,"Recovery networks recorded this raid. "..profile.name.." now leads the response at threat tier "..
            profile.tier.." of 10. Review An Unfinished Rivalry in your Galactic Activity Journal or at an Expedition Bureau.")
    end
    return committed
end
function VluExcavation:siteAvailable(zone,x,y,ignoreOwner)
    local count=0
    -- Independent-faction arenas share the wilderness encounter budget and
    -- exclusion radius, even when this caller is a different adventure route.
    if VluUnderworldStrongholds and getSceneObject(readData("VluUnderworldStrongholds:controller")) then
        local state=VluUnderworldStrongholds:load();if not state then return false end
        for anchor in pairs(state.events) do
            count=count+1
            local object=getSceneObject(anchor)
            if object and SceneObject(object):getZoneName()==zone and
                (SceneObject(object):getWorldPositionX()-x)^2+(SceneObject(object):getWorldPositionY()-y)^2<160000 then return false end
        end
    end
    for _,name in ipairs({"VluExcavation","VluGreatHunts","VluHothExpeditions","VluAdventureNemesis","VluGuildExpeditions","VluContestedSalvage",
        "VluConvoyEscort","VluConvoyRaid","VluCantinaIntelligence","VluWalkerBoarding","VluBoardingRaid","VluObsidianHeist","VluRuinsChallenge","VluShipmentFinale",
        "VluBeastExperiment","VluBeastRescue","VluBeastPack","VluBeastTrial",
        "VluPrisonShip","VluSiegeFoundry","VluTreasuryVault","VluSubglacialStation","VluSlaverCitadel"}) do
        local handler=_G[name]
        if handler and getSceneObject(readData(name..":controller")) then
            local state=handler:load();if not state then return false end
            for owner,r in pairs(state.runs) do
                if name~=self.screenplayName or owner~=ignoreOwner then
                    count=count+1
                    local obj=getSceneObject(r.console)
                    if obj and r.planet==zone and (SceneObject(obj):getWorldPositionX()-x)^2+
                        (SceneObject(obj):getWorldPositionY()-y)^2<62500 then return false end
                end
            end
        end
    end
    return count<16
end
function VluExcavation:message(p,text)
    if p then CreatureObject(p):sendSystemMessage(self.label..": "..text) end
end
function VluExcavation:ready(p)
    if not p or not SceneObject(p):isPlayerCreature() or SceneObject(p):getParentID()~=0 then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost~=nil and PlayerObject(ghost):isOnline() and not CreatureObject(p):isDead()
        and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isRidingMount()
end
function VluExcavation:near(p,object,radius)
    return self:ready(p) and object~=nil and SceneObject(p):getZoneName()==SceneObject(object):getZoneName()
        and SceneObject(object):getParentID()==0 and SceneObject(p):isInRangeWithObject(object,radius)
end
function VluExcavation:start()
    if getSceneObject(readData(self:worldKey("controller"))) then return end
    -- All route callbacks use one lock anchor, so two route types cannot race
    -- past the shared capacity/spacing check in separate Lua contexts.
    local controller=getSceneObject(readData("VluAdventureWilderness:controller"))
    if not controller then
        controller=spawnActiveArea("tatooine","object/active_area.iff",0,0,0,1,0)
        if controller then writeData("VluAdventureWilderness:controller",SceneObject(controller):getObjectID()) end
    end
    if not controller then return end
    writeData(self:worldKey("controller"),SceneObject(controller):getObjectID())
    writeStringSharedMemory(self:worldKey("world"),assert(Codec.encode({runs={}})))
    createEvent(2000,self.screenplayName,"tick",controller,"")
    print(self.screenplayName..": ready")
end
function VluExcavation:load()
    local state=Codec.decode(readStringSharedMemory(self:worldKey("world")) or "")
    if type(state)~="table" or type(state.runs)~="table" then return nil end
    local count=0
    for owner,r in pairs(state.runs) do
        count=count+1
        if count>16 or type(owner)~="string" or not owner:match("^[1-9]%d*$")
            or type(r)~="table" or type(r.mobs)~="table" or type(r.generation)~="string"
            or not self:admitPlanet(r.planet) or type(r.console)~="string" or not r.console:match("^%d+$")
            or type(r.stage)~="number" or r.stage<1 or r.stage>#self:route().stages or r.stage~=math.floor(r.stage)
            or not finite(r.channel) or not finite(r.deadline) or not finite(r.kills)
            or not finite(r.run) or type(r.closing)~="boolean" then return nil end
    end
    return state
end
function VluExcavation:save(state)
    local raw=Codec.encode(state);if not raw or #raw>65536 then return false end
    writeStringSharedMemory(self:worldKey("world"),raw);return true
end
function VluExcavation:queue(method,p,object)
    local controller=getSceneObject(readData(self:worldKey("controller")))
    if controller and p and ({request=true,use=true,cancel=true})[method] then
        createEvent(1,self.screenplayName,method,controller,id(p)..":"..(object and id(object) or "0"))
        return true
    end
    return false
end
function VluExcavation:request(controller,args)
    local owner=args:match("^(%d+):0$");local p=owner and getSceneObject(owner)
    if not self:ready(p) or CreatureObject(p):isInCombat() then return end
    local zone=SceneObject(p):getZoneName()
    if not self:admitPlanet(zone) then self:message(p,"This expedition is not available on this planet.");return end
    local state=self:load();if not state or state.runs[owner] then return end
    local count=0;for _ in pairs(state.runs) do count=count+1 end
    if count>=16 then self:message(p,"All expedition teams are deployed. Try again later.");return end
    local backend=Adapter.native(p);local journal=backend and Adapter.load(backend,owner,Catalogue)
    if not journal then self:message(p,"Your expedition record could not be read. Nothing was changed.");return end
    if journal.active then
        -- A restart removes ephemeral encounters, never earned collections or
        -- pending items. Abort only our route, not another adventure's record.
        if journal.active.route==self.routeId then
            local recovered=Adapter.transition(backend,owner,Catalogue,"abandon",journal.active.id,os.time())
            self:message(p,recovered and "The previous expedition is no longer active. Earned rewards remain; try again after two minutes."
                or "Your previous expedition record is busy. Try again; no rewards were changed.")
        else self:message(p,"Finish your current adventure first.") end
        return
    end
    local point=self:findSite(p,zone)
    if type(point)~="table" or #point~=3 or not finite(point[1]) or not finite(point[2]) or not finite(point[3])
        or (point[1]==0 and point[2]==0 and point[3]==0) or math.abs(point[1])>8000 or math.abs(point[3])>8000
        or getCityRegionAt(zone,point[1],point[3])~=nil or getPlayerCitySpawnStatus(zone,point[1],point[3])~=0 then
        self:message(p,"No safe wilderness dig site was found here.");return
    end
    if not self:siteAvailable(zone,point[1],point[3]) then
        self:message(p,"Another expedition occupies this area, or all teams are deployed.");return
    end
    local generation=id(controller)..":"..owner..":"..(journal.sequence+1)
    local context=self:startContext(p,generation,journal)
    if not context then return end
    local committed=Adapter.transition(backend,owner,Catalogue,"start",self.routeId,context)
    if not committed then self:message(p,"Survey is unavailable or your expedition cooldown is active.");return end
    local r={planet=zone,generation=generation,run=committed.active.id,stage=1,
        deadline=committed.active.deadline,complication=committed.active.complication,console="0",mobs={},kills=0,channel=0,closing=false}
    state.runs[owner]=r;assert(self:save(state))
    local console=self:spawnObjective(owner,r,point[1],point[2],point[3],0)
    if not console then r.closing=true;self:save(state);return end
    r.console=id(console)
    self:save(state)
    self:markObjective(owner,r,console,Fields[self.routeId][1].name)
    if not self:stageEntered(owner,r) then r.closing=true end
    self:save(state)
    local target=not r.closing and getSceneObject(r.console)
    if target and SceneObject(target):getParentID()==0 then
        self:message(p,"At the expedition site, look for "..SceneObject(target):getDisplayedName()..".")
    end
end
function VluExcavation:bindObjective(object,owner,r)
    local stage=self:route().stages[r.stage]
    SceneObject(object):setObjectMenuComponent(self.fieldMenu)
    TangibleObject(object):setLuaStringData("vlu_excavation_owner",owner)
    TangibleObject(object):setLuaStringData("vlu_excavation_generation",r.generation)
    TangibleObject(object):setLuaStringData("vlu_adventure_controller",self.screenplayName)
    local name=Fields[self.routeId][r.stage].name
    local action=stage.kills and ("Secure "..name) or stage.name
    if self.routeId=="salvage" and r.stage==3 then action="Report to the salvage engineer" end
    TangibleObject(object):setLuaStringData("vlu_field_action",action)
    TangibleObject(object):setLuaStringData("vlu_field_stage",tostring(r.stage))
end

function VluExcavation:spawnObjective(owner,r,x,z,y,cell)
    local field=Fields[self.routeId][r.stage]
    local object=spawnSceneObject(r.planet,field.template,x,z,y,cell,0)
    if not object then return nil end
    self:bindObjective(object,owner,r)
    SceneObject(object):setCustomObjectName(field.name)
    SceneObject(object):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(object):clearContainerDefaultAllowPermission(permission)
        SceneObject(object):setContainerDefaultDenyPermission(permission)
    end
    return object
end

-- The cleanup set also owns any newly spawned replacement until the old prop
-- is retired. Escort actors remain in that set after their radial is removed.
function VluExcavation:replaceObjective(r,old,target)
    local targetId=id(target)
    r.mobs[targetId]=true
    if SceneObject(old):isCreatureObject() then
        TangibleObject(old):setLuaStringData("vlu_excavation_owner","")
    else
        SceneObject(old):destroyObjectFromWorld()
        if SceneObject(old):getZoneName()~="" then return false end
    end
    r.console=targetId
    if not SceneObject(target):isCreatureObject() then r.mobs[targetId]=nil end
    return true
end

function VluExcavation:markObjective(owner,r,target,name)
    local player=getSceneObject(owner)
    local ghost=player and CreatureObject(player):getPlayerObject()
    if not ghost then return false end
    local wp=PlayerObject(ghost):addWaypoint(r.planet,name,self:route().stages[r.stage].name,
        SceneObject(target):getWorldPositionX(),SceneObject(target):getWorldPositionY(),WAYPOINTGREEN,true,true,0,0)
    if not wp or wp==0 then return false end
    local previous=tonumber(readScreenPlayData(player,self.screenplayName,"waypoint"))
    writeScreenPlayData(player,self.screenplayName,"waypoint",string.format("%d",wp))
    if previous and previous>0 and previous~=wp then PlayerObject(ghost):removeWaypoint(previous,true) end
    return true
end

function VluExcavation:updateObjective(owner,r)
    local old=getSceneObject(r.console)
    if not old or TangibleObject(old):getLuaStringData("vlu_excavation_generation")~=r.generation then return false end
    local field=Fields[self.routeId][r.stage]
    local actorId=field.actor and r[field.actor]
    if field.actor and not actorId then return false end
    if actorId==r.console or (not actorId and TangibleObject(old):getLuaStringData("vlu_field_stage")==tostring(r.stage)) then
        if actorId then self:bindObjective(old,owner,r) end
        return true
    end
    local target
    if actorId then
        target=getSceneObject(actorId)
        if not target or TangibleObject(target):getLuaStringData("vlu_excavation_generation")~=r.generation then return false end
        self:bindObjective(target,owner,r)
    else
        local x,z,y=SceneObject(old):getWorldPositionX(),SceneObject(old):getPositionZ(),SceneObject(old):getWorldPositionY()
        if field.nearby then
            local at=getSpawnPoint(r.planet,x,y,16,28,false)
            if type(at)=="table" and finite(at[1]) and finite(at[2]) and finite(at[3]) then
                local distance=(at[1]-x)^2+(at[3]-y)^2
                if distance>=16^2 and distance<=28^2 and math.abs(at[1])<8000 and math.abs(at[3])<8000 and
                    not getCityRegionAt(r.planet,at[1],at[3]) and getPlayerCitySpawnStatus(r.planet,at[1],at[3])==0 and
                    self:siteAvailable(r.planet,at[1],at[3],owner) then
                    x,z,y=at[1],at[2],at[3]
                end
            end
        end
        target=self:spawnObjective(owner,r,x,z,y,0)
        if not target then return false end
    end
    if not self:replaceObjective(r,old,target) then return false end
    if field.nearby or actorId then
        self:markObjective(owner,r,target,field.name)
    end
    return true
end

function VluExcavation:stageEntered(owner,r)
    if not self:updateObjective(owner,r) then return false end
    return not self:route().stages[r.stage].kills or self:spawnRaiders(owner,r)
end
function VluExcavation:use(_,args)
    local owner,object=args:match("^(%d+):(%d+)$")
    local p=owner and getSceneObject(owner);local state=self:load();local r=state and state.runs[owner]
    if not r or r.closing or r.console~=object or r.channel>0 or os.time()>=r.deadline then return end
    local console=getSceneObject(object)
    if not self:near(p,console,8) or CreatureObject(p):isInCombat() then return end
    if TangibleObject(console):getLuaStringData("vlu_excavation_generation")~=r.generation then return end
    if not self:canUse(owner,r) then return end
    local stage=self:route().stages[r.stage]
    if r.kills<self:enemyCount(r) then self:message(p,"Defeat every objective enemy before proceeding.");return end
    local seconds=self:channelSeconds(r)
    r.channel=os.time()+seconds
    self:save(state)
    self:message(p,stage.name..": remain within 8 metres and out of combat for "..seconds.." seconds.")
end
function VluExcavation:cancel(_,args)
    local owner=args:match("^(%d+):%d+$");local state=self:load();local r=state and state.runs[owner]
    if r and (args==owner..":0" or args==owner..":"..r.console) then r.closing=true;r.channel=0;self:save(state) end
end
function VluExcavation:spawnRaiders(owner,r)
    local p=getSceneObject(owner);local console=getSceneObject(r.console)
    if not self:ready(p) or not console or SceneObject(p):getZoneName()~=r.planet then return false end
    local points={}
    local count=self:enemyCount(r)
    if type(count)~="number" or count~=math.floor(count) or count<0 or count>16 then return false end
    for n=1,count do
        local at=getSpawnPoint(r.planet,SceneObject(console):getWorldPositionX(),SceneObject(console):getWorldPositionY(),15,30,false)
        if type(at)~="table" or #at~=3 or not finite(at[1]) or not finite(at[2]) or not finite(at[3])
            or (at[1]==0 and at[2]==0 and at[3]==0) or getCityRegionAt(r.planet,at[1],at[3])~=nil
            or getPlayerCitySpawnStatus(r.planet,at[1],at[3])~=0 then return false end
        points[n]=at
    end
    for ordinal,at in ipairs(points) do
        local mob=spawnMobile(r.planet,self:enemyTemplate(r,ordinal),-1,at[1],at[2],at[3],0,0)
        if not mob then return false end
        r.mobs[id(mob)]=false
        TangibleObject(mob):setLuaStringData("vlu_excavation_generation",r.generation)
        writeStringSharedMemory(key(self,mob),owner..":"..r.run..":"..r.stage)
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"killed",mob)
        self:decorateEnemy(mob,r,ordinal,owner)
        if self:near(p,console,100) then CreatureObject(mob):engageCombat(p) end
    end
    return true
end
function VluExcavation:killed(mob,killer)
    if not mob then return 1 end
    local owner,run,stage=(readStringSharedMemory(key(self,mob)) or ""):match("^(%d+):(%d+):(%d+)$")
    deleteStringSharedMemory(key(self,mob))
    if killer and not SceneObject(killer):isPlayerCreature() then
        killer=SceneObject(killer):isCreatureObject() and CreatureObject(killer):getOwner() or nil
    end
    local controller=getSceneObject(readData(self:worldKey("controller")))
    if controller and owner then createEvent(1,self.screenplayName,"credit",controller,
        owner..":"..run..":"..id(mob)..":"..(killer and id(killer) or "0")..":"..stage) end
    return 1
end
function VluExcavation:credit(_,args)
    local owner,run,mob,killer,stage=args:match("^(%d+):(%d+):(%d+):(%d+):(%d+)$")
    local state=self:load();local r=state and state.runs[owner]
    if not r or r.closing or r.stage~=tonumber(stage) or not self:route().stages[r.stage].kills
        or r.run~=tonumber(run) or r.mobs[mob]~=false then return end
    if killer~=owner or not self:near(getSceneObject(owner),getSceneObject(r.console),100) then
        r.closing=true -- Outside kills are not valid completion evidence.
    else r.mobs[mob]=true;r.kills=r.kills+1 end
    self:save(state)
end
function VluExcavation:cleanupJournal(owner,r)
    local p=getSceneObject(owner)
    if p and self:ready(p) then
        local backend=Adapter.native(p);local j=backend and Adapter.load(backend,owner,Catalogue)
        if j and j.active and j.active.id==r.run and j.active.generation==r.generation then
            -- A busy database must not retain abandoned NPCs indefinitely.
            -- If this fails, the next survey sees the orphaned journal and
            -- retries abandonment before allowing any new encounter.
            Adapter.transition(backend,owner,Catalogue,"abandon",r.run,os.time())
        end
        local raw=readScreenPlayData(p,self.screenplayName,"waypoint") or ""
        if raw:match("^[1-9]%d*$") and #raw<=16 then
            local ghost=CreatureObject(p):getPlayerObject()
            if ghost then PlayerObject(ghost):removeWaypoint(tonumber(raw),true) end
            deleteScreenPlayData(p,self.screenplayName,"waypoint")
        end
    end
    return true
end
function VluExcavation:cleanup(owner,r)
    local journalReady=self:cleanupJournal(owner,r)
    local ids={};for object in pairs(r.mobs) do ids[#ids+1]=object end
    ids[#ids+1]=r.console
    for _,object in ipairs(ids) do
        local obj=getSceneObject(object)
        if obj then
            if TangibleObject(obj):getLuaStringData("vlu_excavation_generation")~=r.generation then return false end
            -- Only this encounter's ephemeral objects; never player belongings.
            SceneObject(obj):destroyObjectFromWorld()
            if SceneObject(obj):getZoneName()~="" then return false end
        end
        deleteStringSharedMemory(self:worldKey(object))
    end
    return journalReady~=false
end
function VluExcavation:completionTokens(owner,r)
    return self:route().tokens+(r.complication and 4 or 0)
end
function VluExcavation:tick(controller)
    if not controller then return end
    local state=self:load()
    if state then
        for owner,r in pairs(state.runs) do
            local p=getSceneObject(owner);local console=getSceneObject(r.console)
            if os.time()>=r.deadline or not console then r.closing=true end
            if not r.closing and not self:pulse(owner,r) then r.closing=true end
            if not r.closing and r.channel>0 then
                if not self:near(p,console,8) or CreatureObject(p):isInCombat() or not self:canUse(owner,r) then
                    r.channel=0;self:message(p,"Work interrupted. Return to the marked field objective to try again.")
                elseif os.time()>=r.channel then
                    local stage=self:route().stages[r.stage]
                    local nextJournal=self:advance(owner,r,{
                        run=r.run,generation=r.generation,stage=r.stage,actor=owner,verified=true,
                        now=os.time(),kind=stage.kind,kills=r.kills})
                    if nextJournal then
                        r.channel=0
                        if not nextJournal.active then
                            r.closing=true
                            self:message(p,"Expedition complete: "..self:completionTokens(owner,r).." expedition tokens and a collection entry earned. Claim rewards at the expedition broker.")
                        else
                            r.stage=nextJournal.active.stage
                            r.kills=0
                            if not self:stageEntered(owner,r) then r.closing=true end
                            if not r.closing then
                                self:message(p,self:route().stages[r.stage].name..". Look for "..SceneObject(getSceneObject(r.console)):getDisplayedName()..".")
                            end
                        end
                    end
                end
            end
            if r.closing and self:cleanup(owner,r) then state.runs[owner]=nil end
        end
        self:save(state)
    end
    createEvent(2000,self.screenplayName,"tick",controller,"")
end
VluExcavationMenu={}
function VluExcavationMenu:fillObjectMenuResponse(obj,response,p)
    if obj and p and TangibleObject(obj):getLuaStringData("vlu_excavation_owner")==id(p) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
        LuaObjectMenuResponse(response):addRadialMenuItem(21,3,"Abandon excavation")
    end
end
function VluExcavationMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or not VluExcavation:near(p,obj,8)
        or TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return 0 end
    if selection==20 then VluExcavation:queue("use",p,obj)
    elseif selection==21 then VluExcavation:queue("cancel",p,obj) end
    return 0
end
