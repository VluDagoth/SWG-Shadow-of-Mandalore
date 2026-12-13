-- One journal owner per convoy. All couriers are encounter-owned NPCs: no
-- player vehicle, faction flag, inventory or unrelated caravan is modified.
local Policy=dofile("scripts/screenplays/vlu_living_convoy_policy.lua")
local factions={"imperial","rebel","black_sun","death_watch"}
local names={imperial="Imperial",rebel="Rebel",black_sun="Black Sun",death_watch="Death Watch"}
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function pack(at) return {x=string.format("%.3f",at[1]),z=string.format("%.3f",at[2]),y=string.format("%.3f",at[3])} end
local function unpackPoint(at) return {tonumber(at.x),tonumber(at.z),tonumber(at.y)} end
local function point(zone,at)
    if type(at)~="table" or #at~=3 then return false end
    for _,n in ipairs(at) do if type(n)~="number" or n~=n or math.abs(n)>7900 then return false end end
    return getCityRegionAt(zone,at[1],at[3])==nil and getPlayerCitySpawnStatus(zone,at[1],at[3])==0
end
VluMovingConvoys=VluExcavation:new{fieldMenu="VluAdventureInteriorMenu"}
function VluMovingConvoys:admitPlanet(zone)
    return ({tatooine=true,lok=true,mandalore=true,chandrila=true,corellia=true,naboo=true})[zone]==true
end
function VluMovingConvoys:stageEntered(owner,r)
    local console=getSceneObject(r.console);if not console then return false end
    local faction=factions[1+(math.floor(os.time()/86400)+tonumber(owner:sub(-4)))%4]
    r.convoy=Policy:new(r.generation,faction,4,4,os.time())
    r.convoy=Policy:join(r.convoy,owner,self.side,true,os.time())
    r.couriers={};r.points={};r.nextPoint=2;r.stealing={};r.guards={};r.lastOrder=0
    local at={SceneObject(console):getWorldPositionX(),SceneObject(console):getPositionZ(),SceneObject(console):getWorldPositionY()}
    r.points["1"]=pack(at)
    for n=2,4 do
        local nextPoint=getSpawnPoint(r.planet,at[1],at[3],45,65,false)
        if not point(r.planet,nextPoint) then return false end
        -- Reject loops and overlapping endpoints. Native AI still verifies the
        -- path; a blocked leg expires without awarding imaginary movement.
        for _,stored in pairs(r.points) do
            local prior=unpackPoint(stored)
            if (nextPoint[1]-prior[1])^2+(nextPoint[3]-prior[3])^2<900 then return false end
        end
        if not self:siteAvailable(r.planet,nextPoint[1],nextPoint[3],owner) then return false end
        r.points[tostring(n)]=pack(nextPoint);at=nextPoint
    end
    for n=1,4 do
        local start=unpackPoint(r.points["1"])
        local courier=spawnMobile(r.planet,"vlu_convoy_courier",-1,start[1]+n*2,start[2],start[3],0,0)
        if not courier then return false end
        local object=id(courier);r.mobs[object]=true;r.couriers[tostring(n)]=object
        TangibleObject(courier):setLuaStringData("vlu_excavation_generation",r.generation)
        SceneObject(courier):setCustomObjectName(names[faction].." Cargo Courier "..n)
        if type(AiAgent(courier).setManualDestination)~="function" then return false end
        AiAgent(courier):setAiTemplate("manualescortwalk")
    end
    self:message(getSceneObject(owner),names[faction].." convoy located. Four couriers carry its cargo. "..
        (self.side=="escort" and "Stay close, defeat ambushers and protect each courier through three checkpoints." or
        "Defeat the four guards, then remain within eight metres of each courier and out of combat for eight seconds to seize its cargo before delivery.")..
        " Inspect the freight where it is delivered or seized. Two tokens per delivered or seized unit; destroyed cargo pays nothing.")
    return true
end
function VluMovingConvoys:enemyCount(r) return 0 end -- custom escort/guard evidence below
function VluMovingConvoys:spawnWave(owner,r,count,target)
    local at=unpackPoint(r.points[tostring(r.convoy.waypoint)]);local p=getSceneObject(owner)
    for n=1,count do
        local spawn=getSpawnPoint(r.planet,at[1],at[3],15,25,false)
        if not point(r.planet,spawn) then return false end
        local mob=spawnMobile(r.planet,self.side=="raid" and ("vlu_convoy_guard_"..r.convoy.faction) or "vlu_boarding_defender",-1,spawn[1],spawn[2],spawn[3],0,0)
        if not mob then return false end
        local object=id(mob);r.mobs[object]=false;r.guards[object]=true
        TangibleObject(mob):setLuaStringData("vlu_excavation_generation",r.generation)
        SceneObject(mob):setCustomObjectName(self.side=="raid" and (names[r.convoy.faction].." Convoy Guard") or "Wilderness Convoy Raider")
        writeStringSharedMemory(self:worldKey(object),owner..":"..r.run..":1")
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"killed",mob)
        if target then CreatureObject(mob):engageCombat(target) else CreatureObject(mob):engageCombat(p) end
    end
    return true
end
function VluMovingConvoys:credit(_,args)
    local owner,run,mob,killer,stage=args:match("^(%d+):(%d+):(%d+):(%d+):(%d+)$")
    local s=self:load();local r=s and s.runs[owner]
    if not r or r.closing or tonumber(run)~=r.run or stage~="1" or not r.guards[mob] or r.mobs[mob]~=false then return end
    if killer~=owner or not self:near(getSceneObject(owner),getSceneObject(mob),100) then r.closing=true
    else r.mobs[mob]=true;r.kills=r.kills+1 end
    self:save(s)
end
function VluMovingConvoys:order(r)
    local stored=r.points[tostring(r.convoy.waypoint+1)];if not stored then return end
    local at=unpackPoint(stored)
    for key,object in pairs(r.couriers) do
        local mob=getSceneObject(object)
        if r.convoy.cargo[key]=="aboard" and mob and not CreatureObject(mob):isDead() then
            if not AiAgent(mob):setManualDestination(at[1],at[2],at[3],0) then return false end
        end
    end
    r.lastOrder=os.time();return true
end
function VluMovingConvoys:pulse(owner,r)
    local p=getSceneObject(owner);local console=getSceneObject(r.console)
    if r.lastPulse and os.time()-r.lastPulse>5 then r.stealing={} end
    r.lastPulse=os.time()
    if not self:ready(p) or not self:near(p,console,600) then return false end
    if r.convoy.phase=="forming" then
        if not self:near(p,console,40) then return true end
        r.convoy=Policy:depart(r.convoy,os.time())
        if not self:spawnWave(owner,r,self.side=="raid" and 4 or 2,self.side=="escort" and getSceneObject(r.couriers['1']) or nil) then return false end
        if not self:order(r) then return false end
    end
    if r.convoy.phase=="finished" then return self:reward(r,owner)>0 end
    local nearCargo=false;local allArrived=true;local at=unpackPoint(r.points[tostring(r.convoy.waypoint+1)])
    for key,object in pairs(r.couriers) do
        if r.convoy.phase=="moving" and r.convoy.cargo[key]=="aboard" then
            local mob=getSceneObject(object)
            if not mob or CreatureObject(mob):isDead() or CreatureObject(mob):isIncapacitated() then
                r.convoy=assert(Policy:cargoOutcome(r.convoy,key,"destroyed",owner,true,os.time()))
            else
                if SceneObject(mob):getZoneName()~=r.planet or SceneObject(mob):getParentID()~=0 then return false end
                local x,y=SceneObject(mob):getWorldPositionX(),SceneObject(mob):getWorldPositionY()
                if getCityRegionAt(r.planet,x,y) or getPlayerCitySpawnStatus(r.planet,x,y)~=0 then return false end
                if (x-at[1])^2+(y-at[3])^2>100 then allArrived=false end
                if self:near(p,mob,60) then nearCargo=true end
                if self.side=="raid" and r.kills==4 and self:near(p,mob,8) and not CreatureObject(p):isInCombat() then
                    r.stealing[key]=r.stealing[key] or os.time()
                    if os.time()>=r.stealing[key]+8 then
                        r.convoy=assert(Policy:cargoOutcome(r.convoy,key,"stolen",owner,true,os.time()))
                        r.seizurePoint=pack({SceneObject(mob):getWorldPositionX(),SceneObject(mob):getPositionZ(),SceneObject(mob):getWorldPositionY()})
                        self:message(p,"Cargo unit secured.")
                        SceneObject(mob):destroyObjectFromWorld()
                    end
                else r.stealing[key]=nil end
            end
        end
    end
    if r.convoy.phase=="moving" then
        if nearCargo then r.convoy=assert(Policy:contribute(r.convoy,owner,true,os.time())) end
        -- A distant owner cannot send the NPCs ahead for an unattended payout.
        if not nearCargo then r.absentSince=r.absentSince or os.time();if os.time()-r.absentSince>=30 then return false end
        else r.absentSince=nil end
        if allArrived then
            if not nearCargo then return true end
            r.convoy=assert(Policy:arrive(r.convoy,r.convoy.waypoint+1,true,os.time()))
            if r.convoy.phase=="moving" then
                if self.side=="escort" then
                    local target
                    for key,object in pairs(r.couriers) do if r.convoy.cargo[key]=="aboard" then target=getSceneObject(object);break end end
                    if not self:spawnWave(owner,r,2,target) then return false end
                end
                if not self:order(r) then return false end
            end
        elseif os.time()-r.lastOrder>=10 and not self:order(r) then return false end
    end
    r.convoy=assert(Policy:tick(r.convoy,os.time()))
    if r.convoy.phase~="finished" then return true end
    if self:reward(r,owner)<=0 then return false end
    if not r.freightUnloaded then
        local unload=self.side=="escort" and r.points["4"] or r.seizurePoint
        if not unload then return false end
        local location=unpackPoint(unload)
        SceneObject(console):teleport(location[1],location[2],location[3],0)
        r.freightUnloaded=true
        self:markObjective(owner,r,console,SceneObject(console):getDisplayedName())
        self:message(p,"Inspect the freight to account for the cargo.")
    end
    return true
end
function VluMovingConvoys:reward(r,owner)
    local rewards=Policy:rewards(r.convoy);return rewards and rewards[owner] and rewards[owner].tokens or 0
end
function VluMovingConvoys:completionTokens(owner,r)
    return self:reward(r,owner)
end
function VluMovingConvoys:canUse(owner,r)
    if r.convoy.phase~="finished" or self:reward(r,owner)==0 then return false end
    for mob in pairs(r.guards) do if r.mobs[mob]~=true then return false end end
    return true
end
function VluMovingConvoys:advance(owner,r,evidence)
    if not self:canUse(owner,r) then return nil end
    evidence.cargo=self:reward(r,owner)/2;evidence.convoySide=self.side
    return VluExcavation.advance(self,owner,r,evidence)
end
for _,side in ipairs({"escort","raid"}) do
    local name=side=="escort" and "VluConvoyEscort" or "VluConvoyRaid"
    _G[name]=VluMovingConvoys:new{screenplayName=name,routeId="convoy_"..side,label="Faction Convoy",side=side}
    registerScreenPlay(name,false)
end
