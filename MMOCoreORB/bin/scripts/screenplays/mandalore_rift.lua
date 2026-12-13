local sites = dofile("scripts/screenplays/mandalore_rift_sites.lua")
local zone = "mandalore"
local namespace = "VluMandaloreRift"
VluMandaloreRift = ScreenPlay:new {screenplayName=namespace}
registerScreenPlay(namespace, true)

local register = {
    key="register", x=-5685, y=-5040, shape="furniture/all/frn_all_desk_map_table",
    object="Bralsin miners' relief map", verb="Trace the lost shift",
    clue="Six lamps still burn for the missing shift. Start at the foreman's tool chest in Red Shift Cut."
}
local function objectKey(site)
    return namespace..":clue:"..site.key
end

local function placeClue(site, z)
    if getSceneObject(readData(objectKey(site))) then return true end
    local obj = spawnSceneObject(zone, "object/tangible/"..site.shape..".iff", site.x,z,site.y,0,0)
    if not obj then
        printLuaError("Mandalore clue failed: "..site.key)
        return
    end
    SceneObject(obj):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(obj):clearContainerDefaultAllowPermission(permission)
        SceneObject(obj):setContainerDefaultDenyPermission(permission)
    end
    TangibleObject(obj):setPvpStatusBitmask(0)
    SceneObject(obj):setCustomObjectName(site.object)
    SceneObject(obj):setObjectMenuComponent("VluRiftClueMenu")
    writeData(objectKey(site), SceneObject(obj):getObjectID())
    return true
end

local positions = {{0,28,180}, {-22,10,110}, {21,-12,290}, {-14,-27,30}}
function VluMandaloreRift:start()
    if not VluMandaloreWorld:isReady() then return end
    local anchor = getSceneObject(8565355)
    -- Require the paired snapshot and terrain before populating a terrace.
    for i,site in ipairs(sites) do
        local landmark = getSceneObject(1986200000 + (i-1)*100)
        if not landmark or SceneObject(landmark):getZoneName() ~= zone
            or math.abs(getTerrainHeight(anchor,site.x,site.y)-site.z) > 0.25 then
            printLuaError("Mandalore rift foundation missing at "..site.name)
            return
        end
    end
    local ready = placeClue(register, getTerrainHeight(anchor,register.x,register.y))
    for _,site in ipairs(sites) do
        if not placeClue(site, site.z) then ready = false end
        for slot,role in ipairs(site.crew) do
            local key = namespace..":guard:"..site.key..":"..slot
            if not getSceneObject(readData(key)) then
                local offset = positions[slot]
                local npc = spawnMobile(zone, "vlu_rift_"..role, slot==1 and 1200 or 600,
                    site.x+offset[1],site.z,site.y+offset[2],offset[3],0)
                if npc then
                    writeData(key, SceneObject(npc):getObjectID())
                else
                    ready = false
                    printLuaError("Mandalore encounter failed: "..key)
                end
            end
        end
    end
    if ready then
        print("Mandalore: The Lost Shift ready at all six sites")
    elseif readData(namespace..":retry") == 0 then
        writeData(namespace..":retry",1)
        createEvent(10000,namespace,"start",nil,"")
    end
end

local function identify(obj,p)
    if not obj or not p or not SceneObject(p):isPlayerCreature()
        or SceneObject(p):getZoneName()~=zone or SceneObject(obj):getZoneName()~=zone
        or SceneObject(p):getParentID()~=0 or SceneObject(obj):getParentID()~=0
        or not SceneObject(p):isInRangeWithObject(obj,7) then return end
    local id = SceneObject(obj):getObjectID()
    if id == readData(objectKey(register)) then return register,0 end
    for i,site in ipairs(sites) do
        if id == readData(objectKey(site)) then return site,i end
    end
end

VluRiftClueMenu = {}
function VluRiftClueMenu:fillObjectMenuResponse(obj,menu,p)
    local site = identify(obj,p)
    if site then LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,site.verb) end
end

function VluRiftClueMenu:handleObjectMenuSelect(obj,p,selection)
    if selection ~= 20 then return 0 end
    local site,index = identify(obj,p)
    if not site then return 0 end
    local player = CreatureObject(p)
    local ghost = player:getPlayerObject()
    if not ghost then return 0 end
    local old = tonumber(readScreenPlayData(p,namespace,"waypoint")) or 0
    if index > 0 then
        writeScreenPlayData(p,namespace,site.key,"1")
    end
    local target
    for offset=1,#sites do
        local nextIndex = (index+offset-1) % #sites + 1
        if readScreenPlayData(p,namespace,sites[nextIndex].key) ~= "1" then
            target = sites[nextIndex]
            break
        end
    end
    if site ~= register or target == sites[1] then player:sendSystemMessage(site.clue) end
    local waypoint = 0
    if target then
        waypoint = PlayerObject(ghost):addWaypoint(zone,target.name,target.object,
            target.x,target.y,WAYPOINTGREEN,true,true,0,0)
        player:sendSystemMessage("Look for the "..target.object.." at "..target.name..
            " ("..target.x..", "..target.y..").")
        if not waypoint or waypoint <= 0 then return 0 end
    else
        player:sendSystemMessage("The Lost Shift | All six records recovered. Every miner made it out.")
    end
    if old > 0 and old ~= waypoint then PlayerObject(ghost):removeWaypoint(old,true) end
    writeScreenPlayData(p,namespace,"waypoint",string.format("%d",waypoint))
    return 0
end
