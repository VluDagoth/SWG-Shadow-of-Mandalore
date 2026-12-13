-- Private ephemeral interiors. Never use existing Corvette/temple instances or
-- player houses. Disabled until paired integration and runtime checks pass.
assert(VluExcavation and VluAdventureTravel,"Load adventure world and return journal first")
local Fields=dofile("scripts/screenplays/vlu_journal_field_objects.lua")
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function secure(p)
    SceneObject(p):setContainerInheritPermissionsFromParent(false)
    for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(p):clearContainerDefaultAllowPermission(permission)
        SceneObject(p):setContainerDefaultDenyPermission(permission)
    end
end
-- Coordinates are x,z,y and indexed by the exact captured portal layout.
-- First point is console, second is arrival; later points are hostile spawns.
local rooms={
    airlock={1,{-42.8,-.015,2.971},{-42.9,0,.1}},
    armory={54,{-2.233,-12,123.6},{9.5,-12,118.533},
        {-.567,-12,118.533},{-12.167,-12,123.467},{4.333,-12,118.533},
        {-9.8,-12,123.6},{-4.561,-12,118.706},{9.328,-12,123.428}},
    manifest={55,{6.833,-12,131.867},{-4.6,-12,134.133}},
    bridge={66,{2.198,0,150},{-.2,0,146.611}},
    foyer={1,{.333,1.1,-1.2},{-1.867,1.1,-2.2}},
    vault={9,{-4.567,-.9,8},{-1.433,-.9,10},
        {-7.467,-.9,10},{-2.533,-.9,5.8},{-5.667,-.9,5.6},{.8,-.9,9.8}},
    cipher={13,{-1,16.5,6.5},{2,16.5,9.633}},
    temple_entry={3,{-1.821,0,12.664},{1.731,0,10.887}},
    temple_hall={9,{-.924,0,-30.098},{.924,0,-34.341},
        {-3.066,0,-44.825},{-1.985,0,-41.742},{1.224,0,-24.246},
        {-4.49,0,-24.246},{4.701,0,-23.567},{-7.105,0,-22.239}},
    temple_guardian={11,{2.517,-6,-24.513},{-11.786,-6,-20.923},{12.803,-6,-20.924}},
    temple_archive={14,{-7.585,-6.424,-3.553},{-4.394,-6.424,-4.449}},
    clan_archive={15,{5.413,-6.424,-3.553},{8.609,-6.424,-4.449}},
}
VluAdventureInteriors=VluExcavation:new{}
VluAdventureInteriors.rooms=rooms
function VluAdventureInteriors:ready(p)
    if not p or not SceneObject(p):isPlayerCreature() then return false end
    local ghost=CreatureObject(p):getPlayerObject()
    return ghost and PlayerObject(ghost):isOnline() and not CreatureObject(p):isDead()
        and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isRidingMount()
end
function VluAdventureInteriors:near(p,obj,distance)
    return self:ready(p) and obj and SceneObject(p):getZoneName()==SceneObject(obj):getZoneName()
        and SceneObject(p):getParentID()==SceneObject(obj):getParentID()
        and SceneObject(p):isInRangeWithObject(obj,distance)
end
function VluAdventureInteriors:admitPlanet(zone)
    if self.routeId=="finale" then return zone=="mandalore" end
    return ({tatooine=true,lok=true,mandalore=true,chandrila=true})[zone]==true
end
function VluAdventureInteriors:request(anchor,args)
    local owner=args:match("^(%d+):0$");local p=owner and getSceneObject(owner)
    if not p or SceneObject(p):getParentID()~=0 then return end
    VluExcavation.request(self,anchor,args)
end
function VluAdventureInteriors:startContext(p,generation,journal)
    local context=VluExcavation.startContext(self,p,generation,journal)
    local membership=self:route().membership
    if membership then
        if readScreenPlayData(p,"VluFactionMembership",membership)~="1" then
            self:message(p,"This operation requires current "..(membership=="death_watch" and "Death Watch" or "Black Sun").." membership.")
            return nil
        end
        context.membership=membership
    end
    return context
end
function VluAdventureInteriors:findSite(p,zone)
    local function pointValid(point)
        if type(point)~="table" or #point~=3 then return false end
        for n=1,3 do
            local v=point[n]
            if type(v)~="number" or v~=v or math.abs(v)==math.huge then return false end
        end
        return true
    end
    for attempt=1,4 do
        local point=getVluMansionSpawnPoint(zone,SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY(),300,1200)
        if pointValid(point) then
            local valid=true
            for dx=-self.extentX,self.extentX,20 do
                for dy=-self.extentY,self.extentY,20 do
                    local x,y=point[1]+dx,point[3]+dy
                    if math.abs(x)>7900 or math.abs(y)>7900 or getCityRegionAt(zone,x,y) or
                        getPlayerCitySpawnStatus(zone,x,y)~=0 then valid=false;break end
                    local at=getVluMansionSpawnPoint(zone,x,y,0,0)
                    if not pointValid(at) or math.abs(at[1]-x)>.01 or math.abs(at[3]-y)>.01 or
                        math.abs(at[2]-point[2])>1.5 then valid=false;break end
                end
                if not valid then break end
            end
            if valid then return point end
        end
    end
end
function VluAdventureInteriors:stageEntered(owner,r)
    local p=getSceneObject(owner);local old=getSceneObject(r.console)
    if not self:ready(p) or not old then return false end
    if not r.building then
        if not VluAdventureTravel:remember(p,r.run) then return false end
        local b=spawnSceneObject(r.planet,self.buildingTemplate,SceneObject(old):getWorldPositionX(),
            SceneObject(old):getPositionZ(),SceneObject(old):getWorldPositionY(),0,0)
        if not b then return false end
        r.building=id(b)
        TangibleObject(b):setLuaStringData("vlu_excavation_generation",r.generation)
        secure(b)
        if BuildingObject(b):getTotalCellNumber()~=self.cellCount or BuildingObject(b):isPrivateStructure()~=true then return false end
        if BuildingObject(b):grantPermission("ENTRY",tonumber(owner))~=1 then return false end
        for n=1,self.cellCount do
            local cell=BuildingObject(b):getCell(n);if not cell then return false end
            secure(cell)
        end
        if not BuildingObject(b):isAllowedEntry(p) then return false end
        r.rotation=1+(math.floor(os.time()/86400)%3)
    end
    local building=getSceneObject(r.building)
    if not building then return false end
    local room=rooms[self.roomOrder[r.stage]]
    local cell=BuildingObject(building):getCell(room[1]);if not cell then return false end
    local point=room[2]
    local marker=self:spawnObjective(owner,r,point[1],point[2],point[3],SceneObject(cell):getObjectID())
    if not marker then return false end
    r.mobs[id(marker)]=true -- retain ownership even if transfer fails
    local arrival=room[3]
    SceneObject(p):switchZone(r.planet,arrival[1],arrival[2],arrival[3],SceneObject(cell):getObjectID())
    if SceneObject(p):getParentID()~=SceneObject(cell):getObjectID() then return false end
    SceneObject(p):teleport(arrival[1],arrival[2],arrival[3],SceneObject(cell):getObjectID())
    SceneObject(old):destroyObjectFromWorld()
    if SceneObject(old):getZoneName()~="" then return false end
    r.console=id(marker);r.mobs[r.console]=nil;r.cell=id(cell)
    self:message(p,"Look for "..Fields[self.routeId][r.stage].name.." in this room. Choose its marked action to proceed.")
    if (self.routeId=="heist" or self.vaultApproach) and r.stage==1 then
        self:message(p,"Choose stealth, slicing, a two-token bribe, or direct assault at the vault lock. Each route still faces the vault response team.")
    elseif (self.routeId=="challenge" or self.routeId=="finale") and r.stage==3 then
        self:message(p,({"Today's guardian resists cold; use heat.","Today's guardian resists electricity; use kinetic attacks.","Today's guardian resists acid; use energy attacks."})[r.rotation])
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluAdventureInteriors:enemyTemplate(r)
    if self.routeId=="boarding" then return "vlu_boarding_defender" end
    if self.routeId=="heist" then return "vlu_vault_response_"..(r.choice or "assault") end
    if r.stage==3 then return "vlu_ruin_guardian_"..r.rotation end
    return "vlu_ruin_defender"
end
function VluAdventureInteriors:spawnRaiders(owner,r)
    local room=rooms[self.roomOrder[r.stage]]
    local count=self:enemyCount(r)
    if type(count)~="number" or count~=math.floor(count) or count<0 or count>8 or (count>0 and #room<4) then return false end
    for n=1,count do
        local at=room[4+(n-1)%(#room-3)]
        local mob=spawnMobile(r.planet,self:enemyTemplate(r,n),-1,at[1],at[2],at[3],0,tonumber(r.cell))
        if not mob then return false end
        r.mobs[id(mob)]=false
        TangibleObject(mob):setLuaStringData("vlu_excavation_generation",r.generation)
        writeStringSharedMemory(self:worldKey(id(mob)),owner..":"..r.run..":"..r.stage)
        createObserver(OBJECTDESTRUCTION,self.screenplayName,"killed",mob)
        local p=getSceneObject(owner)
        if self:near(p,getSceneObject(r.console),100) then CreatureObject(mob):engageCombat(p) end
    end
    return true
end
function VluAdventureInteriors:pulse(owner,r)
    local p=getSceneObject(owner)
    local membership=self:route().membership
    local parent=p and getSceneObject(SceneObject(p):getParentID())
    if not self:ready(p) or not r.building or not getSceneObject(r.building) or
        not parent or SceneObject(parent):getParentID()~=tonumber(r.building) or
        (membership and readScreenPlayData(p,"VluFactionMembership",membership)~="1") then return false end
    -- Hazard affects only the consenting participant, never nearby players.
    if (self.routeId=="challenge" or self.routeId=="finale") and r.stage==3 and os.time()>=(r.hazardNext or 0) then
        r.hazardNext=os.time()+10
        local health=CreatureObject(p):getHAM(0)
        if health>1 then CreatureObject(p):inflictDamage(p,0,math.min(health-1,math.max(1,math.floor(health*.04))),0) end
        self:message(p,"The awakened ruin drains your strength. Defeat its guardian to silence it.")
    end
    return true
end
function VluAdventureInteriors:choose(_,args)
    local owner,object,choice=args:match("^(%d+):(%d+):([a-z]+)$")
    local state=self:load();local r=state and state.runs[owner];local p=owner and getSceneObject(owner)
    if (self.routeId~="heist" and not self.vaultApproach) or not r or r.closing or r.stage~=1 or r.channel>0 or r.console~=object or
        not self:near(p,getSceneObject(object),8) or CreatureObject(p):isInCombat() or
        not self:route().stages[1].choices[choice] then return end
    if choice=="stealth" and not CreatureObject(p):hasSkill("outdoors_ranger_master") and
        not CreatureObject(p):hasSkill("combat_smuggler_master") then self:message(p,"Stealth entry requires Master Ranger or Master Smuggler.");return end
    if choice=="slicing" and not CreatureObject(p):hasSkill("combat_smuggler_master") then
        self:message(p,"Slicing entry requires Master Smuggler.");return
    end
    r.choice=choice;self:save(state);self:message(p,"Approach selected: "..choice..". Use Continue to execute it.")
end
function VluAdventureInteriors:canUse(owner,r)
    if (self.routeId=="heist" or self.vaultApproach) and r.stage==1 then
        if not r.choice then self:message(getSceneObject(owner),"Select an approach first.");return false end
        local p=getSceneObject(owner);local backend=p and A.native(p);local j=backend and A.load(backend,owner,C)
        if r.choice=="stealth" and not CreatureObject(p):hasSkill("outdoors_ranger_master") and
            not CreatureObject(p):hasSkill("combat_smuggler_master") then return false end
        if r.choice=="slicing" and not CreatureObject(p):hasSkill("combat_smuggler_master") then return false end
        if not j or (r.choice=="bribery" and j.tokens<2) then self:message(p,"The security bribe costs two expedition tokens.");return false end
    end
    return true
end
function VluAdventureInteriors:advance(owner,r,evidence)
    evidence.choice=r.choice
    return VluExcavation.advance(self,owner,r,evidence)
end
function VluAdventureInteriors:cleanupJournal(owner,r)
    local p=getSceneObject(owner)
    if p then
        local backend=A.native(p);local j=backend and A.load(backend,owner,C)
        if j and j.escape and not VluAdventureTravel:recover(p) then return false end
    end
    return VluExcavation.cleanupJournal(self,owner,r)
end
function VluAdventureInteriors:cleanup(owner,r)
    local ready=VluExcavation.cleanup(self,owner,r)
    local b=r.building and getSceneObject(r.building)
    if b then
        if TangibleObject(b):getLuaStringData("vlu_excavation_generation")~=r.generation then return false end
        -- Never delete a building around a player, pet or unowned dropped item.
        -- Offline occupants retain an empty, private shell until safe recovery.
        for n=1,BuildingObject(b):getTotalCellNumber() do
            local cell=BuildingObject(b):getCell(n)
            if cell and SceneObject(cell):getContainerObjectsSize()>0 then return false end
        end
        SceneObject(b):destroyObjectFromWorld()
        if SceneObject(b):getZoneName()~="" then return false end
    end
    return ready
end
for _,row in ipairs({
    {"VluBoardingRaid","boarding","Boarding Raid","corvette",66,60,180,{"airlock","armory","manifest","bridge"}},
    {"VluObsidianHeist","heist","Obsidian Vault","mansion",14,20,20,{"foyer","vault","cipher","foyer"}},
    {"VluRuinsChallenge","challenge","Ruins Challenge","temple",15,40,60,{"temple_entry","temple_hall","temple_guardian","temple_archive"}},
    {"VluShipmentFinale","finale","Shipment Legacy","temple",15,40,60,{"temple_entry","temple_hall","temple_guardian","clan_archive"}},
}) do
    _G[row[1]]=VluAdventureInteriors:new{screenplayName=row[1],routeId=row[2],label=row[3],
        buildingTemplate="object/building/general/vlu_adventure_"..row[4]..".iff",cellCount=row[5],
        extentX=row[6],extentY=row[7],roomOrder=row[8],fieldMenu="VluAdventureInteriorMenu"}
    registerScreenPlay(row[1],false)
end
VluAdventureInteriorMenu={}
local handlers={VluConvoyEscort=true,VluConvoyRaid=true,VluCantinaIntelligence=true,VluWalkerBoarding=true,VluBoardingRaid=true,VluObsidianHeist=true,VluRuinsChallenge=true,VluShipmentFinale=true,
    VluPrisonShip=true,VluSiegeFoundry=true,VluTreasuryVault=true,VluSubglacialStation=true,VluSlaverCitadel=true}
local function handler(obj)
    local name=TangibleObject(obj):getLuaStringData("vlu_adventure_controller")
    return handlers[name] and _G[name] or nil
end
function VluAdventureInteriorMenu:fillObjectMenuResponse(obj,response,p)
    if not obj or not p or TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return end
    LuaObjectMenuResponse(response):addRadialMenuItem(20,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
    LuaObjectMenuResponse(response):addRadialMenuItem(21,3,"Abort and return safely")
    local h=handler(obj)
    local state=h and h:load()
    local run=state and state.runs[id(p)]
    if h and run and not run.closing and run.stage==1 and run.channel==0 and run.console==id(obj)
        and (h==VluObsidianHeist or h.vaultApproach) then
        for n,label in ipairs({"Stealth approach","Slice security","Bribe security (2 expedition tokens)","Direct assault"}) do
            LuaObjectMenuResponse(response):addRadialMenuItem(29+n,3,label)
        end
    end
end
function VluAdventureInteriorMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return 0 end
    local h=handler(obj);if not h or not h:near(p,obj,8) then return 0 end
    if selection==20 then h:queue("use",p,obj)
    elseif selection==21 then h:queue("cancel",p,obj)
    elseif h==VluObsidianHeist or h.vaultApproach then
        local choice=({[30]="stealth",[31]="slicing",[32]="bribery",[33]="assault"})[selection]
        local anchor=getSceneObject(readData(h:worldKey("controller")))
        if choice and anchor then createEvent(1,h.screenplayName,"choose",anchor,id(p)..":"..id(obj)..":"..choice) end
    end
    return 0
end
