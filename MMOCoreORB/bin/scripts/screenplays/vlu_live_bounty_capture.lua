-- Real mission eligibility, restraint, escape and settlement are native. Lua
-- supplies only an encounter-owned pickup and navigation; it never pays credits.
VluLiveBountyCapture=ScreenPlay:new{screenplayName="VluLiveBountyCapture"}
local Living=dofile("scripts/screenplays/vlu_living_release.lua")
registerScreenPlay("VluLiveBountyCapture",false)
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluLiveBountyCapture:request(p)
    if Living.admissions~=true then
        if p then CreatureObject(p):sendSystemMessage("New bounty captures are temporarily unavailable.") end
        return
    end
    local controller=getSceneObject(readData("VluAdventureWilderness:controller"))
    if p and controller and type(vluBountyCustody)=="function" then
        createEvent(1,self.screenplayName,"begin",controller,id(p))
    elseif p then CreatureObject(p):sendSystemMessage("Live bounty capture is unavailable until the paired server update is active.") end
end
function VluLiveBountyCapture:begin(_,owner)
    if Living.admissions~=true then return end
    if type(vluBountyCustody)~="function" or not owner:match("^[1-9]%d*$") then return end
    local p=getSceneObject(owner)
    if not VluExcavation:ready(p) then return end
    local zone=SceneObject(p):getZoneName();local x,y=SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY()
    if getCityRegionAt(zone,x,y) or getPlayerCitySpawnStatus(zone,x,y)~=0 then
        CreatureObject(p):sendSystemMessage("Live capture requires open wilderness outside cities.");return
    end
    local at=getVluMansionSpawnPoint(zone,x,y,75,110)
    if type(at)~="table" or #at~=3 then return end
    for _,n in ipairs(at) do if type(n)~="number" or n~=n or math.abs(n)>7900 then return end end
    if getCityRegionAt(zone,at[1],at[3]) or getPlayerCitySpawnStatus(zone,at[1],at[3])~=0 or
        not VluExcavation:siteAvailable(zone,at[1],at[3]) then return end
    local pickup=spawnSceneObject(zone,"object/tangible/furniture/all/vlu_adventure_interior_console.iff",at[1],at[2],at[3],0,0)
    if not pickup then return end
    TangibleObject(pickup):setLuaStringData("vlu_custody_pickup",owner)
    SceneObject(pickup):setCustomObjectName("Live Bounty Pickup")
    SceneObject(pickup):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(pickup):clearContainerDefaultAllowPermission(permission)
        SceneObject(pickup):setContainerDefaultDenyPermission(permission)
    end
    local status=vluBountyCustody("capture",p,pickup)
    if status~="captured" then
        SceneObject(pickup):destroyObjectFromWorld()
        CreatureObject(p):sendSystemMessage("Capture unavailable: select your actual active player-bounty target, incapacitated and within eight metres. Same-account, protected, mounted, hidden and invalid targets cannot be captured.")
        return
    end
    local target=getSceneObject(CreatureObject(p):getTargetID())
    if target then createEvent(15000,self.screenplayName,"offerEscape",target,"") end
    local ghost=CreatureObject(p):getPlayerObject()
    local old=tonumber(readScreenPlayData(p,self.screenplayName,"waypoint"))
    if old then PlayerObject(ghost):removeWaypoint(old,true) end
    local waypoint=PlayerObject(ghost):addWaypoint(zone,"Live Bounty Pickup",
        "Walk here with your captive within three minutes. Delivery requires both actors within eight metres and the hunter out of combat.",
        at[1],at[3],WAYPOINTGREEN,true,true,0,0)
    if waypoint then writeScreenPlayData(p,self.screenplayName,"waypoint",string.format("%d",waypoint)) end
    createEvent(181000,self.screenplayName,"clearWaypoint",p,waypoint and string.format("%d",waypoint) or "0")
end
function VluLiveBountyCapture:clearWaypoint(p,waypoint)
    if not p or readScreenPlayData(p,self.screenplayName,"waypoint")~=waypoint then return end
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost and tonumber(waypoint) and tonumber(waypoint)>0 then PlayerObject(ghost):removeWaypoint(tonumber(waypoint),true) end
    deleteScreenPlayData(p,self.screenplayName,"waypoint")
end
function VluLiveBountyCapture:escape(p)
    if not p or type(vluBountyCustody)~="function" then return end
    local status=vluBountyCustody("escape",p,nil)
    CreatureObject(p):sendSystemMessage(status=="escaping" and "Working free of the restraints. Escape takes eight seconds." or
        status=="too_soon" and "You can attempt escape fifteen seconds after capture." or "You are not currently held in bounty custody.")
end

function VluLiveBountyCapture:offerEscape(p)
    if not p or type(vluBountyCustody)~="function" or vluBountyCustody("status",p,nil)~="captive" then return end
    LuaSuiManager():sendListBox(p,p,"Escape Bounty Custody",
        "You can now attempt to escape. Choosing Escape starts an eight-second restraint release. This does not require a Journal item. Custody ends automatically after three minutes or if the escort is interrupted.",
        2,"Stay","","Escape",self.screenplayName,"escapeSelection",32,{{"Work free of the restraints",1}})
end
function VluLiveBountyCapture:escapeSelection(p,sui,event,index)
    if p and sui and tonumber(event)==0 and tonumber(index)==0 then self:escape(p) end
end
