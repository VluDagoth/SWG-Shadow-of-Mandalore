-- Stock mansion cells and floor heights are verified against captured FLOR/POB.
-- Ephemeral buildings never grant player ownership or storage permissions.
VluBlackSunMansion=ScreenPlay:new{screenplayName="VluBlackSunMansion"}
registerScreenPlay("VluBlackSunMansion",false)
local buildingTemplate="object/building/player/vlu_black_sun_mansion.iff"
local rooms={
    {4,9.400,4.700,-7.467,10.400,-5.933},
    {5,-9.400,4.700,-7.467,-10.400,-5.933},
    {6,10.733,4.700,3.200,13.333,4.466,11.967,6.200,"office"},
    {9,-4.567,-0.900,8.000,-1.433,10.000,-7.467,10.000,"lounge"},
    {10,5.733,-0.900,8.000,8.867,10.000,2.833,10.000,"gallery"},
    {11,-12.667,9.700,10.567,-10.600,7.633,-11.233,13.233,"gallery"},
    {13,-1.000,16.500,6.500,2.000,7.400,2.000,9.633,"office"},
    {14,5.750,4.700,2.667,-3.900,2.633,3.900,4.700,"lounge"},
}
local props={
    "object/static/item/item_chair_modern_loveseat_s01.iff",
    "object/static/flora/potted_plant_leaves_fern.iff",
}
local furnishing={
    office="object/tangible/furniture/modern/table_modern_style_01.iff",
    lounge="object/tangible/furniture/modern/couch_modern_style_02.iff",
    gallery="object/tangible/veteran_reward/frn_vet_display_stand.iff",
}
local function oid(p) return SceneObject(p):getObjectID() end
local function secure(p)
    SceneObject(p):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(p):clearContainerDefaultAllowPermission(permission)
        SceneObject(p):setContainerDefaultDenyPermission(permission)
    end
end
function VluBlackSunMansion:building(i)
    local b=getSceneObject(readData("VluBlackSun:mansion:"..i))
    if b~=nil and SceneObject(b):getTemplateObjectPath()==buildingTemplate then return b end
end
function VluBlackSunMansion:spawn(i,npc)
    if self:building(i)~=nil then return true end
    if npc==nil then return false end
    local zone=SceneObject(npc):getZoneName()
    local point=nil
    for attempt=1,24 do
        local candidate=getVluMansionSpawnPoint(zone,SceneObject(npc):getWorldPositionX(),SceneObject(npc):getWorldPositionY(),60,1200)
        if candidate~=nil and self:site(zone,candidate) then point=candidate;break end
    end
    if point==nil then return false end
    local b=spawnSceneObject(zone,buildingTemplate,point[1],point[2],point[3],0,0)
    if b==nil then return false end
    local spawned={b}
    local operationsHost=nil
    local function rollback()
        for n=#spawned,1,-1 do SceneObject(spawned[n]):destroyObjectFromWorld() end
        return false
    end
    if BuildingObject(b):getTotalCellNumber()~=14 then return rollback() end
    for _,row in ipairs(rooms) do
        local cell=BuildingObject(b):getCell(row[1])
        if cell==nil then return rollback() end
        if row[1]==11 or row[1]==13 then
            SceneObject(cell):setContainerInheritPermissionsFromParent(false)
            SceneObject(cell):clearContainerDefaultAllowPermission(WALKIN)
            SceneObject(cell):setContainerDefaultDenyPermission(WALKIN)
        end
        for k,path in ipairs(props) do
            local x,y=row[2],row[4]
            if k==1 and row[9] then path=furnishing[row[9]] end
            if k==1 and row[1]==6 then path="object/tangible/furniture/all/vlu_adventure_broker.iff" end
            if k==2 then x,y=row[5],row[6] end
            local obj=spawnSceneObject(zone,path,x,row[3],y,oid(cell),0)
            if obj==nil then return rollback() end
            table.insert(spawned,obj);secure(obj)
            if k==1 and row[1]==6 then
                SceneObject(obj):setCustomObjectName("Mansion Operations Room")
                SceneObject(obj):setObjectMenuComponent("VluMansionOperationsMenu")
                TangibleObject(obj):setLuaStringData("vlu_adventure_broker","1")
                operationsHost=obj
            end
            if k==1 and row[1]==11 then SceneObject(obj):setCustomObjectName('Revenant Honors Gallery - Five Victories') end
            if k==1 and row[1]==13 then SceneObject(obj):setCustomObjectName('Revenant Command Office - Ten Victories') end
        end
        if row[7] then
            local rug=spawnSceneObject(zone,"object/tangible/furniture/modern/rug_rnd_sml_s01.iff",row[2],row[3]+.01,row[4],oid(cell),0)
            if rug==nil then return rollback() end
            table.insert(spawned,rug);secure(rug)
            local lamp=spawnSceneObject(zone,"object/tangible/furniture/all/frn_all_lamp_tbl_s01_lit.iff",row[7],row[3],row[8],oid(cell),0)
            if lamp==nil then return rollback() end
            table.insert(spawned,lamp);secure(lamp)
        end
    end
    local foyer=BuildingObject(b):getCell(1)
    if foyer==nil then return rollback() end
    local host=spawnMobile(zone,"vlu_black_sun_quartermaster",-1,-1.867,1.100,-2.200,0,oid(foyer))
    if host==nil then return rollback() end
    table.insert(spawned,host)
    SceneObject(b):setCustomObjectName(VluBlackSunData.hubs[i].name.." - Black Sun Mansion")
    SceneObject(host):setCustomObjectName("Black Sun Mansion Concierge")
    SceneObject(host):setObjectMenuComponent("VluBlackSunMansionMenu")
    writeData("VluBlackSun:mansion:"..i,oid(b))
    writeData("VluBlackSun:mansionIndex:"..oid(b),i)
    if operationsHost then writeData("VluMansionOperations:host:"..oid(operationsHost),oid(b)) end
    writeData("VluBlackSun:mansionConcierge:"..oid(host),i)
    writeData("VluBlackSun:host:"..oid(host),i)
    createObserver(ENTEREDBUILDING,self.screenplayName,"entered",b)
    createObserver(EXITEDBUILDING,self.screenplayName,"exited",b)
    print("Vlu Black Sun: mansion ready on "..zone)
    return true
end
function VluBlackSunMansion:site(zone,point)
    -- Check the entire approximately32m footprint, not just an NPC spawn point.
    -- Each native query checks a20m collision sphere and no-build exclusion.
    -- Zero distance validates the requested coordinate; never force a spawn.
    for _,dx in ipairs({-16,0,16}) do
        for _,dy in ipairs({-16,0,16}) do
            local x,y=point[1]+dx,point[3]+dy
            if math.abs(x)>8100 or math.abs(y)>8100 then return false end
            local p=getVluMansionSpawnPoint(zone,x,y,0,0)
            if p==nil or math.abs(p[1]-x)>.01 or math.abs(p[3]-y)>.01
                or math.abs(p[2]-point[2])>1.5 or getCityRegionAt(zone,x,y)~=nil
                or getPlayerCitySpawnStatus(zone,x,y)~=0 then return false end
        end
    end
    return true
end
function VluBlackSunMansion:retrySpawn(unused,args)
    local i,attempt=(args or ""):match("^(%d+):(%d+)$")
    i,attempt=tonumber(i),tonumber(attempt)
    if not i or not VluBlackSunData.hubs[i] or not attempt or attempt>5 then return end
    local npc=getSceneObject(readData("VluBlackSun:hub:"..i))
    if npc==nil or self:spawn(i,npc) then return end
    if attempt<5 then
        createEvent(60000,self.screenplayName,"retrySpawn",nil,i..":"..(attempt+1))
    else
        printLuaError("Vlu Black Sun: mansion remains unavailable after safe placement retries for hub "..i)
    end
end
function VluBlackSunMansion:rememberExit(p,i)
    local npc=getSceneObject(readData("VluBlackSun:hub:"..i))
    if npc==nil then return false end
    writeScreenPlayData(p,self.screenplayName,"zone",SceneObject(npc):getZoneName())
    writeScreenPlayData(p,self.screenplayName,"x",tostring(SceneObject(npc):getWorldPositionX()))
    writeScreenPlayData(p,self.screenplayName,"z",tostring(SceneObject(npc):getWorldPositionZ()))
    writeScreenPlayData(p,self.screenplayName,"y",tostring(SceneObject(npc):getWorldPositionY()))
    writeScreenPlayData(p,self.screenplayName,"inside",tostring(i))
    return true
end
function VluBlackSunMansion:entered(b,p)
    if p==nil or not SceneObject(p):isPlayerCreature() then return 0 end
    local i=readData("VluBlackSun:mansionIndex:"..oid(b))
    if i>0 then self:rememberExit(p,i) end
    return 0
end
function VluBlackSunMansion:exited(b,p)
    if p~=nil and SceneObject(p):isPlayerCreature() then
        writeScreenPlayData(p,self.screenplayName,"inside","0")
    end
    return 0
end
function VluBlackSunMansion:enter(p,i)
    local b=self:building(i)
    if not VluBlackSun:ready(p) or CreatureObject(p):isInCombat() or b==nil
        or VluBlackSun:value(p,"contractRoute")~=0 or VluBlackSun:value(p,"travelReady")>os.time() then
        VluBlackSun:message(p,"Travel requires an available mansion, no combat or cargo, and a recovered ten-minute travel cooldown.")
        return false
    end
    local cell=BuildingObject(b):getCell(1)
    if cell==nil or not BuildingObject(b):isAllowedEntry(p)
        or not VluBlackSun:funds(p,VluBlackSunData.travelCost) then return false end
    if not VluBlackSun:beginTransaction(p,4) then return false end
    local origin={SceneObject(p):getZoneName(),SceneObject(p):getPositionX(),SceneObject(p):getPositionZ(),
        SceneObject(p):getPositionY(),SceneObject(p):getParentID()}
    -- Save a real outdoor escape before switching into an ephemeral cell.
    if not self:rememberExit(p,i) then VluBlackSun:save(p,"pending",0); return false end
    -- SceneObject() reuses one Lua wrapper. Resolve arguments BEFORE binding
    -- the player: nested SceneObject(b)/oid(cell) would retarget the receiver
    -- to the cell and try to move the room instead of the player.
    local destinationZone=SceneObject(b):getZoneName()
    local destinationCell=oid(cell)
    SceneObject(p):switchZone(destinationZone,0.333,1.100,-1.200,destinationCell)
    -- switchZone is synchronous. Native membership/TEF admission may eject.
    if SceneObject(p):getParentID()~=destinationCell then
        -- Do not turn a failed mansion transfer into a free trip to its planet.
        SceneObject(p):switchZone(origin[1],origin[2],origin[3],origin[4],origin[5])
        if origin[5]==0 then writeScreenPlayData(p,self.screenplayName,"inside","0") end
        VluBlackSun:save(p,"pending",0)
        VluBlackSun:message(p,"Mansion entry was unavailable. No credits were charged.")
        return false
    end
    VluBlackSun:debit(p,VluBlackSunData.travelCost)
    VluBlackSun:save(p,"travelReady",os.time()+VluBlackSunData.travelCooldown)
    VluBlackSun:save(p,"pending",0)
    VluBlackSun:message(p,"Welcome to the mansion. Speak to the concierge for services or a free exit.")
    return true
end
function VluBlackSunMansion:exit(p)
    if p==nil then return false end
    local zone=readScreenPlayData(p,self.screenplayName,"zone")
    local x=tonumber(readScreenPlayData(p,self.screenplayName,"x"))
    local z=tonumber(readScreenPlayData(p,self.screenplayName,"z"))
    local y=tonumber(readScreenPlayData(p,self.screenplayName,"y"))
    if not x or not y or not z or not isZoneEnabled(zone) then return false end
    SceneObject(p):switchZone(zone,x,z,y,0)
    if SceneObject(p):getParentID()==0 and SceneObject(p):getZoneName()==zone then
        writeScreenPlayData(p,self.screenplayName,"inside","0")
        return true
    end
    return false
end
function VluBlackSunMansion:recover(p)
    if (tonumber(readScreenPlayData(p,self.screenplayName,"inside")) or 0)>0 then self:exit(p) end
end
function VluBlackSunMansion:requestExit(p,args)
    local host=getSceneObject(tonumber(args) or 0)
    if p==nil or host==nil or readData("VluBlackSun:mansionConcierge:"..oid(host))==0 then return end
    if SceneObject(p):getParentID()~=SceneObject(host):getParentID()
        or SceneObject(p):getZoneName()~=SceneObject(host):getZoneName()
        or not SceneObject(p):isInRangeWithObject(host,8) then return end
    -- Exit deliberately does not require membership, money or travel cooldown.
    self:exit(p)
end
VluBlackSunMansionMenu={}
function VluBlackSunMansionMenu:fillObjectMenuResponse(obj,menu,p)
    LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Black Sun Syndicate Services")
    LuaObjectMenuResponse(menu):addRadialMenuItem(21,3,"Leave the Mansion (free)")
end
function VluBlackSunMansionMenu:handleObjectMenuSelect(obj,p,n)
    if p==nil or obj==nil then return 0 end
    if n==20 then createEvent(1,"VluBlackSun","showMenu",p,string.format("%d",oid(obj)))
    elseif n==21 then createEvent(1,"VluBlackSunMansion","requestExit",p,string.format("%d",oid(obj))) end
    return 0
end
