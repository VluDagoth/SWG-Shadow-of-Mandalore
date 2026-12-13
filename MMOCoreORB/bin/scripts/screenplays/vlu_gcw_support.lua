VluGcwSupport=ScreenPlay:new {screenplayName="VluGcwSupport"}
registerScreenPlay("VluGcwSupport",false)
function VluGcwSupport:id(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluGcwSupport:key(id) return "VluGcwSupport:"..id..":" end
function VluGcwSupport:message(p,text) CreatureObject(p):sendSystemMessage("GCW support: "..text) end
function VluGcwSupport:ready(p)
    if p==nil or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost~=nil and PlayerObject(ghost):isOnline() and not CreatureObject(p):isDead()
        and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isRidingMount()
        and SceneObject(p):getParentID()==0
        and (TangibleObject(p):isImperial() or TangibleObject(p):isRebel())
end
function VluGcwSupport:deploy(p,id)
    if not self:ready(p) or CreatureObject(p):isInCombat() then return end
    local deed=getSceneObject(id)
    local inventory=SceneObject(p):getSlottedObject("inventory")
    if deed==nil or inventory==nil or SceneObject(deed):getParentID()~=SceneObject(inventory):getObjectID() then return end
    local kind=SceneObject(deed):getTemplateObjectPath():match('^object/tangible/loot/misc/vlu_gcw_support_(%a+)%.iff$')
    if kind~="healing" and kind~="resupply" and kind~="shield" and kind~="ammunition" then return end
    local zone=SceneObject(p):getZoneName()
    local x,y=SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY()
    if getCityRegionAt(zone,x,y)~=nil then self:message(p,"Deploy outside cities, buildings and restricted areas.");return end
    local point=getSpawnPoint(zone,x,y,4,8,false)
    if type(point)~="table" or #point~=3 then self:message(p,"No safe placement found. The controller is unspent.");return end
    if getCityRegionAt(zone,point[1],point[3])~=nil then self:message(p,"The proposed station is inside a city. Move farther outside; the controller is unspent.");return end
    local station=spawnSceneObject(zone,"object/tangible/furniture/all/vlu_gcw_support_"..kind..".iff",point[1],point[2],point[3],0,0)
    if station==nil then self:message(p,"Deployment failed. The controller is unspent.");return end
    -- A spawned console is inactive until its one-use controller and the
    -- player's shared cooldown are durably committed together by native code.
    local ledger=readScreenPlayData(p,"VluGcwPurchase","ledger") or ""
    local ghost=CreatureObject(p):getPlayerObject()
    local ok=SceneObject(p):getZoneName()==zone and SceneObject(p):isInRangeWithObject(station,12)
        and PlayerObject(ghost):applyVluGcwPurchaseUpgrade(deed,"support_"..kind,ledger,ledger)
    if not ok then
        SceneObject(station):destroyObjectFromWorld()
        self:message(p,"Not deployed: controller already spent, one-hour deployment cooldown, trade/crafting state, or persistence busy. No new charge was made.")
        return
    end
    local stationId=self:id(station);local key=self:key(stationId)
    writeData(key.."owner",SceneObject(p):getObjectID())
    writeData(key.."expires",os.time()+1200);writeData(key.."remaining",30)
    local kinds={healing=1,resupply=2,shield=3,ammunition=4}
    writeData(key.."sequence",0);writeData(key.."kind",kinds[kind])
    local faction=CreatureObject(p):getFaction();writeData(key.."faction",faction)
    TangibleObject(station):setFaction(faction)
    TangibleObject(station):setPvpStatusBitmask(ATTACKABLE + OVERT)
    createEvent(1200000,self.screenplayName,"expire",station,stationId)
    self:message(p,"Station deployed: 30 shared charges, 20 minutes, faction allies only. One deployment per hour. The controller is now spent and may be discarded.")
end
function VluGcwSupport:valid(station,p)
    if station==nil or not self:ready(p) then return false end
    local key=self:key(self:id(station))
    return readData(key.."expires")>os.time() and readData(key.."owner")>0
        and CreatureObject(p):getFaction()==readData(key.."faction")
        and SceneObject(p):getZoneName()==SceneObject(station):getZoneName()
        and SceneObject(p):isInRangeWithObject(station,6)
        and TangibleObject(station):getConditionDamage()<TangibleObject(station):getMaxCondition()
end
-- Station-bound task serializes all charge reservations across different users.
function VluGcwSupport:reserve(station,playerId)
    local p=getSceneObject(playerId)
    if not self:valid(station,p) then return end
    local id=self:id(station);local key=self:key(id)
    if readData(key.."remaining")<=0 then self:message(p,"This station is exhausted.");return end
    local seq=readData(key.."sequence")+1
    if seq>10000 then return end
    writeData(key.."sequence",seq);writeData(key.."remaining",readData(key.."remaining")-1)
    writeData(key.."receipt:"..seq,SceneObject(p):getObjectID())
    createEvent(1,self.screenplayName,"receive",p,id..":"..seq)
end
-- Effects execute in a player-bound task, with the receiving player locked.
function VluGcwSupport:receive(p,args)
    local id,seq=args:match('^(%d+):(%d+)$');if not id then return end
    local key=self:key(id);local receipt=key.."receipt:"..seq
    if p==nil or readData(receipt)~=SceneObject(p):getObjectID() then return end
    writeData(receipt,0) -- single use, even if a callback is delivered twice
    local station=getSceneObject(id)
    local playerKey=self:key("player:"..self:id(p)).."nextUse"
    local ok=false
    if self:valid(station,p) and readData(playerKey)<=os.time() then
        if readData(key.."kind")==1 then
            local injured=false
            for _,pool in ipairs({0,3,6}) do
                if CreatureObject(p):getHAM(pool)<CreatureObject(p):getMaxHAM(pool) then injured=true end
            end
            if injured then
                for _,pool in ipairs({0,3,6}) do CreatureObject(p):healDamage(3000,pool) end
                ok=true
            end
        elseif readData(key.."kind")==2 then
            local inventory=SceneObject(p):getSlottedObject("inventory")
            if inventory~=nil then ok=giveItem(inventory,"object/tangible/medicine/vlu_gcw_field_first_aid.iff",-1)~=nil end
        elseif readData(key.."kind")==3 then
            ok=CreatureObject(p):applyVluFactionShield(station)
        elseif readData(key.."kind")==4 then
            local inventory=SceneObject(p):getSlottedObject("inventory")
            if inventory~=nil then ok=giveItem(inventory,"object/tangible/powerup/weapon/vlu_gcw_ammunition.iff",-1)~=nil end
        end
    end
    if ok then
        writeData(playerKey,os.time()+60)
        self:message(p,"Support delivered. One use per minute across all stations.")
    elseif station~=nil then
        writeData(receipt,-1)
        createEvent(1,self.screenplayName,"refundCharge",station,seq)
        self:message(p,"No support delivered. Check health, inventory, faction, range and the one-minute use cooldown; the station charge is returned.")
    end
end
function VluGcwSupport:refundCharge(station,seq)
    if station==nil then return end
    local key=self:key(self:id(station));local receipt=key.."receipt:"..seq
    if readData(receipt)~=-1 then return end
    writeData(receipt,0)
    if readData(key.."expires")>os.time() then writeData(key.."remaining",math.min(30,readData(key.."remaining")+1)) end
end
function VluGcwSupport:expire(station,id)
    local key=self:key(id)
    local sequence=math.min(10000,readData(key.."sequence"))
    for i=1,sequence do deleteData(key.."receipt:"..i) end
    for _,field in ipairs({"owner","expires","remaining","sequence","kind","faction"}) do deleteData(key..field) end
    if station~=nil then SceneObject(station):destroyObjectFromWorld() end
end
VluGcwSupportControllerMenu={}
function VluGcwSupportControllerMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Deploy GCW Support Station")
end
function VluGcwSupportControllerMenu:handleObjectMenuSelect(obj,p,n)
    if obj~=nil and p~=nil and n==20 then createEvent(1,"VluGcwSupport","deploy",p,VluGcwSupport:id(obj)) end
    return 0
end
VluGcwSupportStationMenu={}
function VluGcwSupportStationMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Use Faction Support Station")
end
function VluGcwSupportStationMenu:handleObjectMenuSelect(obj,p,n)
    if obj~=nil and p~=nil and n==20 then createEvent(1,"VluGcwSupport","reserve",obj,VluGcwSupport:id(p)) end
    return 0
end
