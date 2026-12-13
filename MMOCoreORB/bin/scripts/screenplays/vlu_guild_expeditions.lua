-- Guild field campaigns: explicit enrollment, frozen crew, shared objectives,
-- and durable whole-crew stage receipts. Not enabled in runtime loaders yet.
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local P=dofile("scripts/screenplays/vlu_adventure_policy.lua")
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local W=dofile("scripts/screenplays/vlu_adventure_world_policy.lua")
local WA=dofile("scripts/screenplays/vlu_adventure_world_adapter.lua")
local Underworld=dofile("scripts/screenplays/vlu_underworld_rules.lua")
VluGuildExpeditions=VluExcavation:new{screenplayName="VluGuildExpeditions",routeId="guild",
    label="Guild Campaign",fieldMenu="VluGuildExpeditionMenu"}
registerScreenPlay("VluGuildExpeditions",false)
function VluGuildExpeditions:admitPlanet(zone) return Underworld:planetAllowed(zone) end
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function size(t) local n=0;for _ in pairs(t) do n=n+1 end;return n end
local function pointValid(zone,at)
    if type(at)~="table" or #at~=3 then return false end
    for _,n in ipairs(at) do if type(n)~="number" or n~=n or math.abs(n)>8192 then return false end end
    return not (at[1]==0 and at[2]==0 and at[3]==0) and
        getCityRegionAt(zone,at[1],at[3])==nil and getPlayerCitySpawnStatus(zone,at[1],at[3])==0
end
function VluGuildExpeditions:start()
    if getSceneObject(readData(self:worldKey("controller"))) then return end
    VluExcavation:start()
    local anchor=getSceneObject(readData("VluAdventureWilderness:controller"))
    if not anchor then return end
    -- The persistent boot counter cannot collide if ephemeral object IDs are
    -- reused after a crash. Initialize once before admitting any participants.
    local backend=WA.native(nil);local raw=backend:readWorld()
    if raw==nil then printLuaError("Vlu guild expeditions: durable world journal unavailable; entry remains disabled");return end
    local old=raw~="" and W:decode(raw,C) or nil
    if raw~="" and not old then printLuaError("Vlu guild expeditions: invalid world journal retained for verification");return end
    local boot=old and tonumber(old.boot) or 0
    if not boot or boot>=1000000000 then return end
    local initialized,why=WA.initialize(backend,C,string.format("%d",boot+1))
    if not initialized then
        local attempt=readData(self:worldKey("startAttempts"))+1
        writeData(self:worldKey("startAttempts"),attempt)
        if why=="retry" and attempt<30 then createEvent(2000,self.screenplayName,"start",anchor,"")
        else printLuaError("Vlu guild expeditions: startup checkpoint incomplete; entry remains disabled") end
        return
    end
    VluExcavation.start(self)
end
function VluGuildExpeditions:load()
    local s=VluExcavation.load(self);if not s then return nil end
    for _,r in pairs(s.runs) do
        if not ({gather=true,preparing=true,active=true})[r.phase] or type(r.members)~="table" or
            size(r.members)<1 or size(r.members)>8 or type(r.guild)~="string" or not r.guild:match("^[1-9]%d*$") or
            type(r.prepared)~="table" or type(r.journals)~="table" then return nil end
        for owner,present in pairs(r.members) do
            if type(owner)~="string" or not owner:match("^[1-9]%d*$") or present~=true then return nil end
        end
    end
    return s
end
function VluGuildExpeditions:queue(method,p,obj)
    if method=="launch" or method=="join" then
        local anchor=getSceneObject(readData(self:worldKey("controller")))
        if not anchor or not p or not obj then return false end
        createEvent(1,self.screenplayName,method,anchor,id(p)..":"..id(obj));return true
    end
    return VluExcavation.queue(self,method,p,obj)
end
function VluGuildExpeditions:enrolled(s,owner)
    for _,r in pairs(s.runs) do if r.members[owner] then return true end end
    return false
end
function VluGuildExpeditions:request(anchor,args)
    local owner=args:match("^(%d+):0$");local p=owner and getSceneObject(owner)
    if not self:ready(p) or CreatureObject(p):isInCombat() then return end
    local guild=readVluAdventureGuild(p)
    if not guild then self:message(p,"Join a guild before establishing a campaign. At least two guild members must enroll at the muster map.");return end
    local state=self:load();if not state or self:enrolled(state,owner) then return end
    local backend=A.native(p);local j=backend and A.load(backend,owner,C)
    local world=WA.load(WA.native(p),C)
    if not j or not world or world.claims[owner] or j.active or j.escape or
        (j.cooldowns.guild or 0)>os.time() then self:message(p,"Finish or recover your previous expedition first, and check your campaign cooldown.");return end
    local zone=SceneObject(p):getZoneName()
    if not self:admitPlanet(zone) or size(state.runs)>=16 then return end
    local at=getSpawnPoint(zone,SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY(),200,400,false)
    if not pointValid(zone,at) or not self:siteAvailable(zone,at[1],at[3]) then
        self:message(p,"No safe campaign site was found. Try another wilderness area.");return
    end
    local console=self:spawnObjective(owner,{planet=zone,stage=1,generation="gather"},at[1],at[2],at[3],0)
    if not console then return end
    local generation="gather:"..id(console)
    TangibleObject(console):setLuaStringData("vlu_excavation_generation",generation)
    state.runs[owner]={planet=zone,generation=generation,run=0,stage=1,
        deadline=os.time()+180,console=id(console),mobs={},kills=0,channel=0,closing=false,
        phase="gather",guild=guild,members={[owner]=true},prepared={},journals={}}
    if not self:save(state) then SceneObject(console):destroyObjectFromWorld();return end
    local ghost=CreatureObject(p):getPlayerObject()
    local wp=PlayerObject(ghost):addWaypoint(zone,"Guild Campaign Assembly","Enroll two to eight guild members here within three minutes.",
        at[1],at[3],WAYPOINTGREEN,true,true,0,0)
    if wp then writeScreenPlayData(p,self.screenplayName,"waypoint",string.format("%d",wp)) end
    self:message(p,"A campaign assembly point is marked. Bring two to eight guild members to its muster map; each member must choose Join before you launch.")
end
function VluGuildExpeditions:join(_,args)
    local actor,object=args:match("^(%d+):(%d+)$")
    local p=actor and getSceneObject(actor);local console=object and getSceneObject(object)
    if not self:near(p,console,8) or CreatureObject(p):isInCombat() then return end
    local state=self:load();if not state or self:enrolled(state,actor) then return end
    local captain=TangibleObject(console):getLuaStringData("vlu_excavation_owner")
    local r=state.runs[captain]
    if not r or r.closing or r.phase~="gather" or r.console~=object or size(r.members)>=8 or
        os.time()>=r.deadline or readVluAdventureGuild(p)~=r.guild then return end
    local backend=A.native(p);local j=backend and A.load(backend,actor,C)
    local world=WA.load(WA.native(p),C)
    if not j or not world or j.active or j.escape or world.claims[actor] or (j.cooldowns.guild or 0)>os.time() then return end
    r.members[actor]=true;self:save(state)
    self:message(p,"You enrolled in this guild campaign. Stay within one hundred metres of the active field objective; no PvP status is changed.")
end
function VluGuildExpeditions:present(owner,r,radius)
    local p=getSceneObject(owner);local console=getSceneObject(r.console)
    return self:near(p,console,radius) and readVluAdventureGuild(p)==r.guild
end
function VluGuildExpeditions:launch(_,args)
    local owner,object=args:match("^(%d+):(%d+)$")
    local state=self:load();local r=state and state.runs[owner]
    if not r or r.phase~="gather" or r.closing or r.console~=object or size(r.members)<2 or os.time()>=r.deadline then return end
    if not self:present(owner,r,8) then return end
    local now=os.time();local journals={}
    for member in pairs(r.members) do
        if not self:present(member,r,40) or CreatureObject(getSceneObject(member)):isInCombat() then return end
        local backend=A.native(getSceneObject(member));local j=backend and A.load(backend,member,C)
        local preview=j and P:start(j,C,"guild",{now=now,generation="1:1",roster=r.members,guild=r.guild,guildVerified=true})
        if not preview then return end
        journals[member]=preview.active.id
    end
    local world,generation=WA.transition(WA.native(nil),C,"register","guild",journals,{now=now,guild=r.guild,guildVerified=true})
    if not world then return end
    r.phase="preparing";r.generation=generation;r.journals=journals;r.run=journals[owner]
    r.started=now;r.deadline=now+self:route().duration;r.prepareDeadline=now+90
    TangibleObject(getSceneObject(r.console)):setLuaStringData("vlu_excavation_generation",generation)
    self:save(state)
end
function VluGuildExpeditions:stageEntered(owner,r)
    r.proven=0;r.holdUntil=0
    if r.stage==1 then
        local console=getSceneObject(r.console);if not console then return false end
        local x,y=SceneObject(console):getWorldPositionX(),SceneObject(console):getWorldPositionY()
        local at=getSpawnPoint(r.planet,x,y,12,20,false)
        if not pointValid(r.planet,at) then return false end
        local tent=spawnSceneObject(r.planet,"object/tangible/camp/vlu_adventure_field_tent.iff",at[1],at[2],at[3],0,0)
        if not tent then return false end
        r.mobs[id(tent)]=true
        TangibleObject(tent):setLuaStringData("vlu_excavation_generation",r.generation)
        SceneObject(tent):setContainerInheritPermissionsFromParent(false)
        for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
            SceneObject(tent):clearContainerDefaultAllowPermission(permission)
            SceneObject(tent):setContainerDefaultDenyPermission(permission)
        end
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluGuildExpeditions:enemyTemplate() return "vlu_nemesis_guard" end
function VluGuildExpeditions:pulse(owner,r)
    if r.phase=="gather" then return true end
    if r.phase=="preparing" then
        if os.time()>=r.prepareDeadline then return false end
        for member in pairs(r.members) do
            if not self:present(member,r,40) then return false end
            if not r.prepared[member] then
                local p=getSceneObject(member);local backend=A.native(p);local j,raw=A.load(backend,member,C)
                if not j then return false end
                if j.active and j.active.id==r.journals[member] and j.active.generation==r.generation then
                    r.prepared[member]=true
                elseif not j.active and j.sequence+1==r.journals[member] then
                    local n=P:start(j,C,"guild",{now=r.started,generation=r.generation,roster=r.members,guild=r.guild,guildVerified=true})
                    if not n then return false end
                    if backend:commit(raw,assert(P:encode(n,C))) then r.prepared[member]=true else return true end
                else return false end
            end
        end
        r.phase="active"
        return self:stageEntered(owner,r)
    end
    if (r.proven or 0)>0 then return os.time()<r.proven+90 end
    local present=true
    for member in pairs(r.members) do if not self:present(member,r,100) then present=false end end
    if not present then
        r.channel=0;r.holdUntil=0
        if not r.absentSince or r.absentSince==0 then r.absentSince=os.time() end
        return os.time()<r.absentSince+90
    end
    r.absentSince=0
    if r.stage==3 and (not r.holdUntil or r.holdUntil==0) then r.holdUntil=os.time()+180 end
    return true
end
function VluGuildExpeditions:canUse(owner,r)
    if r.phase~="active" then return false end
    if (r.proven or 0)>0 then return true end
    for member in pairs(r.members) do if not self:present(member,r,100) then return false end end
    return r.stage~=3 or (r.holdUntil and r.holdUntil>0 and os.time()>=r.holdUntil)
end
function VluGuildExpeditions:channelSeconds(r)
    return r.stage==3 and 0 or VluExcavation.channelSeconds(self,r)
end
function VluGuildExpeditions:use(anchor,args)
    local actor,object=args:match("^(%d+):(%d+)$")
    local p=actor and getSceneObject(actor);local console=object and getSceneObject(object)
    if not self:near(p,console,8) then return end
    local captain=TangibleObject(console):getLuaStringData("vlu_excavation_owner")
    local state=self:load();local r=state and state.runs[captain]
    -- One captain drives channels; everyone must have explicitly enrolled and
    -- remain present. This avoids substituting a distant captain for an actor.
    if not r or actor~=captain then return end
    VluExcavation.use(self,anchor,args)
end
function VluGuildExpeditions:credit(_,args)
    local owner,run,mob,killer,stage=args:match("^(%d+):(%d+):(%d+):(%d+):(%d+)$")
    local state=self:load();local r=state and state.runs[owner]
    if not r or r.phase~="active" or r.closing or r.stage~=tonumber(stage) or r.run~=tonumber(run) or r.mobs[mob]~=false then return end
    if not r.members[killer] or not self:present(killer,r,100) then r.closing=true
    else r.mobs[mob]=true;r.kills=r.kills+1 end
    self:save(state)
end
function VluGuildExpeditions:advance(owner,r,evidence)
    local world=WA.load(WA.native(nil),C);if not world then return nil end
    local running=world.runs[r.generation]
    if running and running.stage==r.stage then
        if not self:canUse(owner,r) then return nil end
        world=WA.transition(WA.native(nil),C,"prove",r.generation,evidence)
        if not world then return nil end
    elseif running and running.stage~=r.stage+1 then return nil end
    if not r.proven or r.proven==0 then r.proven=os.time() end
    local captainJournal;local allReady=true
    for member in pairs(r.members) do
        local p=getSceneObject(member);local backend=p and A.native(p)
        local j=backend and A.load(backend,member,C)
        if j and world.claims[member] then j=WA.claim(WA.native(p),C,member) end
        local nextStage=j and j.active and j.active.id==r.journals[member] and j.active.generation==r.generation and j.active.stage==r.stage+1
        local completed=j and j.finished and j.finished.id==r.journals[member] and j.finished.generation==r.generation and j.finished.route=="guild"
        -- A busy/offline member retains their durable claim but must not starve
        -- other members merely because Lua enumerated that member first.
        if not nextStage and not completed then allReady=false end
        if member==owner then captainJournal=j end
    end
    return allReady and captainJournal or nil
end
function VluGuildExpeditions:cleanupJournal(owner,r)
    local world=WA.load(WA.native(nil),C)
    if not world then return false end
    if world.runs[r.generation] then
        world=WA.transition(WA.native(nil),C,"close",r.generation)
        if not world then return false end
    end
    for member in pairs(r.members) do
        local p=getSceneObject(member)
        if p and world.claims[member] then WA.claim(WA.native(p),C,member) end
        local current=WA.load(WA.native(nil),C)
        if not current then return false end
        if not current.claims[member] then
            VluExcavation.cleanupJournal(self,member,{run=r.journals[member] or 0,generation=r.generation})
        end
    end
    return true
end
VluGuildExpeditionMenu={}
function VluGuildExpeditionMenu:fillObjectMenuResponse(obj,response,p)
    if not obj or not p then return end
    local owner=TangibleObject(obj):getLuaStringData("vlu_excavation_owner")
    if owner==id(p) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,"Launch guild campaign")
        LuaObjectMenuResponse(response):addRadialMenuItem(21,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
        LuaObjectMenuResponse(response):addRadialMenuItem(22,3,"Abandon guild campaign")
    else LuaObjectMenuResponse(response):addRadialMenuItem(23,3,"Join this guild campaign") end
end
function VluGuildExpeditionMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or not VluGuildExpeditions:near(p,obj,8) then return 0 end
    local captain=TangibleObject(obj):getLuaStringData("vlu_excavation_owner")
    if selection==23 then VluGuildExpeditions:queue("join",p,obj)
    elseif captain==id(p) then
        local method=({[20]="launch",[21]="use",[22]="cancel"})[selection]
        if method then VluGuildExpeditions:queue(method,p,obj) end
    end
    return 0
end
