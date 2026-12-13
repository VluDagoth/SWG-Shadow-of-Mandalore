local P=dofile("scripts/screenplays/vlu_hunter_policy.lua")
local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
VluHunterContracts=ScreenPlay:new {screenplayName="VluHunterContracts",routes={
    {name="Dune Syndicate Marshal",planet="tatooine",x=-2400,y=1800,credits=250000},
    {name="Marshland Weapons Broker",planet="rori",x=1900,y=-2400,credits=275000},
    {name="Forest Executioner",planet="endor",x=1600,y=2100,credits=300000},
    {name="Witchland Renegade",planet="dathomir",x=-1600,y=-2300,credits=350000},
}}
registerScreenPlay("VluHunterContracts",true)
local function id(p) return SceneObject(p):getObjectID() end
local function key(p,k) return "VluHunterContracts:"..string.format("%d",id(p))..":"..k end
local function token(p,s) return string.format("%d:%d",id(p),s.generation) end
function VluHunterContracts:start() end
function VluHunterContracts:message(p,t) VluHunterGuild:message(p,t) end
function VluHunterContracts:ready(p)
    return VluHunterGuild:ready(p) and SceneObject(p):getParentID()==0
end
function VluHunterContracts:save(p,s)
    writeScreenPlayData(p,self.screenplayName,"ledger",assert(Codec.encode(s)))
end
function VluHunterContracts:load(p)
    local raw=readScreenPlayData(p,self.screenplayName,"ledger")
    local s
    if raw and raw~="" then s=Codec.decode(raw)
    else s={
        route=0,stage=0,day=0,count=0,generation=0,started=0,expires=0,ready=0,
        waypoint=0,informant=0,quarry=0,mobs={},captured=0,pending=0} end
    if type(s)~="table" or type(s.mobs)~="table" then return end
    for _,k in ipairs({"route","stage","day","count","generation","started","expires","ready",
        "waypoint","informant","quarry","captured","pending"}) do
        if not P.integer(s[k],0,9007199254740991) then return end
    end
    if s.route>#self.routes or s.stage>6 or s.count>3 or s.captured>1 or s.pending>1 or
        s.generation>1000000 then return end
    if s.route~=0 and (s.count<1 or s.generation<1 or s.started<1 or
        s.expires~=s.started+3600) then return end
    local n=0
    for k,v in pairs(s.mobs) do
        if type(k)~="string" or not k:match("^%d+$") or v~=true then return end
        n=n+1
    end
    if n>4 then return end
    return s
end
function VluHunterContracts:owned(p,s,mob)
    return mob and readStringSharedMemory(key(mob,"owner"))==token(p,s)
end
function VluHunterContracts:liveOrPending(p,s,n)
    return self:owned(p,s,getSceneObject(n)) or
        readData(key(p,"pendingKill:"..string.format("%d",n)))==s.generation
end
function VluHunterContracts:point(s)
    local r=self.routes[s.route];if not r then return end
    local offsets={-240,-120,0,60,160,240,240}
    return r,r.x+offsets[s.stage+1],r.y
end
function VluHunterContracts:near(p,s,radius)
    local r,x,y=self:point(s)
    if not r or not self:ready(p) or SceneObject(p):getZoneName()~=r.planet then return false end
    local dx=SceneObject(p):getWorldPositionX()-x
    local dy=SceneObject(p):getWorldPositionY()-y
    return dx*dx+dy*dy<=radius*radius
end
function VluHunterContracts:waypoint(p,s)
    local ghost=CreatureObject(p):getPlayerObject();if not ghost then return end
    if s.waypoint~=0 then PlayerObject(ghost):removeWaypoint(s.waypoint,true);s.waypoint=0 end
    local r,x,y=self:point(s)
    if r then s.waypoint=PlayerObject(ghost):addWaypoint(r.planet,"Guild: "..r.name,
        "Follow this contract stage through your Hunter's Dossier.",x,y,WAYPOINTGREEN,true,true,0,0) or 0 end
    self:save(p,s)
end
function VluHunterContracts:remove(p,s,n)
    deleteData(key(p,"pendingKill:"..string.format("%d",n)))
    local mob=n~=0 and getSceneObject(n)
    if self:owned(p,s,mob) then
        deleteStringSharedMemory(key(mob,"owner"))
        if not AiAgent(mob):isPet() then SceneObject(mob):destroyObjectFromWorld() end
    end
end
function VluHunterContracts:close(p,s)
    self:remove(p,s,s.informant);self:remove(p,s,s.quarry)
    for n in pairs(s.mobs) do self:remove(p,s,tonumber(n)) end
    s.route=0;s.stage=0;s.mobs={};s.informant=0;s.quarry=0;s.generation=s.generation+1
    self:waypoint(p,s)
end
function VluHunterContracts:spawn(p,s,kind,x,y)
    local r=self.routes[s.route]
    local point=getSpawnPoint(r.planet,x,y,8,40,false);if not point then return end
    local mob=spawnMobile(r.planet,"vlu_hunter_"..kind,0,point[1],point[2],point[3],0,0)
    if not mob then return end
    writeStringSharedMemory(key(mob,"owner"),token(p,s))
    createEvent(math.max(1000,(s.expires-os.time())*1000),self.screenplayName,"expire",mob,"")
    if kind~="informant" then
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"killed",mob)
        AiAgent(mob):setDefender(p)
    end
    return mob
end
function VluHunterContracts:showMenu(p)
    if not self:ready(p) then self:message(p,"Use contracts outdoors, unmounted.");return end
    local s=self:load(p)
    if not s or s.pending~=0 then self:message(p,"Your contract settlement requires staff verification.");return end
    if s.route~=0 and os.time()>=s.expires then self:close(p,s) end
    -- A restarted server invalidates only the private encounter, never reissues
    -- a completed payout or resets the daily attempt allowance.
    if s.route~=0 and ((s.stage==1 and not self:owned(p,s,getSceneObject(s.informant))) or
        (s.stage==5 and not self:liveOrPending(p,s,s.quarry))) then
        self:close(p,s);self:message(p,"The private encounter expired; the attempt remains recorded.")
    end
    if s.stage==2 then
        for n in pairs(s.mobs) do
            if not self:liveOrPending(p,s,tonumber(n)) then
                self:close(p,s);self:message(p,"The escort encounter expired.");break
            end
        end
    end
    local serial=readData(key(p,"serial"))+1
    writeData(key(p,"serial"),serial);writeData(key(p,"expires"),os.time()+60)
    local rows={{"Mark current objective",1},{"Investigate / speak / disrupt / track",2},
        {"Capture weakened quarry (8m; 15% Health, or 20% with Capture Module)",3},
        {"Claim completed contract",4},{"Abandon contract",5}}
    for i,r in ipairs(self.routes) do rows[#rows+1]={"Begin "..r.name.." — "..r.planet,10+i} end
    for _,r in ipairs(rows) do r[2]=serial*100+r[2] end
    local names={"Investigate","Informant","Defeat escorts","Disrupt supplies","Track fugitive","Capture or eliminate","Claim reward"}
    LuaSuiManager():sendListBox(p,p,"Guild Contracts",
        "Three attempts per UTC day; one active contract; one-hour expiry. Private encounters grant no ordinary loot or XP. "..
        "Investigate the trail, approach your informant, defeat escorts, disrupt supplies, then track the fugitive. "..
        "Capture grants a 25% credit bonus. Only the hunter or their own pet may deliver the final blow; outside final blows invalidate the contract."..
        "\nStage: "..(s.route==0 and "None" or names[s.stage+1])..
        "\nReputation: 50 per completion; Guild marks: 10 (capture: 15).",
        2,"Cancel","","Choose",self.screenplayName,"selection",32,rows)
end
function VluHunterContracts:selection(p,sui,event,index)
    if not self:ready(p) or not sui or tonumber(event)~=0 or LuaSuiBox(sui):getUsingObject()~=p then return end
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if not P.integer(n,0,box:getMenuSize()-1) or readData(key(p,"expires"))<os.time() then return end
    local value=box:getMenuObjectID(n);local serial=readData(key(p,"serial"))
    if math.floor(value/100)~=serial then return end
    deleteData(key(p,"expires"))
    createEvent(1,self.screenplayName,"action",p,tostring(value-serial*100))
end
function VluHunterContracts:action(p,arg)
    if not self:ready(p) then return end
    local s=self:load(p);local a=tonumber(arg)
    if not s or s.pending~=0 then return end
    if s.route~=0 and os.time()>=s.expires then self:close(p,s);return end
    if a==5 then self:close(p,s);return end
    if a==1 then self:waypoint(p,s);return end
    if a==3 and s.stage==5 then
        local mob=getSceneObject(s.quarry)
        if self:near(p,s,120) and self:owned(p,s,mob) and
            CreatureObject(p):canCaptureHunterQuarry(mob) then
            s.stage=6;s.captured=1;self:save(p,s)
            self:remove(p,s,s.quarry);self:message(p,"Quarry captured. Leave combat and claim through the Dossier.")
        end
        return
    end
    if CreatureObject(p):isInCombat() then return end
    if a and a>=11 and a<=14 then
        local day=math.floor(os.time()/86400)
        if s.route~=0 or s.day>day then return end
        if s.day~=day then s.day=day;s.count=0 end
        if s.count>=3 or s.generation>=1000000 then return end
        s.route=a-10;s.stage=0;s.count=s.count+1;s.generation=s.generation+1
        s.started=os.time();s.expires=os.time()+3600;s.ready=0;s.captured=0
        self:waypoint(p,s);return
    end
    if a==4 and s.stage==6 then self:claim(p,s);return end
    if a~=2 or not self:near(p,s,48) then return end
    local r=self.routes[s.route]
    if s.stage==0 then
        local mob=self:spawn(p,s,"informant",r.x-120,r.y);if not mob then return end
        s.informant=id(mob);s.stage=1;self:waypoint(p,s)
        self:message(p,"The trail identifies a Guild informant. Approach them to obtain the escort route.")
    elseif s.stage==1 then
        local informant=getSceneObject(s.informant)
        if not self:owned(p,s,informant) or not SceneObject(p):isInRangeWithObject(informant,12) then return end
        self:remove(p,s,s.informant);s.informant=0;s.stage=2
        for i=1,2 do
            local mob=self:spawn(p,s,"escort",r.x+(i-1)*15,r.y)
            if not mob then self:close(p,s);return end
            s.mobs[string.format("%d",id(mob))]=true
        end
        self:waypoint(p,s);self:message(p,"Two escorts protect the fugitive's supply route. Defeat both.")
    elseif s.stage==3 then
        if s.ready==0 then
            s.ready=os.time()+30;self:save(p,s)
            self:message(p,"Disrupting supplies takes 30 seconds. Return to this point to finish.")
        elseif os.time()>=s.ready then
            s.stage=4;s.ready=os.time()+30;self:waypoint(p,s)
            self:message(p,"Supplies disabled. Reach the new marker and resolve the fugitive's trail.")
        end
    elseif s.stage==4 and os.time()>=s.ready then
        local mob=self:spawn(p,s,"quarry",r.x+240,r.y);if not mob then return end
        s.quarry=id(mob);s.stage=5;self:waypoint(p,s)
        createEvent(20000,self.screenplayName,"warning",mob,"")
        self:message(p,"Quarry located. Move when warned of a reinforcement signal lock; capture at 15% Health (20% with Capture Module) or eliminate.")
    end
end
function VluHunterContracts:killed(mob,killer)
    if not mob then return 1 end
    local t=readStringSharedMemory(key(mob,"owner")) or ""
    deleteStringSharedMemory(key(mob,"owner"))
    local owner,generation=t:match("^(%d+):(%d+)$");local p=owner and getSceneObject(tonumber(owner))
    if killer and not SceneObject(killer):isPlayerCreature() then
        killer=SceneObject(killer):isCreatureObject() and CreatureObject(killer):getOwner() or nil
    end
    if p then
        writeData(key(p,"pendingKill:"..string.format("%d",id(mob))),tonumber(generation))
        createEvent(1,self.screenplayName,"credit",p,string.format("%s:%d:%d",
            generation,id(mob),killer and id(killer) or 0))
    end
    return 1
end
function VluHunterContracts:credit(p,arg)
    if not self:ready(p) then return end
    local generation,mob,killer=arg:match("^(%d+):(%d+):(%d+)$")
    if not generation then return end
    deleteData(key(p,"pendingKill:"..mob))
    local s=self:load(p)
    if not s or s.generation~=tonumber(generation) or s.expires<=os.time() or
        not (s.stage==2 and s.mobs[mob] or s.stage==5 and s.quarry==tonumber(mob)) then return end
    if tonumber(killer)~=id(p) or not self:near(p,s,160) then self:close(p,s);return end
    if s.stage==2 then
        s.mobs[mob]=nil
        if next(s.mobs)==nil then s.stage=3;s.ready=0;self:waypoint(p,s) end
    else s.stage=6;self:message(p,"Fugitive eliminated. Leave combat and claim through your Dossier.") end
    self:save(p,s)
end
function VluHunterContracts:warning(mob)
    if not mob or CreatureObject(mob):isDead() then return end
    local t=readStringSharedMemory(key(mob,"owner")) or ""
    local owner,generation=t:match("^(%d+):(%d+)$");local p=owner and getSceneObject(tonumber(owner))
    local s=p and self:load(p)
    if not s or s.stage~=5 or s.generation~=tonumber(generation) or s.quarry~=id(mob) or
        not self:near(p,s,160) then return end
    self:message(p,"The fugitive is locking your position for reinforcements. Move at least 10 meters within five seconds!")
    local x=SceneObject(p):getWorldPositionX();local y=SceneObject(p):getWorldPositionY()
    createEvent(5000,self.screenplayName,"barrage",mob,tostring(x)..":"..tostring(y))
end
function VluHunterContracts:barrage(mob,arg)
    if not mob or CreatureObject(mob):isDead() then return end
    local t=readStringSharedMemory(key(mob,"owner")) or ""
    local owner,generation=t:match("^(%d+):(%d+)$");local p=owner and getSceneObject(tonumber(owner))
    local s=p and self:load(p);local x,y=arg:match("^([^:]+):([^:]+)$")
    if not s or s.stage~=5 or s.generation~=tonumber(generation) or s.quarry~=id(mob) or
        not self:near(p,s,160) or not tonumber(x) or not tonumber(y) then return end
    local dx=SceneObject(p):getWorldPositionX()-tonumber(x)
    local dy=SceneObject(p):getWorldPositionY()-tonumber(y)
    if dx*dx+dy*dy<100 then
        -- Reinforcements punish standing still without scripted unavoidable
        -- damage or bypassing ordinary combat protection.
        local r=self.routes[s.route];local n=0;for _ in pairs(s.mobs) do n=n+1 end
        if n<2 then
            local add=self:spawn(p,s,"escort",r.x+240,r.y)
            if add then s.mobs[string.format("%d",id(add))]=true;self:save(p,s) end
        end
        self:message(p,"Your stationary signal drew a reinforcement escort.")
    end
    createEvent(20000,self.screenplayName,"warning",mob,"")
end
function VluHunterContracts:claim(p,s)
    if not self:near(p,s,160) or os.time()-s.started<120 then return end
    local rep=P.number(readScreenPlayData(p,"VluHunterGuild","rep"),0,10000)
    local marks=P.number(readScreenPlayData(p,"VluHunterGuild","marks"),0,1000000)
    if not rep or not marks then return end
    local pay=math.floor(self.routes[s.route].credits*(s.captured==1 and 1.25 or 1))
    local bank=CreatureObject(p):getBankCredits()
    if bank<0 or bank+pay>2000000000 then self:message(p,"Make room in your bank balance before claiming.");return end
    -- Crash interruption leaves a reviewable pending record, never a replayable
    -- claim. Do not auto-clear an unsettled record after reconnect.
    s.pending=1;self:save(p,s)
    CreatureObject(p):addBankCredits(pay,true)
    writeScreenPlayData(p,"VluHunterGuild","rep",math.min(10000,rep+50))
    writeScreenPlayData(p,"VluHunterGuild","marks",math.min(1000000,marks+(s.captured==1 and 15 or 10)))
    writeScreenPlayData(p,"VluHunterGuild","completedRoute"..s.route,1)
    self:close(p,s);s.pending=0;self:save(p,s)
    self:message(p,"Contract settled: "..pay.." credits, 50 reputation and Guild marks.")
end
function VluHunterContracts:expire(mob)
    if mob then
        deleteStringSharedMemory(key(mob,"owner"))
        if not AiAgent(mob):isPet() then SceneObject(mob):destroyObjectFromWorld() end
    end
end
