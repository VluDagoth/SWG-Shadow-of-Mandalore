includeFile('vlu_criminal_turf_data.lua')
local Codec=dofile('scripts/screenplays/vlu_campaign_codec.lua')
local D=VluCriminalTurfData
VluCriminalTurf=ScreenPlay:new{screenplayName='VluCriminalTurf'}
registerScreenPlay('VluCriminalTurf',true)
local function id(p) return string.format('%d',SceneObject(p):getObjectID()) end
local function side(s) return s=='death_watch' or s=='black_sun' end
local function key(p,k) return 'VluTurf:'..id(p)..':'..k end
local function service(s) return s=='death_watch' and VluDeathWatch or VluBlackSun end
function VluCriminalTurf:message(p,s) CreatureObject(p):sendSystemMessage('Turf Wars: '..s) end
function VluCriminalTurf:ready(p,s)
    if not p or not side(s) or not SceneObject(p):isPlayerCreature() then return false end
    local c=CreatureObject(p);local ghost=c:getPlayerObject()
    return ghost~=nil and PlayerObject(ghost):isOnline() and VluFactionMembership:isMember(p,s)
        and not c:isDead() and not c:isIncapacitated() and not c:isRidingMount()
end
function VluCriminalTurf:near(p,obj,r)
    return p and obj and SceneObject(p):getZoneName()==SceneObject(obj):getZoneName()
        and SceneObject(p):getParentID()==0 and SceneObject(obj):getParentID()==0
        and SceneObject(p):isInRangeWithObject(obj,r)
end
function VluCriminalTurf:load(obj)
    local raw=readStringSharedMemory(key(obj,'state'))
    return raw and raw~='' and Codec.decode(raw) or nil
end
function VluCriminalTurf:save(obj,state)
    local raw=assert(Codec.encode(state),'Invalid turf state')
    writeStringSharedMemory(key(obj,'state'),raw)
end
function VluCriminalTurf:start()
    for i,site in ipairs(D.sites) do
        if isZoneEnabled(site.planet) then createEvent(60000,self.screenplayName,'place',nil,i..':0') end
    end
end
function VluCriminalTurf:place(_,args)
    local n,attempt=args:match('^(%d+):(%d+)$');n,attempt=tonumber(n),tonumber(attempt)
    local site=n and D.sites[n];if not site then return end
    if getSceneObject(readData('VluTurf:site:'..n)) then return end
    local at=getSpawnPoint(site.planet,0,0,500,6500,false)
    if type(at)~='table' or #at~=3 or (at[1]==0 and at[2]==0 and at[3]==0)
        or getCityRegionAt(site.planet,at[1],at[3])~=nil
        or getPlayerCitySpawnStatus(site.planet,at[1],at[3])~=0 then
        if attempt<9 then createEvent(30000,self.screenplayName,'place',nil,n..':'..(attempt+1))
        else printLuaError('Vlu Turf: safe site unavailable on '..site.planet) end
        return
    end
    local obj=spawnSceneObject(site.planet,'object/tangible/furniture/all/vlu_campaign_console.iff',at[1],at[2],at[3],0,0)
    if not obj then printLuaError('Vlu Turf: console spawn failed on '..site.planet);return end
    SceneObject(obj):setCustomObjectName(site.name..' - Turf Operations')
    SceneObject(obj):setObjectMenuComponent('VluCriminalTurfMenu')
    writeData('VluTurf:site:'..n,SceneObject(obj):getObjectID());writeData(key(obj,'site'),n)
    self:save(obj,{phase='idle',generation=0,crew={},mobs={},site=n,untilAt=0,owner='',rotation=0})
    createEvent(5000,self.screenplayName,'tick',obj,'')
    print('Vlu Turf: '..site.name..' ready on '..site.planet)
end
function VluCriminalTurf:access(p,obj,s)
    if not self:ready(p,s) or not obj then return false end
    local path=SceneObject(obj):getTemplateObjectPath()
    if path=='object/tangible/loot/misc/vlu_'..s..'_communicator.iff' then
        return SceneObject(obj):isASubChildOf(p)
    end
    if readData(key(obj,'site'))>0 then return self:near(p,obj,8) end
    return service(s):host(p,SceneObject(obj):getObjectID())~=nil
end
function VluCriminalTurf:showMenu(p,args)
    local object,s=args:match('^(%d+):([a-z_]+)$');local obj=object and getSceneObject(tonumber(object))
    if not self:access(p,obj,s) then return end
    local opts={}
    for _,site in ipairs(D.sites) do opts[#opts+1]={'Waypoint: '..site.name..' ('..site.planet..')',0} end
    for _,label in ipairs({'Enlist at selected objective','Deploy enrolled crew','Objective status','Leave operation','Claim pending completion reward'}) do opts[#opts+1]={label,0} end
    writeStringSharedMemory(key(p,'menu'),id(obj)..':'..s)
    writeData(key(p,'menuUntil'),os.time()+60)
    LuaSuiManager():sendListBox(obj,p,'Criminal Turf Wars',
        'Opt-in operations against rotating criminal NPC factions; no new PvP flag. Select an objective console and enlist nearby. Up to eight same-faction members may enroll before deployment. '..
        'Defeat both waves, then hold within 30m for 60 seconds. Level 350 Heavy-armored opposition: a strong crew is recommended. '..
        'Each eligible completion pays 250,000 credits, 50 faction merit and 250 faction standing; Death Watch also earns two war trophies. '..
        'Four paid completions per character per UTC day, shared across both memberships; 30-minute reward cooldown. Territory remains controlled for 30 minutes. '..
        'Existing Imperial/Rebel PvP rules remain in force. Only enrolled members or their pets may deliver killing blows.',
        2,'Cancel','','Choose',self.screenplayName,'selection',8,opts)
end
function VluCriminalTurf:selection(p,sui,event,index)
    if not p or not sui or tonumber(event)~=0 then return end
    local obj=LuaSuiBox(sui):getUsingObject();local n=tonumber(index)
    if not obj or not n or n~=math.floor(n) or n<0 or n>7 then return end
    local session=readStringSharedMemory(key(p,'menu')) or ''
    local object,s=session:match('^(%d+):([a-z_]+)$')
    if object~=id(obj) or readData(key(p,'menuUntil'))<os.time() then return end
    deleteStringSharedMemory(key(p,'menu'));deleteData(key(p,'menuUntil'))
    createEvent(1,self.screenplayName,'action',p,session..':'..n)
end
function VluCriminalTurf:action(p,args)
    local object,s,n=args:match('^(%d+):([a-z_]+):(%d+)$');n=tonumber(n)
    local source=object and getSceneObject(tonumber(object))
    if not self:access(p,source,s) or not n or n>7 then return end
    if n==7 then
        local ticket=readStringSharedMemory(key(p,'award')) or ''
        if ticket:match(':([a-z_]+)$')==s then self:award(p,ticket) end
        return
    end
    if n<3 then
        local obj=getSceneObject(readData('VluTurf:site:'..(n+1)))
        if not obj then self:message(p,'This objective is unavailable. No fee was charged.');return end
        local ghost=PlayerObject(CreatureObject(p):getPlayerObject())
        local wp=ghost:addWaypoint(D.sites[n+1].planet,D.sites[n+1].name,'Criminal Turf Wars',
            SceneObject(obj):getWorldPositionX(),SceneObject(obj):getWorldPositionY(),WAYPOINTORANGE,true,true,0)
        if wp and wp~=0 then
            local k='waypoint'..n;local old=tonumber(readScreenPlayData(p,'VluTurf',k)) or 0
            writeScreenPlayData(p,'VluTurf',k,tostring(wp));if old~=0 then ghost:removeWaypoint(old,true) end
        end
        return
    end
    local obj=readData(key(source,'site'))>0 and source or getSceneObject(CreatureObject(p):getTargetID())
    if not obj or readData(key(obj,'site'))==0 or not self:near(p,obj,8) then
        self:message(p,'Select the objective console and stand within 8m.');return
    end
    -- Every world mutation is serialized on this objective, not player callbacks.
    createEvent(1,self.screenplayName,'order',obj,id(p)..':'..s..':'..n)
end
function VluCriminalTurf:eligible(p)
    local raw=readScreenPlayData(p,'VluTurf','reward')
    if raw==nil or raw=='' then return true end
    local v=Codec.decode(raw)
    return v and v.pending==false and type(v.nextAt)=='number' and v.nextAt<=os.time()
        and type(v.day)=='number' and type(v.count)=='number'
        and (v.day~=math.floor(os.time()/86400) or v.count<D.dailyLimit)
end
function VluCriminalTurf:order(obj,args)
    local who,s,n=args:match('^(%d+):([a-z_]+):(%d+)$');local p=who and getSceneObject(tonumber(who));n=tonumber(n)
    if not self:ready(p,s) or not self:near(p,obj,8) then return end
    local v=self:load(obj);if not v then return end
    if n==5 then
        self:message(p,D.sites[v.site].name..': '..v.phase..'; control: '..(v.owner~='' and v.owner:gsub('_',' ') or 'unclaimed')..
            '. Opposition: '..(v.enemy and D.enemies[v.enemy].name or 'not deployed')..'.');return
    end
    if n==6 then
        if not v.crew[who] then return end
        v.crew[who]=nil;self:save(obj,v)
        if readData(key(p,'active'))==SceneObject(obj):getObjectID() then deleteData(key(p,'active')) end
        self:message(p,'You left this turf operation.');return
    end
    if n==3 then
        if CreatureObject(p):isInCombat() or not self:eligible(p) then self:message(p,'Finish combat or wait for your reward cooldown/daily reset. Pending rewards require staff review.');return end
        local active=readData(key(p,'active'))
        if active~=0 and active~=SceneObject(obj):getObjectID() then self:message(p,'You are already enrolled at another objective.');return end
        if v.phase=='idle' then
            v.phase='gather';v.side=s;v.generation=v.generation+1;v.untilAt=os.time()+180;v.crew={}
            v.enemy=1+(math.floor(os.time()/3600)+v.site+v.rotation)%#D.enemies
            v.owner=''
        end
        if v.phase~='gather' or v.side~=s then self:message(p,'This objective is occupied. Wait for its current operation or control period to end.');return end
        local count=0;for _ in pairs(v.crew) do count=count+1 end
        if v.crew[who] or count>=D.maxCrew then return end
        v.crew[who]={seconds=0};self:save(obj,v);writeData(key(p,'active'),SceneObject(obj):getObjectID())
        self:message(p,'Enlisted for '..s:gsub('_',' ')..' against '..D.enemies[v.enemy].name..'. Enroll your crew, then select Deploy.');return
    end
    if n==4 and v.phase=='gather' and v.side==s and v.crew[who] and not CreatureObject(p):isInCombat() then
        v.phase='fight';v.wave=1;v.untilAt=os.time()+D.duration;v.hold=0
        if not self:spawnWave(obj,v) then self:reset(obj,v,'Safe deployment failed; no fee or reward consumed.');return end
        self:save(obj,v)
    end
end
function VluCriminalTurf:crew(obj,v,r)
    local out={}
    for who in pairs(v.crew) do
        local p=getSceneObject(tonumber(who))
        if self:ready(p,v.side) and self:near(p,obj,r) then out[#out+1]=p end
    end
    return out
end
function VluCriminalTurf:spawnWave(obj,v)
    local team=self:crew(obj,v,60);if #team==0 then return false end
    local zone=SceneObject(obj):getZoneName();local points={}
    local count=v.wave==1 and 4 or 3
    for i=1,count do
        local at=getSpawnPoint(zone,SceneObject(obj):getWorldPositionX(),SceneObject(obj):getWorldPositionY(),25,60,false)
        if type(at)~='table' or #at~=3 or (at[1]==0 and at[2]==0 and at[3]==0)
            or getCityRegionAt(zone,at[1],at[3])~=nil or getPlayerCitySpawnStatus(zone,at[1],at[3])~=0 then return false end
        points[i]=at
    end
    v.mobs={}
    for i,at in ipairs(points) do
        local boss=v.wave==2 and i==count
        local mob=spawnMobile(zone,'vlu_turf_'..D.enemies[v.enemy].id..(boss and '_commander' or '_enforcer'),-1,at[1],at[2],at[3],0,0)
        if not mob then return false end
        v.mobs[id(mob)]=true
        writeStringSharedMemory(key(mob,'event'),id(obj)..':'..v.generation)
        createObserver(OBJECTDESTRUCTION,self.screenplayName,'killed',mob)
        createEvent(D.duration*1000,self.screenplayName,'despawn',mob,'')
        CreatureObject(mob):engageCombat(team[1+(i-1)%#team])
    end
    for _,p in ipairs(team) do self:message(p,'Wave '..v.wave..': '..D.enemies[v.enemy].name..' deployed. Defeat every defender!') end
    return true
end
function VluCriminalTurf:killed(mob,killer)
    if not mob then return 1 end
    local token=readStringSharedMemory(key(mob,'event')) or ''
    deleteStringSharedMemory(key(mob,'event'))
    local anchor,gen=token:match('^(%d+):(%d+)$');local obj=anchor and getSceneObject(tonumber(anchor))
    if killer and not SceneObject(killer):isPlayerCreature() then
        killer=SceneObject(killer):isCreatureObject() and CreatureObject(killer):getOwner() or nil
    end
    if obj then createEvent(1,self.screenplayName,'creditKill',obj,gen..':'..id(mob)..':'..(killer and id(killer) or '0')) end
    return 1
end
function VluCriminalTurf:creditKill(obj,args)
    local gen,mob,who=args:match('^(%d+):(%d+):(%d+)$');local v=self:load(obj)
    if not v or v.phase~='fight' or v.generation~=tonumber(gen) or not v.mobs[mob] then return end
    local p=getSceneObject(tonumber(who))
    if not v.crew[who] or not self:ready(p,v.side) or not self:near(p,obj,100) then
        self:reset(obj,v,'Outside intervention invalidated the operation.');return
    end
    v.mobs[mob]=nil
    if next(v.mobs)==nil then
        if v.wave==1 then v.wave=2;if not self:spawnWave(obj,v) then self:reset(obj,v,'Counterattack deployment failed.');return end
        else
            v.phase='hold';v.hold=0
            for _,peer in ipairs(self:crew(obj,v,100)) do self:message(peer,'Counterattack defeated. Clear combat and hold within 30m of the console for 60 seconds.') end
        end
    end
    self:save(obj,v)
end
function VluCriminalTurf:reset(obj,v,reason)
    for who in pairs(v.crew) do
        local p=getSceneObject(tonumber(who))
        local active='VluTurf:'..who..':active'
        if readData(active)==SceneObject(obj):getObjectID() then deleteData(active) end
        if p then
            self:message(p,reason)
        end
    end
    for mob in pairs(v.mobs) do local p=getSceneObject(tonumber(mob));if p then self:despawn(p) end end
    v.phase='idle';v.crew={};v.mobs={};v.untilAt=0;v.owner='';v.rotation=v.rotation+1
    SceneObject(obj):setCustomObjectName(D.sites[v.site].name..' - Turf Operations')
    self:save(obj,v)
end
function VluCriminalTurf:tick(obj)
    if not obj then return end
    local v=self:load(obj);if not v then return end
    if v.phase~='idle' and os.time()>=v.untilAt then self:reset(obj,v,'The territory is open for a new operation.')
    elseif v.phase=='gather' or v.phase=='fight' or v.phase=='hold' then
        local team=self:crew(obj,v,100)
        for who in pairs(v.crew) do
            local p=getSceneObject(tonumber(who))
            if not self:ready(p,v.side) or not self:near(p,obj,100) then
                v.crew[who]=nil
                local active='VluTurf:'..who..':active'
                if readData(active)==SceneObject(obj):getObjectID() then deleteData(active) end
            end
        end
        if #team==0 then self:reset(obj,v,'The crew left, died, mounted or lost membership. Operation cancelled.')
        else
            for _,p in ipairs(team) do v.crew[id(p)].seconds=math.min(1200,v.crew[id(p)].seconds+5) end
            if v.phase=='hold' then
                local holding={}
                for _,p in ipairs(team) do if self:near(p,obj,30) and not CreatureObject(p):isInCombat() then holding[#holding+1]=p end end
                v.hold=#holding>0 and v.hold+5 or 0
                if v.hold>=D.hold then
                    local receipt=id(obj)..':'..v.generation
                    for _,p in ipairs(holding) do
                        if v.crew[id(p)].seconds>=30 then
                            writeStringSharedMemory(key(p,'award'),receipt..':'..v.side)
                            createEvent(1,self.screenplayName,'award',p,receipt..':'..v.side)
                        end
                    end
                    for who in pairs(v.crew) do local p=getSceneObject(tonumber(who));if p then deleteData(key(p,'active')) end end
                    v.owner=v.side;v.phase='controlled';v.untilAt=os.time()+D.control;v.crew={};v.rotation=v.rotation+1
                    SceneObject(obj):setCustomObjectName(D.sites[v.site].name..' - '..(v.side=='death_watch' and 'Death Watch' or 'Black Sun')..' Control')
                elseif v.hold>0 and v.hold%15==0 then
                    for _,p in ipairs(holding) do self:message(p,'Securing territory: '..v.hold..' / '..D.hold..' seconds.') end
                end
            end
            self:save(obj,v)
        end
    end
    createEvent(5000,self.screenplayName,'tick',obj,'')
end
function VluCriminalTurf:award(p,args)
    if not p or readStringSharedMemory(key(p,'award'))~=args then return end
    local anchor,gen,s=args:match('^(%d+):(%d+):([a-z_]+)$');if not anchor or not self:ready(p,s) or not self:eligible(p) then return end
    local obj=getSceneObject(tonumber(anchor));local v=obj and self:load(obj)
    if not v or v.phase~='controlled' or v.untilAt<=os.time() or v.generation~=tonumber(gen) or v.owner~=s or not self:near(p,obj,30) then return end
    local svc=service(s);if not svc:creditRoom(p,D.payout) then self:message(p,'Bank limit prevents payment. Make room, then Claim pending completion reward here before control expires.');return end
    local raw=readScreenPlayData(p,'VluTurf','reward');local previous=raw and raw~='' and Codec.decode(raw) or nil
    local day=math.floor(os.time()/86400)
    local record={pending=true,receipt=args,day=day,count=(previous and previous.day==day and previous.count or 0)+1,nextAt=os.time()+D.cooldown}
    -- Actor-bound callback consumes its single-use ticket before any grants.
    -- An interrupted delivery stays pending for staff reconciliation, never replay.
    writeScreenPlayData(p,'VluTurf','reward',assert(Codec.encode(record)))
    deleteStringSharedMemory(key(p,'award'))
    CreatureObject(p):addBankCredits(D.payout,true)
    if s=='black_sun' then svc:earn(p,D.merit)
    else
        svc:save(p,'merit',math.min(1000000,svc:value(p,'merit')+D.merit))
        svc:save(p,'trophies',math.min(10000,svc:value(p,'trophies')+2));svc:titles(p)
    end
    PlayerObject(CreatureObject(p):getPlayerObject()):increaseFactionStanding(s,D.standing)
    record.pending=false;writeScreenPlayData(p,'VluTurf','reward',assert(Codec.encode(record)))
    self:message(p,'Territory secured for 30 minutes! Earned 250,000 credits, 50 merit and 250 faction standing'..(s=='death_watch' and ', plus two war trophies.' or '.'))
end
function VluCriminalTurf:despawn(p)
    if p then deleteStringSharedMemory(key(p,'event'));SceneObject(p):destroyObjectFromWorld() end
end
VluCriminalTurfMenu={}
function VluCriminalTurfMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,'Death Watch Turf Operations')
    LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,'Black Sun Turf Operations')
end
function VluCriminalTurfMenu:handleObjectMenuSelect(obj,p,n)
    if obj and p and (n==20 or n==21) then
        createEvent(1,'VluCriminalTurf','showMenu',p,id(obj)..':'..(n==20 and 'death_watch' or 'black_sun'))
    end
    return 0
end
