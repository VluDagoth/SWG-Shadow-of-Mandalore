-- Save a durable outdoor return point BEFORE entering an ephemeral interior.
-- This is not enabled from playerTriggers until the paired release is ready.
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
VluAdventureTravel=ScreenPlay:new{screenplayName="VluAdventureTravel"}
registerScreenPlay("VluAdventureTravel",false)
local function owner(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluAdventureTravel:remember(p,run)
    if not p or not SceneObject(p):isPlayerCreature() or SceneObject(p):getParentID()~=0 or
        CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated() or
        CreatureObject(p):isInCombat() or CreatureObject(p):isRidingMount() then return false end
    local backend=A.native(p)
    if not backend then return false end
    local zone=SceneObject(p):getZoneName()
    if not isZoneEnabled(zone) then return false end
    local point={planet=zone,x=string.format("%.3f",SceneObject(p):getWorldPositionX()),
        y=string.format("%.3f",SceneObject(p):getWorldPositionY()),
        z=string.format("%.3f",SceneObject(p):getPositionZ())}
    return A.transition(backend,owner(p),C,"rememberExit",run,point)~=nil
end
function VluAdventureTravel:recover(p)
    if not p or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    if not ghost or not PlayerObject(ghost):isOnline() then return false end
    local backend=A.native(p);local j=backend and A.load(backend,owner(p),C)
    if not j then return false end
    if not j.escape then return true end
    local e=j.escape
    if not isZoneEnabled(e.planet) then return false end
    local x,y,z=tonumber(e.x),tonumber(e.y),tonumber(e.z)
    SceneObject(p):switchZone(e.planet,x,z,y,0)
    if SceneObject(p):getZoneName()~=e.planet or SceneObject(p):getParentID()~=0 or
        (SceneObject(p):getWorldPositionX()-x)^2+(SceneObject(p):getWorldPositionY()-y)^2>64 then return false end
    -- Match the verified instance travel path: switchZone validates the old
    -- cell position first; refresh it after arrival to avoid speed-validation
    -- snapping the player's first movement back into a vanished instance.
    SceneObject(p):teleport(x,z,y,0)
    -- A busy database retains the escape record. Retrying can repeat the safe
    -- return but cannot spend credits, grant an item, or erase earned rewards.
    return A.transition(backend,owner(p),C,"clearExit",e.run)~=nil
end
function VluAdventureTravel:onLogin(p)
    if not self:recover(p) then createEvent(1000,self.screenplayName,"retry",p,"1") end
end
function VluAdventureTravel:retry(p,args)
    local attempt=tonumber(args)
    if not attempt or attempt~=math.floor(attempt) or attempt<1 or attempt>30 then return end
    if self:recover(p) then return end
    if attempt<30 then createEvent(1000,self.screenplayName,"retry",p,tostring(attempt+1))
    elseif p then CreatureObject(p):sendSystemMessage("Your expedition return is still pending. Please contact staff; your saved return point and rewards have been retained.") end
end
