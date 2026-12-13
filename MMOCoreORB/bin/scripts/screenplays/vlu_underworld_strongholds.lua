-- Candidate controller: paired startup requires all native combat/journal
-- bindings. Publication still requires native multiplayer/recovery acceptance.
local A=dofile('scripts/screenplays/vlu_underworld_world_adapter.lua')
local J=dofile('scripts/screenplays/vlu_adventure_adapter.lua')
local C=dofile('scripts/screenplays/vlu_adventure_catalogue.lua')
local Codec=dofile('scripts/screenplays/vlu_campaign_codec.lua')
local R=dofile('scripts/screenplays/vlu_underworld_rules.lua')
local Release=dofile('scripts/screenplays/vlu_underworld_release.lua')
VluUnderworldStrongholds=ScreenPlay:new{screenplayName='VluUnderworldStrongholds',
    consoleTemplate='object/tangible/furniture/all/vlu_underworld_stronghold.iff'}
registerScreenPlay('VluUnderworldStrongholds',false)
local function id(p) return string.format('%d',SceneObject(p):getObjectID()) end
local function key(s) return 'VluUnderworldStrongholds:'..s end
local function member(p,side)
    return ({black_sun=true,death_watch=true})[side] and
        readScreenPlayData(p,'VluFactionMembership',side)=='1'
end
function VluUnderworldStrongholds:message(p,text)
    if p then CreatureObject(p):sendSystemMessage('Underworld Stronghold: '..text) end
end
function VluUnderworldStrongholds:ready(p)
    return VluExcavation:ready(p) and not CreatureObject(p):isInvisible()
end
function VluUnderworldStrongholds:near(p,obj)
    return self:ready(p) and obj and SceneObject(obj):getParentID()==0 and
        SceneObject(p):getZoneName()==SceneObject(obj):getZoneName() and
        SceneObject(p):isInRangeWithObject(obj,8)
end
function VluUnderworldStrongholds:load()
    local runtime=Codec.decode(readStringSharedMemory(key('runtime')) or '')
    if type(runtime)~='table' or type(runtime.events)~='table' then return nil end
    local count=0
    for anchor,e in pairs(runtime.events) do
        count=count+1
        if count>16 or not anchor:match('^[1-9]%d*$') or type(e)~='table' or
            type(e.owner)~='string' or not e.owner:match('^[1-9]%d*$') or
            type(e.generation)~='string' or #e.generation>80 or
            not e.generation:match('^%d+:%d+:%d+$') or type(e.area)~='string' or
            not e.area:match('^%d+$') or type(e.mobs)~='table' or type(e.members)~='table' then return nil end
        local mobs,members=0,0
        for mob,dead in pairs(e.mobs) do
            mobs=mobs+1;if mobs>5 or not mob:match('^[1-9]%d*$') or type(dead)~='boolean' then return nil end
        end
        for owner,present in pairs(e.members) do
            members=members+1;if members>16 or not owner:match('^[1-9]%d*$') or present~=true then return nil end
        end
    end
    return runtime
end
function VluUnderworldStrongholds:save(runtime)
    local raw=Codec.encode(runtime);if not raw then return false end
    writeStringSharedMemory(key('runtime'),raw);return true
end
function VluUnderworldStrongholds:start()
    if getSceneObject(readData(key('controller'))) then return end
    local controller=getSceneObject(readData('VluAdventureWilderness:controller'))
    if not controller then return end
    local w=A.initialize(A.native(nil));if not w then return end
    assert(self:save({events={}}))
    writeData(key('controller'),SceneObject(controller):getObjectID())
    createEvent(5000,self.screenplayName,'tick',controller,'')
    print('Vlu strongholds: durable claims and paired combat controller ready.')
end
function VluUnderworldStrongholds:queue(action,p,obj,side)
    if Release.admissions~=true and action~='claim' then return false end
    local controller=getSceneObject(readData(key('controller')))
    if not controller or not p or not ({request=true,defector=true,enlist=true,launch=true,claim=true})[action] then return false end
    if action=='enlist' and not ({black_sun=true,death_watch=true})[side] then return false end
    createEvent(1,self.screenplayName,action,controller,id(p)..':'..(obj and id(obj) or '0')..':'..(side or ''))
    return true
end
local function actors(args)
    local owner,anchor,side=args:match('^(%d+):(%d+):([a-z_]*)$')
    return owner,anchor,owner and getSceneObject(owner),anchor and getSceneObject(anchor),side
end
function VluUnderworldStrongholds:defector(controller,args)
    if dofile("scripts/screenplays/vlu_living_release.lua").admissions~=true then return end
    local owner=actors(args)
    if owner then self:request(controller,owner..':0:defector') end
end
function VluUnderworldStrongholds:request(_,args)
    if Release.admissions~=true then return end
    local owner,_,p,_,mode=actors(args)
    if mode=='defector' and dofile("scripts/screenplays/vlu_living_release.lua").admissions~=true then return end
    if not self:ready(p) or CreatureObject(p):isInCombat() or
        not (member(p,'black_sun') or member(p,'death_watch')) then return end
    local j=J.load(J.native(p),owner,C);local w=A.load(A.native(nil));local runtime=self:load()
    if not j or not w or not runtime or j.active or j.escape or w.claims[owner] then return end
    for _,e in pairs(w.events) do if e.state.members[owner] then return end end
    for _,e in pairs(runtime.events) do if e.owner==owner then return end end
    local zone=SceneObject(p):getZoneName();if not R:planetAllowed(zone) then return end
    local x,y=SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY()
    local at=getVluMansionSpawnPoint(zone,x,y,200,400)
    if not at or #at~=3 or math.abs(at[1])>7700 or math.abs(at[3])>7700 or
        getCityRegionAt(zone,at[1],at[3]) or getPlayerCitySpawnStatus(zone,at[1],at[3])~=0 or
        not VluExcavation:siteAvailable(zone,at[1],at[3]) then return end
    for anchor in pairs(runtime.events) do
        local other=getSceneObject(anchor)
        if other and SceneObject(other):getZoneName()==zone and
            (SceneObject(other):getWorldPositionX()-at[1])^2+(SceneObject(other):getWorldPositionY()-at[3])^2<160000 then return end
    end
    local console=spawnSceneObject(zone,self.consoleTemplate,at[1],at[2],at[3],0,0)
    if not console then return end
    local anchor=id(console)
    local nextWorld,generation=A.transition(A.native(nil),'register',anchor,zone,os.time())
    if not nextWorld then SceneObject(console):destroyObjectFromWorld();return end
    SceneObject(console):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(console):clearContainerDefaultAllowPermission(permission)
        SceneObject(console):setContainerDefaultDenyPermission(permission)
    end
    local area=spawnActiveArea(zone,'object/active_area.iff',at[1],at[2],at[3],160,0)
    runtime.events[anchor]={owner=owner,generation=generation,area=area and id(area) or '0',mobs={},members={}}
    if mode=='defector' then
        runtime.events[anchor].defector='0'
        runtime.events[anchor].rescueSide=member(p,'black_sun') and 'black_sun' or 'death_watch'
        SceneObject(console):setCustomObjectName('Defector Extraction Rally Standard')
    end
    self:save(runtime)
    if not area then self:close(anchor,runtime);return end
    writeStringSharedMemory(key('area:'..id(area)),anchor)
    createObserver(EXITEDAREA,self.screenplayName,'exited',area)
    local ghost=CreatureObject(p):getPlayerObject()
    PlayerObject(ghost):addWaypoint(zone,mode=='defector' and 'Defector Extraction' or 'Underworld Stronghold',
        'Use the rally standard to explicitly enroll in mandatory local PvP. Enrollment alone does not start combat.',
        at[1],at[3],WAYPOINTGREEN,true,true,0,0)
    self:message(p,(mode=='defector' and 'A defector rescue is marked. ' or '')..'A stronghold is marked. Each fighter must enroll at its rally standard. The organizer then launches the operation; all participants consent to local PvP.')
end
function VluUnderworldStrongholds:enlist(_,args)
    if Release.admissions~=true then return end
    local owner,anchor,p,console,side=actors(args)
    if not self:near(p,console) or CreatureObject(p):isInCombat() or not member(p,side) then return end
    local runtime=self:load();local e=runtime and runtime.events[anchor]
    local j=J.load(J.native(p),owner,C)
    if not e or not j or j.active or j.escape then return end
    if not canEnrollVluStronghold(console,p,side=='black_sun' and 1 or 2) then
        self:message(p,'Enrollment requires a combat-ready member outside any previous stronghold travel cooldown.');return
    end
    local w=A.transition(A.native(nil),'step',anchor,e.generation,'enlist',owner,side,
        {now=os.time(),consent=true,member=true,nearGate=true,inCombat=false,otherOperation=false})
    if not w then self:message(p,'Enrollment is unavailable. Finish other operations and recover any pending stronghold reward.');return end
    e.members[owner]=true;self:save(runtime)
    writeStringSharedMemory(key('member:'..owner),anchor..':'..e.generation)
    createObserver(LOGGEDOUT,self.screenplayName,'interrupted',p)
    createObserver(POSTURECHANGED,self.screenplayName,'interrupted',p)
    createObserver(PARENTCHANGED,self.screenplayName,'interrupted',p)
    createObserver(ZONESWITCHED,self.screenplayName,'interrupted',p)
    if not self:sync(console,e,w.events[anchor].state) then self:close(anchor,runtime);return end
    self:message(p,'Enrolled for '..(side=='black_sun' and 'Black Sun' or 'Death Watch')..'. Your side is fixed for this operation.')
end
function VluUnderworldStrongholds:sync(console,e,state)
    local rows={}
    for owner,m in pairs(state.members) do rows[#rows+1]=owner..'='..(m.side=='black_sun' and '1' or '2') end
    for mob,dead in pairs(e.mobs) do if not dead then rows[#rows+1]=mob..'=3' end end
    table.sort(rows)
    -- An empty enrollment record has not created a native session yet.
    if #rows==0 then return state.phase=='enrolling' end
    return syncVluStronghold(console,e.generation,state.phase=='active',table.concat(rows,','))
end
function VluUnderworldStrongholds:launch(_,args)
    if Release.admissions~=true then return end
    local owner,anchor,p,console=actors(args)
    if not self:near(p,console) or CreatureObject(p):isInCombat() then return end
    local runtime=self:load();local e=runtime and runtime.events[anchor]
    local w=A.load(A.native(nil));local event=w and w.events[anchor]
    if not e or e.owner~=owner or not event or event.state.phase~='enrolling' or not event.state.members[owner] then return end
    local zone=SceneObject(console):getZoneName()
    local x,y=SceneObject(console):getWorldPositionX(),SceneObject(console):getWorldPositionY()
    for n=1,5 do
        local at=getSpawnPoint(zone,x,y,15,45,false)
        local mob=at and spawnMobile(zone,n==5 and 'vlu_stronghold_commander' or 'vlu_stronghold_guard',-1,
            at[1],at[2],at[3],0,0)
        if not mob then self:close(anchor,runtime);return end
        e.mobs[id(mob)]=false
        self:save(runtime)
    end
    if e.defector then
        local at=getSpawnPoint(zone,x,y,8,15,false)
        local npc=at and spawnMobile(zone,'vlu_faction_defector',-1,at[1],at[2],at[3],0,0)
        if not npc then self:close(anchor,runtime);return end
        e.defector=id(npc)
        if type(AiAgent(npc).setManualDestination)~='function' then self:close(anchor,runtime);return end
        AiAgent(npc):setAiTemplate('manualescortwalk')
        e.exits={}
        for side,direction in pairs({black_sun=1,death_watch=-1}) do
            local goal=getVluMansionSpawnPoint(zone,x+direction*65,y,0,0)
            if not goal or #goal~=3 or getCityRegionAt(zone,goal[1],goal[3]) or
                getPlayerCitySpawnStatus(zone,goal[1],goal[3])~=0 or
                (goal[1]-x)^2+(goal[3]-y)^2>10000 or (goal[1]-x)^2+(goal[3]-y)^2<1600 then
                self:save(runtime);self:close(anchor,runtime);return
            end
            e.exits[side]={x=string.format('%.3f',goal[1]),z=string.format('%.3f',goal[2]),y=string.format('%.3f',goal[3])}
        end
        self:save(runtime)
    end
    w=A.transition(A.native(nil),'step',anchor,e.generation,'activate',os.time())
    if not w or not self:sync(console,e,w.events[anchor].state) then self:close(anchor,runtime);return end
    self:message(p,(e.defector and 'Escort the defector to your side of the extraction zone. The NPC follows a nearby uncontested enrolled fighter. ' or '')..'The stronghold is active. Defeat every defender, then hold the area uncontested for two minutes. Outsiders cannot assist. Leaving starts a thirty-second travel cooldown.')
end
function VluUnderworldStrongholds:interrupted(p)
    if p and SceneObject(p):isPlayerCreature() and readStringSharedMemory(key('member:'..id(p)))~='' then
        -- Written synchronously by the observer, not queued behind a heartbeat.
        writeData(key('interrupt:'..id(p)),readData(key('interrupt:'..id(p)))+1)
    end
    return 0
end
function VluUnderworldStrongholds:exited(area,p)
    if area and p and SceneObject(p):isPlayerCreature() then
        local anchor=readStringSharedMemory(key('area:'..id(area)))
        local enrolled=readStringSharedMemory(key('member:'..id(p))) or ''
        if anchor and enrolled:sub(1,#anchor+1)==anchor..':' then return self:interrupted(p) end
    end
    return 0
end
function VluUnderworldStrongholds:close(anchor,runtime)
    local e=runtime.events[anchor];if not e then return true end
    local console=getSceneObject(anchor)
    if not closeVluStronghold(anchor,e.generation) then return false end
    local w=A.load(A.native(nil))
    if not w then return false end
    if w.events[anchor] then
        w=A.transition(A.native(nil),'abort',anchor,e.generation)
        if not w then return false end
    end
    for owner in pairs(e.members) do
        local p=getSceneObject(owner)
        if p then
            for _,kind in ipairs({LOGGEDOUT,POSTURECHANGED,PARENTCHANGED,ZONESWITCHED}) do
                dropObserver(kind,self.screenplayName,'interrupted',p)
            end
        end
        deleteStringSharedMemory(key('member:'..owner))
        deleteData(key('seen:'..e.generation..':'..owner))
    end
    for mob in pairs(e.mobs) do local object=getSceneObject(mob);if object then SceneObject(object):destroyObjectFromWorld() end end
    local defector=e.defector and getSceneObject(e.defector)
    if defector then SceneObject(defector):destroyObjectFromWorld() end
    local area=getSceneObject(e.area)
    if area then SceneObject(area):destroyObjectFromWorld() end
    deleteStringSharedMemory(key('area:'..e.area))
    if console then SceneObject(console):destroyObjectFromWorld() end
    runtime.events[anchor]=nil;self:save(runtime);return true
end
-- Reuse the established leased combat registry: only explicitly enrolled
-- Black Sun/Death Watch opponents can fight here, with outsider support denied.
function VluUnderworldStrongholds:defectorStep(e,state,presence,defeated,console)
    local npc=getSceneObject(e.defector)
    if not npc or CreatureObject(npc):isDead() or CreatureObject(npc):isIncapacitated() or
        SceneObject(npc):getParentID()~=0 or SceneObject(npc):getZoneName()~=SceneObject(console):getZoneName() or
        not SceneObject(npc):isInRangeWithObject(console,140) then return nil end
    if not defeated then return false end
    local side,leader,contested
    for owner in pairs(presence) do
        local m=state.members[owner];local actor=getSceneObject(owner)
        if m and actor then
            if side and side~=m.side then contested=true end
            side=side or m.side
            if SceneObject(actor):isInRangeWithObject(npc,25) then leader=actor end
        end
    end
    if not side or contested or not leader then
        -- Stop an old path immediately when opposition arrives or the escort
        -- leaves. Do not continue moving on stale enrollment/presence.
        if not AiAgent(npc):setManualDestination(SceneObject(npc):getWorldPositionX(),SceneObject(npc):getPositionZ(),SceneObject(npc):getWorldPositionY(),0) then return nil end
        return false
    end
    local exit=e.exits and e.exits[side];if not exit then return nil end
    local x,z,y=tonumber(exit.x),tonumber(exit.z),tonumber(exit.y)
    local arrived=(SceneObject(npc):getWorldPositionX()-x)^2+(SceneObject(npc):getWorldPositionY()-y)^2<=64
    if not arrived then
        if not AiAgent(npc):setManualDestination(x,z,y,0) then return nil end
    end
    return arrived
end
function VluUnderworldStrongholds:markDefectors(p)
    local runtime=self:load();if not runtime or not self:ready(p) then return end
    local count=0;local ghost=CreatureObject(p):getPlayerObject()
    for anchor,e in pairs(runtime.events) do
        local console=getSceneObject(anchor)
        if e.defector and console then
            PlayerObject(ghost):addWaypoint(SceneObject(console):getZoneName(),'Defector Extraction',
                'Enrollment is required before combat. Review rescue or interception at the rally standard.',
                SceneObject(console):getWorldPositionX(),SceneObject(console):getWorldPositionY(),WAYPOINTGREEN,true,true,0,0)
            count=count+1
        end
    end
    self:message(p,count..' active defector operations marked. Marking a waypoint does not enroll you or change your PvP permissions.')
end
function VluUnderworldStrongholds:tick(controller)
    local runtime=self:load();local w=A.load(A.native(nil))
    if runtime and w then
        for anchor,e in pairs(runtime.events) do
            local event=w.events[anchor];local console=getSceneObject(anchor)
            if not event or not console or os.time()>=event.state.deadline then
                self:close(anchor,runtime)
            else
                local lost=false;local defeated=next(e.mobs)~=nil
                for mob,dead in pairs(e.mobs) do
                    local object=getSceneObject(mob)
                    if not dead then
                        if not object then lost=true
                        elseif CreatureObject(object):isDead() then e.mobs[mob]=true
                        else defeated=false end
                    end
                end
                self:save(runtime)
                if lost or not self:sync(console,e,event.state) then self:close(anchor,runtime)
                elseif event.state.phase=='active' then
                    local raw=readVluStrongholdPresence(console,e.generation)
                    if raw==nil then self:close(anchor,runtime)
                    else
                        local presence={};for owner in raw:gmatch('%d+') do presence[owner]=true end
                        for owner in pairs(event.state.members) do
                            local marker=readData(key('interrupt:'..owner))
                            local seen=key('seen:'..e.generation..':'..owner)
                            if marker~=readData(seen) then
                                local nextWorld=A.transition(A.native(nil),'step',anchor,e.generation,'interruptPresence',owner)
                                if not nextWorld then lost=true;break end
                                writeData(seen,marker)
                            end
                        end
                        if not lost then
                            if e.defector then
                                local status=self:defectorStep(e,event.state,presence,defeated,console)
                                if status==nil then self:close(anchor,runtime);lost=true
                                else defeated=status;self:save(runtime) end
                            end
                        end
                        if not lost then
                            local nextWorld=A.transition(A.native(nil),'step',anchor,e.generation,'tickStronghold',
                                e.generation,os.time(),presence,defeated)
                            if not nextWorld or not nextWorld.events[anchor] then self:close(anchor,runtime) end
                        end
                    end
                end
            end
        end
    end
    createEvent(5000,self.screenplayName,'tick',controller,'')
end
function VluUnderworldStrongholds:claim(_,args)
    local owner,_,p=actors(args)
    if not p or not SceneObject(p):isPlayerCreature() or CreatureObject(p):isInCombat() or
        CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated() then return end
    local ghost=CreatureObject(p):getPlayerObject()
    if not ghost or not PlayerObject(ghost):isOnline() then return end
    local earned=A.claim(A.native(p),C,owner)
    self:message(p,earned and 'Victory recorded: two beskar fragments, two cipher matrices and one command core.'
        or 'No claim was delivered. Any earned claim remains available for recovery.')
end
function VluUnderworldStrongholds:show(p,console)
    if not self:near(p,console) then return end
    local runtime=self:load();local e=runtime and runtime.events[id(console)]
    if not e then return end
    local serial=readData(key('menuSerial:'..id(p)))+1;if serial>1000000 then return end
    local choices,rows={},{}
    local function add(action,side,label)
        local n=#rows+1;choices[tostring(n)]={action=action,side=side}
        rows[n]={label,serial*100+n}
    end
    if member(p,'black_sun') then add('enlist','black_sun',(e.defector and (e.rescueSide=='black_sun' and 'Rescue: ' or 'Intercept: ') or '')..'Join Black Sun — accept mandatory local PvP') end
    if member(p,'death_watch') then add('enlist','death_watch',(e.defector and (e.rescueSide=='death_watch' and 'Rescue: ' or 'Intercept: ') or '')..'Join Death Watch — accept mandatory local PvP') end
    if e.owner==id(p) then add('launch','','Launch the enrolled operation') end
    add('claim','','Recover an earned stronghold reward')
    writeData(key('menuSerial:'..id(p)),serial)
    writeStringSharedMemory(key('menu:'..id(p)),assert(Codec.encode({serial=serial,host=id(console),
        generation=e.generation,expires=os.time()+60,choices=choices})))
    LuaSuiManager():sendListBox(console,p,e.defector and 'Defector Rescue / Interception' or 'Underworld Stronghold',
        (e.defector and 'After defeating the guards, bring the defector within eight metres of your extraction point, then hold uncontested for two minutes. Black Sun extracts east, Death Watch west. A nearby enrolled fighter guides the defector; an opposing fighter stops movement. ' or '')..'Joining explicitly consents to combat against the opposing enrolled side and this operation\'s defenders within 160 meters. '..
        'Your Empire/Rebel status is unchanged. Select one independent faction for the entire round; no switching sides. '..
        'Up to eight fighters per side. Defeat all defenders and hold uncontested for two minutes before the thirty-minute deadline. '..
        'Only winning fighters with two minutes of verified participation earn materials. Leaving starts a thirty-second travel cooldown.',
        2,'Cancel','','Choose',self.screenplayName,'selection',8,rows)
end
function VluUnderworldStrongholds:selection(p,sui,event,index)
    if not p or not sui or tonumber(event)~=0 then return end
    local console=LuaSuiBox(sui):getUsingObject()
    if not self:near(p,console) then return end
    local menu=Codec.decode(readStringSharedMemory(key('menu:'..id(p))) or '')
    local runtime=self:load();local e=runtime and runtime.events[id(console)]
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if not e or type(menu)~='table' or menu.host~=id(console) or menu.generation~=e.generation or
        type(menu.expires)~='number' or menu.expires<os.time() or type(menu.serial)~='number' or
        type(menu.choices)~='table' or not n or n~=math.floor(n) or n<0 or n>=box:getMenuSize() or
        box:getMenuObjectID(n)~=menu.serial*100+n+1 then return end
    local choice=menu.choices[tostring(n+1)]
    if not choice or not ({enlist=true,launch=true,claim=true})[choice.action] then return end
    deleteStringSharedMemory(key('menu:'..id(p)))
    self:queue(choice.action,p,console,choice.side)
end
VluUnderworldStrongholdMenu={}
function VluUnderworldStrongholdMenu:fillObjectMenuResponse(obj,response,p)
    if VluUnderworldStrongholds:near(p,obj) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,'Review Stronghold Enrollment')
    end
end
function VluUnderworldStrongholdMenu:handleObjectMenuSelect(obj,p,n)
    if n==20 then VluUnderworldStrongholds:show(p,obj) end
    return 0
end
