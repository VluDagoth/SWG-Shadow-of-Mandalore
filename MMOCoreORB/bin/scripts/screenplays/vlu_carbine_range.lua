VluCarbineRange = ScreenPlay:new {
    screenplayName="VluCarbineRange", planet="dantooine",
    officer={-4185,-2335,height=3}, extraction={-4158,-2308},
    lanes={{-4179,-2318},{-4170,-2317},{-4161,-2320}},
    callsigns={"Aurek","Besh","Cresh"}, limit=90, silver=65, gold=40,
    rewards={
        {"Range-Qualified Shoulder Patch (Field Bandolier)", "object/tangible/wearables/bandolier/bandolier_s02.iff"},
        {"Gold Qualification Carbine Rack", "object/tangible/furniture/gcw/gcw_weapon_rack_01.iff"},
    },
}
registerScreenPlay("VluCarbineRange", true)
local range=VluCarbineRange

-- The first remote's unique object ID identifies an attempt across Lua workers.
-- Active runs are ephemeral. Only the best result and earned rewards persist.
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function key(owner,field) return "carbineRange:"..owner..":"..field end
local function value(owner,field) return readData(key(owner,field)) end
local function save(owner,field,n) writeData(key(owner,field),n) end
local function message(p,text) CreatureObject(p):sendSystemMessage("Imperial range: "..text) end
local function record(p,field) return tonumber(readScreenPlayData(p,"VluCarbineRange",field)) or 0 end
local function ready(p)
    if not p or not SceneObject(p):isPlayerCreature() then return false end
    local c=CreatureObject(p)
    local ghost=c:getPlayerObject()
    return ghost and PlayerObject(ghost):isOnline() and not c:isDead() and not c:isIncapacitated()
        and not c:isRidingMount() and SceneObject(p):getParentID()==0 and SceneObject(p):getZoneName()==range.planet
end
local function hasCarbine(p)
    local weapon=SceneObject(p):getSlottedObject("hold_r")
    return weapon and SceneObject(weapon):getGameObjectType()==0x2000B -- SceneObjectType::CARBINE
end
local function near(p,obj)
    return ready(p) and obj and SceneObject(p):isInRangeWithObject(obj,6)
end
local function active(owner,token)
    return token and token~="0" and value(owner,"run")==tonumber(token)
end
local function target(owner,i) return getSceneObject(value(owner,"target"..i)) end

function range:start()
    if not isZoneEnabled(self.planet) then return end
    local officer=getSceneObject(readData("carbineRangeOfficer"))
    if not officer then
        officer=spawnMobile(self.planet,"vlu_carbine_range_officer",0,self.officer[1],self.officer.height,self.officer[2],45,0)
        if officer then
            SceneObject(officer):setObjectMenuComponent("VluCarbineOfficerMenu")
            writeData("carbineRangeOfficer",SceneObject(officer):getObjectID())
        end
    end
    if officer and not getSceneObject(readData("carbineRangeBeacon")) then
        local x,y=self.extraction[1],self.extraction[2]
        local beacon=spawnSceneObject(self.planet,"object/tangible/collection/deathtrooper_epsilon_locator_beacon_01.iff",x,getTerrainHeight(officer,x,y),y,0,0)
        if beacon then
            SceneObject(beacon):setCustomObjectName("Carbine Qualification Extraction Beacon")
            SceneObject(beacon):setObjectMenuComponent("VluCarbineBeaconMenu")
            writeData("carbineRangeBeacon",SceneObject(beacon):getObjectID())
        end
    end
    if not officer or not getSceneObject(readData("carbineRangeBeacon")) then
        createEvent(30000,self.screenplayName,"start",nil,"")
    end
end

function range:close(owner)
    -- Detach before despawning. A failed attempt can be retried immediately.
    deleteData(key(owner,"run"))
    for i=1,#self.lanes do
        local remote=target(owner,i)
        if remote then
            createEvent(1,self.screenplayName,"despawn",remote,"")
        end
        deleteData(key(owner,"target"..i))
    end
    for _,field in ipairs({"stage","start","friendly","grace"}) do deleteData(key(owner,field)) end
end

function range:despawn(remote)
    if remote then SceneObject(remote):destroyObjectFromWorld() end
end

function range:begin(p,officerId)
    local officer=getSceneObject(readData("carbineRangeOfficer"))
    if not near(p,officer) or id(officer)~=officerId then return end
    if not CreatureObject(p):hasSkill("combat_carbine_novice") then
        message(p,"Train Novice Carbineer before enrolling."); return
    end
    if not hasCarbine(p) then message(p,"Equip a carbine before enrolling."); return end
    local owner=id(p)
    if value(owner,"run")~=0 then message(p,"You already have a run in progress."); return end
    if not getSceneObject(readData("carbineRangeBeacon")) then message(p,"The range is preparing. Try again shortly."); return end
    for i,lane in ipairs(self.lanes) do
        local x,y=lane[1],lane[2]
        local remote=spawnMobile(self.planet,"vlu_carbine_range_remote",0,x,getTerrainHeight(officer,x,y),y,0,0)
        if not remote then self:close(owner); message(p,"Range setup failed. Re-enroll with the officer."); return end
        save(owner,"target"..i,SceneObject(remote):getObjectID())
        TangibleObject(remote):setLuaStringData("carbineTrainee",owner)
        TangibleObject(remote):setLuaStringData("lane",tostring(i))
        SceneObject(remote):setCustomObjectName(self.callsigns[i].." - hostile ("..SceneObject(p):getDisplayedName()..")")
        AiAgent(remote):setAiTemplate("manualescortwalk")
        AiAgent(remote):setFollowState(4)
        createObserver(DAMAGERECEIVED,self.screenplayName,"hit",remote)
    end
    local token=id(target(owner,1))
    save(owner,"run",tonumber(token)); save(owner,"start",os.time()); save(owner,"stage",1)
    message(p,"Clock started. Hit Aurek with a single-target carbine shot. Watch its transponder. Extract at the beacon within 90 seconds. Silver: 65 seconds. Gold: 40.")
    self:patrol(p,owner.."/"..token.."/1")
end

function range:patrol(player,args)
    local owner,token,leg=args:match("^(%d+)/(%d+)/(%d)$")
    if not owner or not active(owner,token) then return end
    local p=player or getSceneObject(tonumber(owner))
    if not ready(p) or os.time()-value(owner,"start")>self.limit then
        if ready(p) then message(p,"Time expired. Report back to Lieutenant Venn.") end
        self:close(owner); return
    end
    local officer=getSceneObject(readData("carbineRangeOfficer"))
    if not officer or not SceneObject(p):isInRangeWithObject(officer,100) then
        message(p,"You left the course. Re-enroll at the range."); self:close(owner); return
    end
    for i,lane in ipairs(self.lanes) do
        local remote=target(owner,i)
        if not remote then message(p,"Range reset. Re-enroll with the officer."); self:close(owner); return end
        local x=lane[1]+(leg=="1" and 4 or -4)
        local y=lane[2]
        local ai=AiAgent(remote)
        if not ai:setManualDestination(x,getTerrainHeight(officer,x,y),y,0) then
            message(p,"Remote patrol interrupted. Re-enroll with the officer.")
            self:close(owner); return
        end
    end
    createEvent(4500,self.screenplayName,"patrol",p,owner.."/"..token.."/"..(leg=="1" and "2" or "1"))
end

function range:hit(remote,p,damage)
    if not ready(p) or not hasCarbine(p) or not remote or (tonumber(damage) or 0)<=0 then return 0 end
    local owner=id(p)
    if TangibleObject(remote):getLuaStringData("carbineTrainee")~=owner then return 0 end
    local lane=tonumber(TangibleObject(remote):getLuaStringData("lane"))
    if not lane or value(owner,"run")==0 or value(owner,"target"..lane)~=SceneObject(remote):getObjectID() then return 0 end
    local stage=value(owner,"stage")
    if os.time()-value(owner,"start")>self.limit then self:close(owner); message(p,"Time expired."); return 0 end
    if stage>=2 and lane==value(owner,"friendly") then
        -- Allow a queued shot in flight when the transponder changes.
        if os.time()>value(owner,"grace") then self:close(owner); message(p,"Friendly remote hit. Re-enroll with the officer.") end
    elseif stage==1 and lane==1 then
        save(owner,"stage",2); save(owner,"friendly",1); save(owner,"grace",os.time()+2)
        SceneObject(remote):setCustomObjectName("Aurek - FRIENDLY ("..SceneObject(p):getDisplayedName()..")")
        message(p,"Aurek is transmitting FRIENDLY. Cease fire on Aurek. Switch to Besh.")
    elseif stage==2 and lane==2 then
        save(owner,"stage",3); message(p,"Besh confirmed. Engage Cresh.")
    elseif stage==3 and lane==3 then
        save(owner,"stage",4); message(p,"Targets confirmed. Use the extraction beacon northeast of the range officer at -4158, -2308.")
    end
    return 0
end

function range:claim(p)
    if record(p,"bestRank")==3 then ParkRewards:badge(p,156) end
    local earned=record(p,"bestRank")-1
    local inventory=SceneObject(p):getSlottedObject("inventory")
    for i,reward in ipairs(self.rewards) do
        if i<=earned and record(p,"claimed"..i)==0 then
            if not inventory or SceneObject(inventory):isContainerFullRecursive() then
                message(p,"Make inventory space, then claim your award from the range officer."); return
            end
            local item=giveItem(inventory,reward[2],-1)
            if not item then message(p,"Award delivery pending. Claim it from the range officer."); return end
            SceneObject(item):setCustomObjectName(reward[1])
            writeScreenPlayData(p,self.screenplayName,"claimed"..i,"1")
            message(p,"Issued "..reward[1]..".")
        end
    end
end

function range:claimAtOfficer(p,officerId)
    local officer=getSceneObject(readData("carbineRangeOfficer"))
    if not near(p,officer) or id(officer)~=officerId then return end
    local best=record(p,"bestTime")
    if best>0 then message(p,"Personal best: "..best.." seconds."); self:claim(p)
    else message(p,"Complete the course to record a qualification."); end
end

function range:extract(p,beaconId)
    local beacon=getSceneObject(readData("carbineRangeBeacon"))
    if not near(p,beacon) or id(beacon)~=beaconId then return end
    local owner=id(p)
    if value(owner,"stage")~=4 then message(p,"Complete the officer's firing sequence before extracting."); return end
    local elapsed=os.time()-value(owner,"start")
    self:close(owner)
    if elapsed>self.limit then message(p,"Time expired before extraction."); return end
    local rank=elapsed<=self.gold and 3 or elapsed<=self.silver and 2 or 1
    local best=record(p,"bestTime")
    if best==0 or elapsed<best then writeScreenPlayData(p,self.screenplayName,"bestTime",tostring(elapsed)) end
    if rank>record(p,"bestRank") then writeScreenPlayData(p,self.screenplayName,"bestRank",tostring(rank)) end
    message(p,({"Qualified","Silver","Gold"})[rank].." in "..elapsed.." seconds.")
    self:claim(p)
end

VluCarbineOfficerMenu={}
function VluCarbineOfficerMenu:fillObjectMenuResponse(_,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Begin Carbineer Qualification")
    LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,"Review Record / Claim Awards")
end
function VluCarbineOfficerMenu:handleObjectMenuSelect(obj,p,n)
    if obj and p and (n==20 or n==21) then
        createEvent(1,range.screenplayName,n==20 and "begin" or "claimAtOfficer",p,id(obj))
    end
    return 0
end
VluCarbineBeaconMenu={}
function VluCarbineBeaconMenu:fillObjectMenuResponse(_,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Signal Qualification Extraction")
end
function VluCarbineBeaconMenu:handleObjectMenuSelect(obj,p,n)
    if obj and p and n==20 then createEvent(1,range.screenplayName,"extract",p,id(obj)) end
    return 0
end
