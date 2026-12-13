VluPlanetaryLegends = ScreenPlay:new {screenplayName="VluPlanetaryLegends",numberOfActs=1}
local L=VluPlanetaryLegends
registerScreenPlay("VluPlanetaryLegends",true)

local sites={
    glass={"tatooine",3540,-5840,"A trail of glass fused into the sand"},
    basilisk={"mandalore",-3410,2880,"Rusted Death Watch forge tracks"},
    keeper={"dathomir",4290,-3150,"A bell echoes from the canyon below"},
    maw={"hoth",-2900,3780,"Tauntaun tracks disappear beneath the ice shelf"},
    collector={"hutta",3120,-2780,"Abandoned pumping station"},
}
local rooms={
    outer={2,-22.5,-29.5,-33}, middle={6,-108.4,-51.8,-62.6},
    inner={10,-175.6,-49.8,-72.9}, arena={29,-52.4,-65.3,-229.2},
}
local controls={
    glass={{"rock","Exposed bedrock","arena"}},
    basilisk={{"wake","Forge ignition","arena"}},
    keeper={{"bell1","Iron bell","outer"},{"bell2","Silver bell","middle"},{"bell3","Obsidian bell","inner"}},
    maw={{"ice","Hanging ice pillar","arena"}},
    collector={{"pump1","Intake pump","outer"},{"pump2","Sump pump","middle"},{"pump3","Vault pump","inner"},
        {"cache","Marked contraband vault","arena"}},
}
local ids={"glass","basilisk","keeper","maw","collector"}
local bellSound="sound/vlu_keeper_bell.snd"
local function key(k,field) return "vluLegends:"..k..":"..field end
local function get(k,f) return readData(key(k,f)) end
local function set(k,f,v) writeData(key(k,f),v) end
local function obj(k,f)
    local id=get(k,f)
    if id~=0 then return getSceneObject(id) end
end
local function alive(p) return p and not CreatureObject(p):isDead() end
local function say(player,message) CreatureObject(player):sendSystemMessage(message) end
local function announce(center,message)
    for _,p in ipairs(SceneObject(center):getPlayersInRange(100) or {}) do say(p,message) end
end
local function coords(k,room,dx,dy)
    local r=rooms[room]
    if k=="glass" then
        local anchor=obj(k,"entry")
        local x=SceneObject(anchor):getWorldPositionX()+45+dx
        local y=SceneObject(anchor):getWorldPositionY()+dy
        local at=getSpawnPoint(sites[k][1],x,y,0,1,true)
        if at then return at[1],at[2],at[3],0 end
        return x,SceneObject(anchor):getWorldPositionZ(),y,0
    end
    return r[2]+dx,r[3],r[4]+dy,get(k,room)
end
local function spawn(k,id,room,dx,dy,role)
    local x,z,y,cell=coords(k,room,dx,dy)
    local p=spawnMobile(sites[k][1],"vlu_legend_"..id,-1,x,z,y,0,cell)
    if p then
        set(k,role,SceneObject(p):getObjectID())
        writeStringData(key(SceneObject(p):getObjectID(),"site"),k)
    end
    return p
end
local function tagControl(p,k,role,label)
    SceneObject(p):setCustomObjectName(label)
    SceneObject(p):setObjectMenuComponent("VluLegendMenu")
    local id=SceneObject(p):getObjectID()
    writeStringData(key(id,"site"),k)
    writeStringData(key(id,"role"),role)
    set(k,role,id)
end
local function siteOf(p) return readStringData(key(SceneObject(p):getObjectID(),"site")) end
local function roleOf(p) return readStringData(key(SceneObject(p):getObjectID(),"role")) end
local function award(p,k,group)
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv or SceneObject(inv):isContainerFullRecursive() then return false end
    local before=SceneObject(inv):getContainerObjectsSize()
    createLoot(inv,group,350,true)
    return SceneObject(inv):getContainerObjectsSize()>before
end
local function claim(p,k)
    local balance=tonumber(readScreenPlayData(p,L.screenplayName,k)) or 0
    if balance<=0 then return end
    if award(p,k,"vlu_legend_"..k) then
        writeScreenPlayData(p,L.screenplayName,k,tostring(balance-1))
        say(p,"You received the legend's signature material.")
    else
        say(p,"Your material is reserved. Make room and claim it at the entrance.")
    end
end
local function credit(k,p)
    if p and SceneObject(p):isCreatureObject() and not SceneObject(p):isPlayerCreature() then p=CreatureObject(p):getOwner() end
    if not p or not SceneObject(p):isPlayerCreature() then return end
    local function mark(member)
        if not member or not SceneObject(member):isPlayerCreature() or not SceneObject(member):isInRangeWithObject(p,90) then return end
        local id=SceneObject(member):getObjectID()
        if get(k,"qualified:"..id)==1 then return end
        set(k,"qualified:"..id,1)
        local roster=key(k,"roster")
        writeStringData(roster,(readStringData(roster) or "").." "..tostring(id))
    end
    mark(p)
    for i=0,CreatureObject(p):getGroupSize()-1 do mark(CreatureObject(p):getGroupMember(i)) end
end
local function prop(k,room,path,dx,dz,dy)
    local x,z,y,cell=coords(k,room,dx,dy)
    return spawnSceneObject(sites[k][1],path,x,z+dz,y,cell,0)
end
local stationProps={
    {"outer","object/static/item/item_turbine_generator.iff"},
    {"middle","object/static/item/item_cage_bamboo.iff"},
    {"inner","object/static/structure/tatooine/debris_tatt_crate_metal_1.iff"},
}
function L:flood()
    for i,row in ipairs(stationProps) do
        local p=prop("collector",row[1],"object/static/particle/pt_waterfall_spray_small.iff",0,0.05,0)
        if p then set("collector","water"..i,SceneObject(p):getObjectID()) end
    end
end
function L:dress(k,at)
    local zone=sites[k][1]
    if k=="collector" then
        prop(k,"outer","object/static/item/item_turbine_generator.iff",4,0,1)
    elseif k=="basilisk" then
        for _,room in ipairs({"outer","middle","inner"}) do
            prop(k,room,"object/tangible/crafting/station/weapon_station.iff",-2,0,1)
            prop(k,room,"object/static/particle/pt_poi_droid_weld_sparks.iff",-2,1,1)
        end
    elseif k=="maw" then
        prop(k,"arena","object/static/structure/general/cave_column_ice_style_01.iff",3,0,1)
        prop(k,"inner","object/static/structure/general/cave_stalagmite_ice_style_02.iff",-4,0,2)
    elseif k=="glass" then
        prop(k,"arena","object/static/terrain/tatooine/rock_spire_smooth_tatooine_style_1.iff",17,-2,2)
    end
    if k=="glass" or k=="maw" then
        local path=k=="glass" and "object/tangible/furniture/decorative/vlu_fused_sand.iff"
            or "object/tangible/furniture/decorative/vlu_tauntaun_tracks.iff"
        for i=1,6 do
            local point=getSpawnPoint(zone,at[1]-8*i,at[3]+i%2,0,1,true)
            if point then
                local marker=spawnSceneObject(zone,path,point[1],point[2],point[3],0,0)
                if marker then SceneObject(marker):setCustomObjectName(sites[k][4]) end
            end
        end
    elseif k=="keeper" then
        local area=spawnActiveArea(zone,"object/active_area.iff",at[1],at[2],at[3],90,0)
        if area then createObserver(ENTEREDAREA,self.screenplayName,"hearBell",area) end
    end
end
function L:hearBell(area,p)
    if p and SceneObject(p):isPlayerCreature() then
        CreatureObject(p):playMusicMessage(bellSound)
        say(p,"A lone bell rings from beneath the canyon floor.")
    end
    return 0
end
function L:start()
    for _,k in ipairs(ids) do
        local s=sites[k]
        if isZoneEnabled(s[1]) then self:buildSite(k) end
    end
end
function L:buildSite(k)
    local s=sites[k]
    local at=getSpawnPoint(s[1],s[2],s[3],6,30,false)
    if not at then printLuaError("No legend site for "..k);return end
    local entry=spawnSceneObject(s[1],"object/tangible/terminal/terminal_ballot_box.iff",at[1],at[2],at[3],0,0)
    if not entry then return end
    tagControl(entry,k,"entry",s[4])
    if k~="glass" then
        local floor=getSpawnPoint(s[1],at[1]+12,at[3],1,3,true)
        if not floor then return end
        local x,y=floor[1],floor[3]
        local building=k=="maw" and "object/building/general/cave_03_ice.iff" or "object/building/general/cave_03_damprock.iff"
        local cave=spawnSceneObject(s[1],building,x,floor[2],y,0,0)
        if not cave then return end
        for name,r in pairs(rooms) do
            local cell=BuildingObject(cave):getCell(r[1])
            if not cell then printLuaError("Missing legend chamber "..k.."/"..name);return end
            set(k,name,SceneObject(cell):getObjectID())
        end
    end
    for _,row in ipairs(controls[k]) do
        local x,z,y,cell=coords(k,row[3],k=="glass" and 14 or 3,2)
        local path="object/tangible/terminal/terminal_ballot_box.iff"
        if row[1]=="rock" then path="object/tangible/furniture/decorative/vlu_fused_sand.iff" end
        if row[1]=="ice" then path="object/tangible/dungeon/cave_stalagmite_ice_style_01.iff" end
        if row[1]=="cache" then path="object/tangible/container/loot/placable_loot_crate_tech_chest.iff" end
        if row[1]:match("^bell") then path="object/tangible/furniture/ep3_rewards/wke_windchime.iff" end
        local p=spawnSceneObject(s[1],path,x,z,y,cell,0)
        if p then tagControl(p,k,row[1],row[2]) end
    end
    self:dress(k,at)
    self:reset(nil,k)
end
function L:reset(_,k)
    set(k,"exposed",0);set(k,"charge",0);set(k,"next",0)
    set(k,"pump",0);set(k,"cacheChoice",0);set(k,"phase",0);set(k,"call",0)
    set(k,"open",1)
    if k=="collector" then
        for i=1,3 do
            self:removeProp(obj(k,"revealed"..i))
            deleteData(key(k,"revealed"..i))
        end
        self:flood()
    elseif k=="basilisk" then
        spawn(k,"dormant","arena",0,0,"dormant")
    end
    if k=="keeper" or k=="basilisk" then
        for i,room in ipairs({"outer","middle","inner"}) do
            local role="guard"..i
            if not alive(obj(k,role)) then
                local guard=spawn(k,k=="keeper" and ("guardian"..i) or "smith",room,0,0,role)
                if guard then createObserver(OBJECTDESTRUCTION,self.screenplayName,"guardKilled",guard) end
            end
        end
    end
    if k~="basilisk" and k~="collector" then self:awaken(k) end
end
function L:guardKilled(guard,killer)
    local k=siteOf(guard)
    if alive(obj(k,"boss")) or get(k,"open")==1 then credit(k,killer) end
    return 1
end
function L:awaken(k)
    if get(k,"open")~=1 then return end
    set(k,"open",0)
    local p=spawn(k,k,"arena",0,0,"boss")
    if not p then set(k,"open",1);return end
    if k=="maw" then
        SceneObject(p):setObjectMenuComponent("VluMawSampleMenu")
    end
    if k=="basilisk" then
        self:removeProp(obj(k,"dormant"))
        deleteData(key(k,"dormant"))
        for i=1,2 do spawn(k,"cannon","arena",i==1 and -4 or 4,1,"gun"..i) end
    end
    createObserver(DAMAGERECEIVED,self.screenplayName,"damage",p)
    createObserver(OBJECTDESTRUCTION,self.screenplayName,"death",p)
end
function L:damage(boss,attacker,damage)
    if not alive(boss) then return 0 end
    local k=siteOf(boss)
    credit(k,attacker)
    if attacker and attacker~=boss and damage and damage>0 and get(k,"exposed")>=os.time()
        and SceneObject(attacker):isInRangeWithObject(boss,8) then
        local c=CreatureObject(boss)
        c:setHAM(0,math.max(1,c:getHAM(0)-math.floor(damage/2)))
    end
    if get(k,"next")>os.time() then return 0 end
    set(k,"next",os.time()+18)
    local phase=get(k,"phase")+1
    set(k,"phase",phase)
    if k=="glass" then
        announce(boss,"A ridge of sand races toward you. Reach the exposed bedrock!")
        local c=SceneObject(boss)
        set(k,"burrowed",1)
        c:teleport(c:getPositionX(),c:getPositionZ()-8,c:getPositionY(),0)
        createEvent(1000,self.screenplayName,"ridge",boss,"1")
        createEvent(5000,self.screenplayName,"erupt",boss,"")
    elseif k=="maw" then
        announce(boss,"The White Maw lowers its shoulder. Strike the hanging ice to draw its charge!")
        set(k,"charge",os.time()+6)
        createEvent(6000,self.screenplayName,"charge",boss,"")
    elseif k=="keeper" then
        local n=1+(phase-1)%3
        set(k,"call",n)
        announce(boss,"Silence the "..({"iron","silver","obsidian"})[n].." bell before the guardian answers!")
        createEvent(12000,self.screenplayName,"summon",boss,tostring(n))
    elseif k=="basilisk" then
        for i=1,3 do
            if alive(obj(k,"guard"..i)) then
                local c=CreatureObject(boss)
                c:setHAM(0,math.min(c:getMaxHAM(0),c:getHAM(0)+300000))
            end
        end
        if alive(obj(k,"gun1")) then
            announce(boss,"The port cannon sweeps the chamber.")
            for _,p in ipairs(SceneObject(boss):getPlayersInRange(35) or {}) do
                if SceneObject(p):getParentID()==SceneObject(boss):getParentID() then
                    CreatureObject(boss):inflictDamage(p,0,10000,1)
                end
            end
        end
        if alive(obj(k,"gun2")) and attacker and SceneObject(attacker):isCreatureObject() then
            CreatureObject(boss):inflictDamage(attacker,0,18000,1)
        end
    end
    return 0
end
function L:ridge(boss,step)
    if not alive(boss) then return end
    local rock=obj("glass","rock")
    if not rock then return end
    local c,r=SceneObject(boss),SceneObject(rock)
    local x,y=c:getPositionX(),c:getPositionY()
    local n=tonumber(step)
    local z=getTerrainHeight(boss,x,y)
    local ridge=spawnSceneObject("tatooine","object/static/structure/general/cave_stalagmite_damprock_s01_small.iff",x,z,y,0,0)
    if ridge then createEvent(1300,self.screenplayName,"removeProp",ridge,"") end
    c:teleport(x+(r:getPositionX()-x)/(5-n),z-8,y+(r:getPositionY()-y)/(5-n),0)
    if n<4 then createEvent(900,self.screenplayName,"ridge",boss,tostring(n+1)) end
end
function L:removeProp(p)
    if p then SceneObject(p):destroyObjectFromWorld() end
end
function L:erupt(boss)
    if not alive(boss) then return end
    set("glass","burrowed",0)
    local c=SceneObject(boss)
    c:teleport(c:getPositionX(),getTerrainHeight(boss,c:getPositionX(),c:getPositionY()),c:getPositionY(),0)
    local rock=obj("glass","rock")
    local lodged=false
    for _,p in ipairs(SceneObject(boss):getPlayersInRange(55) or {}) do
        if rock and SceneObject(p):isInRangeWithObject(rock,7) then lodged=true
        else CreatureObject(boss):inflictDamage(p,0,24000,1) end
    end
    if lodged then createEvent(8000,self.screenplayName,"stand",boss,"");set("glass","exposed",os.time()+8);CreatureObject(boss):setPosture(KNOCKEDDOWN);announce(boss,"Its jaws are lodged in the bedrock. Close in!") end
end
function L:stand(boss)
    if alive(boss) then CreatureObject(boss):setPosture(UPRIGHT) end
end
function L:charge(boss)
    if not alive(boss) then return end
    if get("maw","charge")==0 then
        local pillar=obj("maw","ice")
        local c=SceneObject(pillar)
        SceneObject(boss):teleport(c:getPositionX(),c:getPositionZ(),c:getPositionY(),c:getParentID())
        local rubble=prop("maw","arena","object/tangible/dungeon/cave_stalagmite_ice_style_01.iff",0,0,1)
        if rubble then createEvent(10000,self.screenplayName,"removeProp",rubble,"") end
        createEvent(10000,self.screenplayName,"stand",boss,"")
        set("maw","exposed",os.time()+10)
        CreatureObject(boss):setPosture(KNOCKEDDOWN)
        CreatureObject(boss):inflictDamage(boss,0,350000,0)
        announce(boss,"Ice crashes down and exposes the Maw's wounded shoulder.")
    else
        for _,p in ipairs(SceneObject(boss):getPlayersInRange(20) or {}) do
            if SceneObject(p):getParentID()==SceneObject(boss):getParentID() then CreatureObject(boss):inflictDamage(p,0,28000,1) end
        end
    end
end
function L:summon(boss,n)
    if not alive(boss) or get("keeper","call")~=tonumber(n) then return end
    set("keeper","call",0)
    local role="echo"..n
    if not alive(obj("keeper",role)) then spawn("keeper","guardian"..n,"arena",3,1,role) end
end
function L:death(boss,killer)
    local k=siteOf(boss)
    if get(k,"boss")~=SceneObject(boss):getObjectID() then return 1 end
    if k=="glass" and get(k,"burrowed")==1 then
        local c=SceneObject(boss)
        c:teleport(c:getPositionX(),getTerrainHeight(boss,c:getPositionX(),c:getPositionY()),c:getPositionY(),0)
        set(k,"burrowed",0)
    end
    credit(k,killer)
    set(k,"boss",0)
    for id in (readStringData(key(k,"roster")) or ""):gmatch("%d+") do
        local p=getSceneObject(tonumber(id))
        deleteData(key(k,"qualified:"..id))
        if p then
            local balance=tonumber(readScreenPlayData(p,self.screenplayName,k)) or 0
            writeScreenPlayData(p,self.screenplayName,k,tostring(balance+1))
            claim(p,k)
        end
    end
    writeStringData(key(k,"roster"),"")
    local inv=SceneObject(boss):getSlottedObject("inventory")
    if inv and k=="basilisk" and alive(obj(k,"gun1")) and alive(obj(k,"gun2")) and getRandomNumber(100)<=35 then
        createLoot(inv,"vlu_legend_cannon",350,true)
    elseif inv and k=="collector" and get(k,"cacheChoice")>0 then
        createLoot(inv,({"pistols","heavy_weapons","armor_all"})[get(k,"cacheChoice")],350,true)
    end
    for _,f in ipairs({"gun1","gun2","echo1","echo2","echo3","vaultBeast"}) do
        local p=obj(k,f)
        if alive(p) then SceneObject(p):destroyObjectFromWorld() end
        deleteData(key(k,f))
    end
    createEvent(7200000,self.screenplayName,"reset",nil,k)
    return 1
end
VluLegendMenu={}
function VluLegendMenu:fillObjectMenuResponse(o,m,p)
    local role=roleOf(o)
    local menu=LuaObjectMenuResponse(m)
    if role=="cache" then
        for i,label in ipairs({"Open pistol cache","Open heavy weapon cache","Open armor cache"}) do menu:addRadialMenuItem(19+i,3,label) end
    else
        local labels={entry="Inspect the trail and collect earned material",wake="Wake the Basilisk",ice="Strike the ice",rock="Inspect exposed rock"}
        menu:addRadialMenuItem(20,3,labels[role] or (role:match("^bell") and "Silence the bell" or "Drain the next chamber"))
    end
end
function VluLegendMenu:handleObjectMenuSelect(o,p,n)
    if not o or not alive(p) or not SceneObject(p):isPlayerCreature() or not SceneObject(p):isInRangeWithObject(o,8) then return 0 end
    local k,role=siteOf(o),roleOf(o)
    if SceneObject(p):getParentID()~=SceneObject(o):getParentID() then return 0 end
    if role=="cache" and n>=20 and n<=22 and alive(obj(k,"boss")) and get(k,"cacheChoice")==0 then
        if spawn(k,"vault_beast","arena",2,0,"vaultBeast") then set(k,"cacheChoice",n-19);credit(k,p);say(p,"The cache opens. Its guardian is loose!") end
    elseif n==20 then
        if role=="entry" then
            claim(p,k);say(p,sites[k][4])
            if k=="keeper" then CreatureObject(p):playMusicMessage(bellSound) end
        elseif role=="wake" then L:awaken(k);credit(k,p)
        elseif role=="ice" and alive(obj(k,"boss")) and get(k,"charge")>=os.time() then set(k,"charge",0);credit(k,p)
        elseif role:match("^bell") then
            local i=tonumber(role:sub(5))
            if get(k,"call")==i and not alive(obj(k,"guard"..i)) then
                set(k,"call",0);credit(k,p);say(p,"The bell falls silent.")
            else say(p,"Defeat its guardian and listen for the Bell-Keeper's call.") end
        elseif role:match("^pump") and get(k,"open")==1 then
            local i=tonumber(role:sub(5))
            if get(k,"pump")==i-1 then
                credit(k,p)
                set(k,"pump",i)
                L:removeProp(obj(k,"water"..i))
                deleteData(key(k,"water"..i))
                local row=stationProps[i]
                local revealed=prop(k,row[1],row[2],-3,0,2)
                if revealed then set(k,"revealed"..i,SceneObject(revealed):getObjectID()) end
                say(p,"The water recedes another level.")
                if i==3 then L:awaken(k);credit(k,p) end
            else say(p,"Follow the pumps from the intake toward the vault.") end
        elseif role=="rock" then say(p,"Stay within seven meters of the exposed rock when the sand starts to move.") end
    end
    return 0
end
VluLegendTrophyMenu={}
function VluLegendTrophyMenu:fillObjectMenuResponse(o,m,p)
    LuaObjectMenuResponse(m):addRadialMenuItem(20,3,"Ring the Keeper's bell")
end
function VluLegendTrophyMenu:handleObjectMenuSelect(o,p,n)
    if o and p and n==20 and SceneObject(p):isInRangeWithObject(o,8) then
        CreatureObject(p):playMusicMessage(bellSound)
    end
    return 0
end

VluMawSampleMenu={}
function VluMawSampleMenu:fillObjectMenuResponse(o,m,p)
    LuaObjectMenuResponse(m):addRadialMenuItem(20,3,"Take a living White Maw DNA sample")
end
function VluMawSampleMenu:handleObjectMenuSelect(o,p,n)
    if n~=20 or not alive(o) or not alive(p) or not SceneObject(p):isInRangeWithObject(o,8)
        or SceneObject(o):getObjectID()~=get("maw","boss") then return 0 end
    local handler=CreatureObject(p)
    if not (handler:hasSkill("outdoors_bio_engineer_novice") or handler:hasSkill("outdoors_creaturehandler_novice")) then
        say(p,"Creature handling or bio-engineering training is required.")
    elseif get("maw","exposed")<os.time() then say(p,"Draw its charge into the ice pillar to expose a sampling site.")
    elseif readScreenPlayData(p,L.screenplayName,"sample")==tostring(SceneObject(o):getObjectID()) then
        say(p,"You already have a viable sample from this White Maw.")
    else
        local inv=SceneObject(p):getSlottedObject("inventory")
        if inv and not SceneObject(inv):isContainerFullRecursive()
            and giveItem(inv,"object/tangible/deed/pet_deed/vlu_white_maw_specimen.iff",-1) then
            writeScreenPlayData(p,L.screenplayName,"sample",tostring(SceneObject(o):getObjectID()))
            credit("maw",p)
            say(p,"Your living DNA sample yields a White Maw wampa specimen.")
        else say(p,"Make room for the specimen and try again.") end
    end
    return 0
end
