local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
VluBeastHunts=ScreenPlay:new {screenplayName="VluBeastHunts",
    routes={
        {name="Scarred Rancor",species="rancor",planet="dathomir",x=1800,y=-2200,
            clue="Broken branches and deep claw marks lead toward a sheltered clearing."},
        {name="Silvercrest Gurreck",species="gurreck",planet="endor",x=-1400,y=1700,
            clue="Pale fur catches on low branches; fresh tracks circle the clearing."},
        {name="Ironhide Dewback",species="dewback",planet="tatooine",x=-2200,y=-1800,
            clue="Heavy scales and broad tracks mark a route through the dunes."},
        {name="Stormwing Peko Peko",species="peko",planet="naboo",x=1700,y=-1500,
            clue="Large feathers and disturbed nesting grass reveal the flock's trail."},
    }}
registerScreenPlay("VluBeastHunts",true)
local function id(p) return SceneObject(p):getObjectID() end
local function key(p,k) return "VluBeastHunts:"..string.format("%d",id(p))..":"..k end
function VluBeastHunts:start() end
function VluBeastHunts:ready(p)
    if p==nil or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost and PlayerObject(ghost):isOnline() and
        CreatureObject(p):hasSkill("outdoors_creaturehandler_master") and
        not CreatureObject(p):isDead() and not CreatureObject(p):isIncapacitated() and
        SceneObject(p):getParentID()==0 and not CreatureObject(p):isRidingMount()
end
function VluBeastHunts:message(p,t) if p then CreatureObject(p):sendSystemMessage("Beast Hunt: "..t) end end
function VluBeastHunts:save(p,s) writeScreenPlayData(p,self.screenplayName,"ledger",assert(Codec.encode(s))) end
function VluBeastHunts:load(p)
    local raw=readScreenPlayData(p,self.screenplayName,"ledger")
    local s
    if raw and raw~="" then s=Codec.decode(raw)
    else s={route=0,stage=0,day=0,ready=0,started=0,waypoint=0,mob=0,generation=0} end
    if type(s)~="table" then return end
    for _,k in ipairs({"route","stage","day","ready","started","waypoint","mob","generation"}) do
        if type(s[k])~="number" or s[k]~=math.floor(s[k]) then return end
    end
    if s.route<0 or s.route>#self.routes or s.stage<0 or s.stage>4 or s.generation<0 or
        s.generation>1000000 or s.day<0 or s.started<0 or s.ready<0 or s.waypoint<0 or s.mob<0 then return end
    return s
end
function VluBeastHunts:waypoint(p,s)
    local ghost=CreatureObject(p):getPlayerObject();if not ghost then return end
    if s.waypoint~=0 then PlayerObject(ghost):removeWaypoint(s.waypoint,true);s.waypoint=0 end
    local r=self.routes[s.route]
    if r then
        local offset=s.stage==0 and -180 or s.stage==1 and 180 or 0
        s.waypoint=PlayerObject(ghost):addWaypoint(r.planet,r.name.." Trail",r.clue,r.x+offset,r.y,
            WAYPOINTGREEN,true,true,0,0) or 0
    end
    self:save(p,s)
end
function VluBeastHunts:at(p,s,radius)
    local r=self.routes[s.route];if not r or not self:ready(p) or SceneObject(p):getZoneName()~=r.planet then return false end
    local offset=s.stage==0 and -180 or s.stage==1 and 180 or 0
    local dx=SceneObject(p):getWorldPositionX()-r.x-offset
    local dy=SceneObject(p):getWorldPositionY()-r.y
    return dx*dx+dy*dy<=radius*radius
end
function VluBeastHunts:showMenu(p)
    if not self:ready(p) then self:message(p,"Master Creature Handler and outdoor, unmounted access required.");return end
    local s=self:load(p);if not s then self:message(p,"Your hunt ledger needs staff verification.");return end
    if s.stage==3 then
        local mob=getSceneObject(s.mob)
        local token=mob and readStringSharedMemory(key(mob,"owner")) or ""
        if token~=string.format("%d:%d",id(p),s.generation) then
            s.stage=2;s.mob=0;self:save(p,s)
            self:message(p,"The previous guardian encounter ended. Return to the den clearing to retry within your original one-hour hunt.")
        end
    end
    local serial=readData(key(p,"serial"))+1
    writeData(key(p,"serial"),serial);writeData(key(p,"expires"),os.time()+60)
    local options={{"Mark current trail",1},{"Inspect tracks / prepare bait / face the guardian",2},
        {"Finish the encounter and reveal the young companion",3},{"Abandon current hunt",4}}
    for i,r in ipairs(self.routes) do options[#options+1]={"Begin "..r.name.." hunt ("..r.planet..")",10+i} end
    for _,r in ipairs(options) do r[2]=serial*100+r[2] end
    LuaSuiManager():sendListBox(p,p,"Legendary Taming Hunts",
        "One hunt attempt per UTC day. Follow two trail clues, prepare bait, then survive and defeat the den guardian. "..
        "The encounter must last at least 45 seconds. No world boss is tamed; successful hunters reveal a young variant. "..
        "Use ordinary Tame afterward; your real control capacity still applies. The young creature remains for ten minutes."..
        "\nCurrent stage: "..s.stage.."\nBait preparation requires a full minute at the second clue; the entire hunt expires after one hour.",
        2,"Cancel","","Choose",self.screenplayName,"selection",32,options)
end
function VluBeastHunts:selection(p,sui,event,index)
    if not self:ready(p) or not sui or tonumber(event)~=0 or LuaSuiBox(sui):getUsingObject()~=p then return end
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if not n or n~=math.floor(n) or n<0 or n>=box:getMenuSize() or readData(key(p,"expires"))<os.time() then return end
    local value=box:getMenuObjectID(n);local serial=readData(key(p,"serial"))
    if math.floor(value/100)~=serial then return end
    deleteData(key(p,"expires"))
    createEvent(1,self.screenplayName,"action",p,tostring(value-serial*100))
end
function VluBeastHunts:close(p,s)
    local mob=getSceneObject(s.mob)
    if mob and readStringSharedMemory(key(mob,"owner"))==string.format("%d:%d",id(p),s.generation) and
        not AiAgent(mob):isPet() then
        deleteStringSharedMemory(key(mob,"owner"))
        SceneObject(mob):destroyObjectFromWorld()
    end
    s.route=0;s.stage=0;s.mob=0;s.generation=s.generation+1;self:waypoint(p,s)
end
function VluBeastHunts:action(p,arg)
    if not self:ready(p) then return end
    local s=self:load(p);if not s then return end
    if s.route~=0 and os.time()-s.started>3600 then self:close(p,s);return end
    local action=tonumber(arg)
    if action==4 then self:close(p,s);return end
    if action==1 then self:waypoint(p,s);return end
    if CreatureObject(p):isInCombat() then self:message(p,"Finish combat before interacting with the trail.");return end
    if action and action>=11 and action<=14 then
        if s.route~=0 or s.day==math.floor(os.time()/86400) then return end
        s.route=action-10;s.stage=0;s.started=os.time();s.day=math.floor(os.time()/86400)
        s.generation=s.generation+1;self:waypoint(p,s);return
    end
    if not self:at(p,s,48) then self:message(p,"Reach the marked trail point first.");return end
    if action==2 and s.stage==0 then
        s.stage=1;s.ready=os.time()+60;self:waypoint(p,s);self:message(p,self.routes[s.route].clue)
    elseif action==2 and s.stage==1 then
        if os.time()<s.ready then self:message(p,"Allow one minute to prepare the local bait.");return end
        s.stage=2;self:waypoint(p,s);self:message(p,"Bait prepared. Follow the marker to the den clearing.")
    elseif action==2 and s.stage==2 then
        local r=self.routes[s.route]
        local point=getSpawnPoint(r.planet,r.x,r.y,8,48,false);if not point then return end
        local mob=spawnMobile(r.planet,"vlu_beast_hunt_trial_"..r.species,0,point[1],point[2],point[3],0,0)
        if not mob then return end
        s.mob=id(mob);s.stage=3;s.ready=os.time()+45;self:save(p,s)
        writeStringSharedMemory(key(mob,"owner"),string.format("%d:%d",id(p),s.generation))
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"killed",mob)
        createEvent(600000,self.screenplayName,"expire",mob,"")
        AiAgent(mob):setDefender(p)
        self:message(p,"The den guardian challenges you. Defeat it and survive at least 45 seconds before returning to the trail.")
    elseif action==3 and s.stage==4 then
        if os.time()<s.ready then return end
        local r=self.routes[s.route];local point=getSpawnPoint(r.planet,r.x,r.y,8,48,false);if not point then return end
        -- Reserve completion before spawning to prevent menu replay duplicates.
        self:close(p,s)
        local baby=spawnMobile(r.planet,"vlu_beast_hunt_young_"..r.species,0,point[1],point[2],point[3],0,0)
        if baby and prepareVluHuntCompanion(baby) then
            writeStringSharedMemory("VluBeastHuntClaim:"..string.format("%d",id(baby)),string.format("%d",id(p)))
            createEvent(600000,self.screenplayName,"expire",baby,"")
            self:message(p,"A young "..r.name.." emerges. Approach and use Tame; call/store capacity and ordinary taming rules remain.")
        elseif baby then SceneObject(baby):destroyObjectFromWorld() end
    end
end
function VluBeastHunts:killed(mob,killer)
    if not mob then return 1 end
    local token=readStringSharedMemory(key(mob,"owner")) or ""
    deleteStringSharedMemory(key(mob,"owner"))
    local owner,generation=token:match("^(%d+):(%d+)$")
    local p=owner and getSceneObject(tonumber(owner))
    if killer and not SceneObject(killer):isPlayerCreature() then
        killer=SceneObject(killer):isCreatureObject() and CreatureObject(killer):getOwner() or nil
    end
    if p then createEvent(1,self.screenplayName,"credit",p,(generation or "0")..":"..
        string.format("%d:%d",id(mob),killer and id(killer) or 0)) end
    return 1
end
function VluBeastHunts:credit(p,arg)
    if not self:ready(p) then return end
    local gen,mob,killer=arg:match("^(%d+):(%d+):(%d+)$");local s=self:load(p)
    if not s or s.generation~=tonumber(gen) or s.stage~=3 or s.mob~=tonumber(mob) then return end
    if tonumber(killer)~=id(p) or not self:at(p,s,160) then self:close(p,s);return end
    s.stage=4;self:save(p,s);self:message(p,"Guardian defeated. Survive the encounter timer, then reveal the companion through the hunt journal.")
end
function VluBeastHunts:expire(mob)
    if mob then
        deleteStringSharedMemory(key(mob,"owner"))
        deleteStringSharedMemory("VluBeastHuntClaim:"..string.format("%d",id(mob)))
        if not AiAgent(mob):isPet() then SceneObject(mob):destroyObjectFromWorld() end
    end
end
