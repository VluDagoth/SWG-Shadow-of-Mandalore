VluOpenBattles=ScreenPlay:new{screenplayName="VluOpenBattles"}
registerScreenPlay("VluOpenBattles",true)
local B=VluOpenBattles
local sites=dofile("scripts/screenplays/vlu_battle_sites.lua")
local ns=B.screenplayName
local mapTable="object/tangible/furniture/all/frn_all_desk_map_table.iff"
local trailLight="object/tangible/camp/camp_lantern_s1.iff"
local equipment={
    cannon="component/structure/generator_turbine", relay="furniture/decorative/radio",
    crossing="camp/camp_light_s1", hospital="camp/camp_cot_s1", charges="loot/quest/quest_satchel_charge",
    power="component/structure/generator_turbine", target="furniture/decorative/radio", ship="ship/interior_components/escape_pod_hatch",
    trail="loot/misc/loot_skull_bol", shelter="camp/camp_tent_s1", snare="scout/trap/trap_webber",
    crane="component/structure/generator_turbine", furnace="furniture/decorative/slave_brazier",
}
local crewStations={keren="furniture/all/frn_all_toolchest_med_s01", hoth="camp/camp_crate_s1",
    canopy="camp/campfire_logs_fresh", ash="loot/misc/cage_s01"}
local function key(k,v) return ns..":"..k..":"..v end
local function get(k,v) return readData(key(k,v)) end
local function set(k,v,n) writeData(key(k,v),n) end
local function object(k,v)
    local id=get(k,v)
    if id~=0 then return getSceneObject(id) end
end
local function id(o) return SceneObject(o):getObjectID() end
local function tell(p,text) CreatureObject(p):sendSystemMessage(text) end
local function alive(p) return p and not CreatureObject(p):isDead() end
local function players(o,r)
    return o and SceneObject(o):getPlayersInRange(r) or {}
end
local function announce(k,text)
    for _,p in ipairs(players(object(k,"post"),210)) do
        if SceneObject(p):getParentID()==0 then tell(p,sites[k].name.." — "..text) end
    end
end
local function near(a,b,r)
    return a and b and SceneObject(a):getZoneName()==SceneObject(b):getZoneName()
        and SceneObject(a):getParentID()==SceneObject(b):getParentID() and SceneObject(a):isInRangeWithObject(b,r)
end
local function side(p)
    if TangibleObject(p):isRebel() then return 1 end
    if TangibleObject(p):isImperial() then return 2 end
    return 0
end
local function eligible(k,p)
    return p and SceneObject(p):isPlayerCreature() and near(p,object(k,"post"),230)
        and (k~="hoth" or (side(p)>0 and (get(k,"winner")==0 or get(k,"winner")==side(p))))
end
local function track(k,p)
    if not p then return end
    if SceneObject(p):isCreatureObject() and not SceneObject(p):isPlayerCreature() then p=CreatureObject(p):getOwner() end
    if not eligible(k,p) then return end
    local round=get(k,"round")
    if get(k,"phase")==0 or round==0 then return end
    local pid=string.format("%d",id(p))
    if get(k,"participant"..pid)==round then return end
    set(k,"participant"..pid,round)
    if k=="hoth" then set(k,"side"..pid,side(p)) end
    dropObserver(HEALINGRECEIVED,ns,"healed",p)
    createObserver(HEALINGRECEIVED,ns,"healed",p)
    createEvent(1,ns,"addParticipant",object(k,"post"),string.format("%d:%s",round,pid))
end
-- All roster appends and the final tally take the same field-post task lock.
function B:addParticipant(post,args)
    local k=readStringData(key(id(post),"site"))
    local stamp,pid=args:match("^(%d+):(%d+)$")
    if not sites[k] or get(k,"round")~=tonumber(stamp) or get(k,"participant"..pid)~=tonumber(stamp) then return end
    if get(k,"listed"..pid)==tonumber(stamp) then return end
    set(k,"listed"..pid,tonumber(stamp))
    writeStringData(key(k,"roster"),(readStringData(key(k,"roster")) or "").." "..pid)
end
local function rewards(k,winner)
    if k=="hoth" and winner==2 then return "flightplate","chest" end
    return sites[k].material,sites[k].signature
end
local function record(p,item)
    local raw=readScreenPlayData(p,ns,item)
    if not raw or raw=="" then return {0,0,0,0} end
    local stamp,wins,materials,signatures=raw:match("^(%d+):(%d+):(%d+):(%d+)$")
    if stamp then return {tonumber(stamp),tonumber(wins),tonumber(materials),tonumber(signatures)} end
end
local function persist(p,item,rec)
    writeScreenPlayData(p,ns,item,table.concat(rec,":"))
end
local function dispense(p,group)
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv or SceneObject(inv):isContainerFullRecursive() then return false end
    local before=SceneObject(inv):getContainerObjectsSize()
    createLoot(inv,"vlu_front_"..group,350,true)
    return SceneObject(inv):getContainerObjectsSize()>before
end
local function claim(k,p)
    for _,sideId in ipairs(k=="hoth" and {1,2} or {0}) do
        local mat,item=rewards(k,sideId)
        local rec=record(p,item)
        if not rec then tell(p,"Your battle reward record needs review.");return end
        for slot=3,4 do
            if rec[slot]>0 then
                if not dispense(p,slot==3 and mat or item) then
                    tell(p,"Your battle reward is reserved. Return to the field post with inventory space.")
                    return
                end
                rec[slot]=rec[slot]-1;persist(p,item,rec)
            end
        end
    end
end
function B:awardVictory(p,args)
    local k,team,stamp=args:match("^(%a+):(%d+):(%d+)$")
    if not p or not sites[k] then return end
    local _,item=rewards(k,tonumber(team))
    local rec=record(p,item)
    if not rec or rec[1]>=tonumber(stamp) then return end
    rec[1]=tonumber(stamp);rec[2]=rec[2]+1;rec[3]=rec[3]+1
    if rec[2]%5==0 or getRandomNumber(100)<=15 then rec[4]=rec[4]+1 end
    persist(p,item,rec)
    local ghost=CreatureObject(p):getPlayerObject()
    if ghost and PlayerObject(ghost):isOnline() then
        tell(p,sites[k].name.." won. Signature reward progress: "..(rec[2]%5).."/5 toward the next guaranteed award.")
        claim(k,p)
    end
end
local function point(k,x,y)
    local s=sites[k]
    local anchor=object(k,"surveyor")
    if anchor then return {s.x+x,getTerrainHeight(anchor,s.x+x,s.y+y),s.y+y} end
    return getSpawnPoint(s.planet,s.x+x,s.y+y,0,2,true)
end
local function remember(k,role,o)
    if not o then return end
    set(k,role,id(o))
    writeStringData(key(id(o),"site"),k)
    writeStringData(key(id(o),"role"),role)
end
local function tagged(o)
    if not o then return end
    local k=readStringData(key(id(o),"site"))
    local role=readStringData(key(id(o),"role"))
    if sites[k] and role and get(k,role)==id(o) then return k,role end
end
local function forget(k,role)
    local oid=get(k,role)
    if oid==0 then return end
    local o=getSceneObject(oid)
    set(k,role,0)
    deleteStringData(key(oid,"site"));deleteStringData(key(oid,"role"))
    if o then SceneObject(o):destroyObjectFromWorld() end
end
local function prop(k,role,path,x,y,label,height)
    local pos=point(k,x,y)
    if not pos then return end
    local o=spawnSceneObject(sites[k].planet,path,pos[1],pos[2]+(height or 0),pos[3],0,0)
    remember(k,role,o)
    if o and label then
        SceneObject(o):setCustomObjectName(label)
        SceneObject(o):setObjectMenuComponent("VluOpenBattleMenu")
        SceneObject(o):setContainerInheritPermissionsFromParent(false)
        for _,permission in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
            SceneObject(o):clearContainerDefaultAllowPermission(permission)
            SceneObject(o):setContainerDefaultDenyPermission(permission)
        end
    end
    return o
end
local function mobile(k,role,template,x,y,label)
    local pos=point(k,x,y)
    if not pos then return end
    local o=spawnMobile(sites[k].planet,"vlu_front_"..template,-1,pos[1],pos[2],pos[3],0,0)
    remember(k,role,o)
    if o then
        if role=="surveyor" or role:match("^escort%d+$") then
            SceneObject(o):setObjectMenuComponent("VluOpenBattleMenu")
        end
        if label then SceneObject(o):setCustomObjectName(label) end
        AiAgent(o):setAiTemplate("")
        createObserver(DAMAGERECEIVED,ns,"hit",o)
        createObserver(HEALINGRECEIVED,ns,"healed",o)
        if role:match("^enemy") then createObserver(OBJECTDESTRUCTION,ns,"lineDeath",o) end
        if role=="boss" then createObserver(OBJECTDESTRUCTION,ns,"victory",o) end
    end
    return o
end
local function fight(a,b)
    if alive(a) and alive(b) then
        AiAgent(a):setDefender(b);CreatureObject(a):engageCombat(b)
    end
end
local function move(p,o)
    if not alive(p) or not o then return end
    local target=SceneObject(o)
    local ai=AiAgent(p)
    ai:stopWaiting();ai:setWait(0);ai:setFollowState(4)
    ai:setNextPosition(target:getWorldPositionX(),target:getWorldPositionZ(),target:getWorldPositionY(),0)
    ai:executeBehavior()
end
local function home(k,role,template,x,y)
    if not alive(object(k,role)) then
        forget(k,role);return mobile(k,role,template,x,y)
    end
    return object(k,role)
end
local function ranks(k)
    local s=sites[k]
    local front=k=="keren" and 30 or 10
    for i=1,8 do
        local y=(i-4)*6
        local a=home(k,"ally"..i,s.ally,-front,y)
        local b=home(k,"enemy"..i,s.enemy,front,y)
        if alive(a) and not CreatureObject(a):isInCombat() then fight(a,b) end
        if alive(b) and not CreatureObject(b):isInCombat() then fight(b,a) end
    end
end
local scenery={
 keren={{"gun","object/static/item/item_comp_ion_cannon.iff",-26,20}},
 convoy={{"rail1","object/static/structure/corellia/corl_imprv_bridge_insert_s01.iff",76,0},{"rail2","object/static/structure/corellia/corl_imprv_bridge_insert_s01.iff",76,-10}},
 hoth={{"transport1","object/static/vehicle/player_shuttle.iff",12,-45},{"transport2","object/static/vehicle/player_shuttle.iff",24,22},{"transport3","object/static/vehicle/player_shuttle.iff",48,-40}},
 ash={{"gantry1","object/static/structure/general/allum_mine_support_piston_s01.iff",-22,3},{"gantry2","object/static/structure/general/allum_mine_support_piston_s01.iff",22,-3},
 {"load1","object/static/structure/military/bunker_crate_style_01.iff",-22,3,7},{"load2","object/static/structure/military/bunker_crate_style_01.iff",22,-3,7}},
}
local function setUp(k)
    local s=sites[k]
    if not alive(object(k,"surveyor")) then
        forget(k,"surveyor")
        local officer=mobile(k,"surveyor","liaison",-66,-8,"Battlefield Liaison")
        if not officer then return false end
        AiAgent(officer):setAiTemplate("stationary")
    end
    if not object(k,"post") then prop(k,"post",mapTable,-65,-5,s.name.." — Field Post") end
    if not object(k,"post") then return false end
    for _,row in ipairs(s.controls) do
        if not object(k,row[1]) then
            local role=row[1]:gsub("%d+$","")
            local shape=role=="crew" and crewStations[k] or equipment[role]
            prop(k,row[1],"object/tangible/"..assert(shape)..".iff",row[3],row[4],row[2])
        end
        if not object(k,row[1]) then return false end
    end
    return true
end
local function crew(k,i,template,x,y)
    mobile(k,"escort"..i,template,x,y)
end
local stations={relay="mapped",furnace="captured",power="powered",target="targeted"}
local function open(k)
    set(k,"phase",1);set(k,"round",os.time());set(k,"began",0)
    ranks(k)
    for _,r in ipairs(sites[k].controls) do
        if stations[r[1]] then
            local template=r[1]=="target" and sites[k].ally or sites[k].enemy
            mobile(k,"sentry"..r[1],template,r[3]+3,r[4]+3,"Objective Sentry")
        end
    end
    for _,r in ipairs(scenery[k] or {}) do prop(k,r[1],r[2],r[3],r[4],nil,r[5]) end
    if k=="keren" then crew(k,1,"engineer",-48,-12)
    elseif k=="convoy" then
        mobile(k,"med","freight",-46,-8,"Medical Transport")
        mobile(k,"ammo","freight",-46,8,"Munitions Transport")
        prop(k,"route1",trailLight,-5,0,"First convoy checkpoint")
        prop(k,"route2",trailLight,34,0,"Second convoy checkpoint")
    elseif k=="hoth" then crew(k,1,"pilot",-22,-24);crew(k,2,"pilot",-18,10);crew(k,3,"pilot",-24,36)
    elseif k=="canopy" then crew(k,1,"trapper",-36,-26);crew(k,2,"trapper",32,28);crew(k,3,"civilian",-20,38);crew(k,4,"civilian",-24,-38)
    else crew(k,1,"worker",-36,24);crew(k,2,"worker",36,-20) end
end
local function clear(k)
    set(k,"phase",0)
    for i=1,8 do forget(k,"ally"..i);forget(k,"enemy"..i) end
    for _,r in ipairs(sites[k].controls) do
        forget(k,"sentry"..r[1]);set(k,"capture"..r[1],0)
    end
    for _,r in ipairs(scenery[k] or {}) do forget(k,r[1]) end
    for _,role in ipairs({"boss","escort1","escort2","escort3","escort4","med","ammo","route1","route2","guard1","guard2","guard3","gunship"}) do forget(k,role) end
    for _,v in ipairs({"winner","powered","targeted","mapped","captured","ready1","ready2","lead1","lead2","leg",
        "mark1","mark2","mark3","ready3","lead3","ready4","lead4","cooldown","warn","victim","nextAttack","exposed","nextTool","snare1Used","snare2Used","armor",
        "launchWinner","bossMissing","hospitalReady","ammoReady","idle","began","scouted","lineKills","impactX","impactY","watchtick"}) do set(k,v,0) end
    for pid in (readStringData(key(k,"roster")) or ""):gmatch("%d+") do
        local p=getSceneObject(tonumber(pid))
        if p then dropObserver(HEALINGRECEIVED,ns,"healed",p) end
        deleteData(key(k,"listed"..pid));deleteData(key(k,"side"..pid));deleteData(key(k,"participant"..pid));deleteData(key(k,"treatment"..pid))
    end
    deleteStringData(key(k,"roster"))
end
local function begin(k)
    if get(k,"phase")==1 and get(k,"began")==0 then
        set(k,"began",os.time());announce(k,sites[k].briefing)
    end
end
local function boss(k,winner)
    if get(k,"phase")~=1 then return end
    local template=sites[k].boss
    if k=="hoth" then template=winner==1 and "frosthammer" or "vale" end
    local x,y=22,0
    if k=="convoy" then x=98 elseif k=="canopy" then x,y=45,34 end
    local o=mobile(k,"boss",template,x,y)
    if not o then return end
    set(k,"winner",winner or 0);set(k,"phase",2);set(k,"nextAttack",os.time()+12)
    if template=="vale" then
        prop(k,"gunship","object/mobile/vehicle/tcg_republic_gunship.iff",28,15,nil,12)
        for i=1,3 do mobile(k,"guard"..i,"lastguard",20+i*3,4) end
    end
    announce(k,"The commander has arrived: "..SceneObject(o):getDisplayedName()..".")
    for _,p in ipairs(players(o,150)) do if eligible(k,p) and alive(p) then fight(o,p);break end end
end
function B:hit(o,attacker,damage)
    local k,role=tagged(o)
    damage=tonumber(damage) or 0
    if not k or not attacker or get(k,"phase")==3 or damage<=0 then return 0 end
    local p=attacker
    if not SceneObject(p):isCreatureObject() then return 0 end
    if not SceneObject(p):isPlayerCreature() then p=CreatureObject(p):getOwner() end
    if not eligible(k,p) then return 0 end
    local hostile=role:match("^enemy") or role=="boss" or role:match("^guard")
    if k=="hoth" and role~="boss" and not role:match("^guard") then
        hostile=(side(p)==1 and role:match("^enemy")) or (side(p)==2 and role:match("^ally"))
    end
    if role:match("^sentry") then
        hostile=k~="hoth" or (role=="sentrytarget" and side(p)==2) or (role=="sentrypower" and side(p)==1)
    end
    if hostile then
        begin(k);track(k,p)
        if role=="boss" and get(k,"phase")==2 and alive(o) then
            set(k,"victim",id(p))
            local c=CreatureObject(o)
            if k=="keren" and get(k,"exposed")<os.time() then c:setHAM(0,math.min(c:getMaxHAM(0),c:getHAM(0)+math.floor(damage*0.65)))
            else
                local bonus=(get(k,"exposed")>=os.time() and 0.35 or 0)
                if k=="ash" then bonus=bonus+0.20*get(k,"armor") end
                if bonus>0 then c:setHAM(0,math.max(1,c:getHAM(0)-math.floor(damage*bonus))) end
            end
        end
    end
    return 0
end
function B:healed(o,healer,amount)
    if not o or not healer or o==healer or (tonumber(amount) or 0)<=0 then return 0 end
    local k,role=tagged(o)
    if not k then
        for site in pairs(sites) do
            if get(site,"participant"..string.format("%d",id(o)))==get(site,"round") and get(site,"round")>0 and eligible(site,o) then k=site;break end
        end
    end
    if k and eligible(k,healer) then
        if not role and k=="hoth" and side(healer)~=side(o) then return 0 end
        if role and (role=="boss" or role:match("^guard") or (role:match("^enemy") and (k~="hoth" or side(healer)~=2))
            or (k=="hoth" and role:match("^ally") and side(healer)~=1)) then return 0 end
        begin(k);track(k,healer)
    end
    return 0
end
function B:lineDeath(o,killer)
    local k=tagged(o)
    if killer and SceneObject(killer):isCreatureObject() and not SceneObject(killer):isPlayerCreature() then
        killer=CreatureObject(killer):getOwner()
    end
    if k and eligible(k,killer) and (k~="hoth" or side(killer)==1) then
        begin(k);track(k,killer);set(k,"lineKills",get(k,"lineKills")+1)
    end
    return 1
end
local function ship(k,i,team)
    if get(k,"mark"..i)~=0 then return end
    set(k,"mark"..i,team)
    local ship=object(k,"transport"..i)
    if ship and team==2 then SceneObject(ship):playEffect("clienteffect/combat_explosion_lair_large.cef","") end
    forget(k,"transport"..i)
    announce(k,team==1 and "A transport lifts clear of the icefield!" or "A marked transport is lost. The Imperial line advances.")
    local n=0
    for j=1,3 do if get(k,"mark"..j)==team then n=n+1 end end
    if n>=2 then set(k,"launchWinner",team);boss(k,team) end
end
local function escortGoal(k,i)
    if k=="hoth" then return "ship"..i end
    if k=="canopy" then return i>2 and "shelter" or "snare"..i end
    if k=="ash" then return "crane"..i end
    return "cannon"
end
local function escorts(k)
    local count=k=="canopy" and 4 or k=="hoth" and 3 or (k=="keren" and 1 or 2)
    for i=1,count do
        local leader=object(k,"lead"..i)
        local crewman=object(k,"escort"..i)
        if leader and get(k,"ready"..i)==0 and alive(crewman) then
            local goal=object(k,escortGoal(k,i))
            if eligible(k,leader) and alive(leader) and near(leader,crewman,35) then
                if near(crewman,goal,12) then
                    track(k,leader);set(k,"ready"..i,1)
                    AiAgent(crewman):setFollowObject(nil)
                    announce(k,k=="canopy" and i>2 and "Another village household has reached shelter." or k=="canopy" and "A trap crew has reached the clearing and armed a snare."
                        or k=="ash" and "A crane operator is in position." or k=="keren" and "The repair crew has restored the ion cannon." or "Flight crew ready for launch.")
                    if k=="hoth" and get(k,"powered")==1 then ship(k,i,1) end
                else
                    AiAgent(crewman):setAiTemplate("escort");AiAgent(crewman):setFollowObject(leader)
                end
            else
                set(k,"lead"..i,0);AiAgent(crewman):setFollowObject(nil)
            end
        end
    end
end
local function convoy(k)
    if get(k,"leg")>=3 then boss(k);return true end
    local leg=get(k,"leg")+1
    local dest=object(k,({"route1","route2","crossing"})[leg] or "crossing")
    local survivors,arrived=0,0
    for _,role in ipairs({"med","ammo"}) do
        local vehicle=object(k,role)
        if alive(vehicle) then
            survivors=survivors+1
            if near(vehicle,dest,15) then arrived=arrived+1
            else
                for _,p in ipairs(players(vehicle,30)) do
                    if eligible(k,p) and alive(p) then track(k,p);move(vehicle,dest);break end
                end
            end
        end
    end
    if survivors==0 then announce(k,"Both transports are lost. CorSec falls back.");return false end
    if arrived==survivors then
        set(k,"leg",leg)
        if leg==3 then
            set(k,"hospitalReady",alive(object(k,"med")) and 1 or 0)
            set(k,"ammoReady",alive(object(k,"ammo")) and 1 or 0)
            boss(k)
        else
            announce(k,"Raiders at checkpoint "..leg.."! Defend the medical and munitions transports.")
            for i=1,6 do
                local v=object(k,i%2==0 and "med" or "ammo")
                local a=mobile(k,"raid"..leg.."_"..i,"raider",(leg==1 and -5 or 34)+i,14-i*4)
                if alive(v) then fight(a,v) end
            end
        end
    end
    return true
end
local function expose(k,seconds)
    local o=object(k,"boss")
    if alive(o) then
        set(k,"exposed",os.time()+seconds);CreatureObject(o):setPosture(KNOCKEDDOWN)
    end
end
local function threats(k)
    local o=object(k,"boss")
    if not alive(o) then return end
    local t=os.time()
    if get(k,"exposed")>0 then
        if t<=get(k,"exposed") then return end
        set(k,"exposed",0);CreatureObject(o):setPosture(UPRIGHT)
    end
    local target=object(k,"victim")
    if not eligible(k,target) or not alive(target) then
        target=nil
        for _,p in ipairs(players(o,150)) do if eligible(k,p) and alive(p) then target=p;break end end
    end
    if not target then return end
    if not CreatureObject(o):isInCombat() then fight(o,target) end
    if get(k,"warn")>0 then
        if get(k,"warn")>t then return end
        set(k,"warn",0)
        local x,y=get(k,"impactX")-10000,get(k,"impactY")-10000
        if k=="canopy" then
            local z=getTerrainHeight(o,x,y)
            SceneObject(o):teleport(x,z,y,0)
            for i=1,2 do
                if get(k,"ready"..i)==1 and get(k,"snare"..i.."Used")==0 and near(o,object(k,"snare"..i),16) then
                    set(k,"snare"..i.."Used",1);expose(k,14);announce(k,"Old Redjaw is caught in the snare!");return
                end
            end
        end
        for _,p in ipairs(players(o,180)) do
            local s=SceneObject(p)
            if eligible(k,p) and alive(p) and (s:getWorldPositionX()-x)^2+(s:getWorldPositionY()-y)^2<=18^2 then
                CreatureObject(p):inflictDamage(o,0,23000,1)
            end
        end
    elseif t>=get(k,"nextAttack") then
        local s=SceneObject(target)
        local x,y=math.floor(s:getWorldPositionX()),math.floor(s:getWorldPositionY())
        set(k,"impactX",x+10000);set(k,"impactY",y+10000)
        set(k,"warn",t+8);set(k,"nextAttack",t+28)
        local text=k=="canopy" and "Old Redjaw breaks from cover and lines up a charge!"
            or k=="ash" and "Krail raises the loader arms for a ground slam!"
            or k=="hoth" and (get(k,"winner")==2 and "Vale signals the gunship for a strafing run!" or "Frosthammer sights its main guns!")
            or "Incoming barrage!"
        if k~="keren" or get(k,"mapped")==1 then text=text.." Impact near "..x..", "..y.."." end
        announce(k,text)
        if k=="canopy" then
            local flankX=x+(getRandomNumber(2)==1 and -20 or 20)
            SceneObject(o):teleport(flankX,getTerrainHeight(o,flankX,y+18),y+18,0)
            move(o,target)
        end
    end
    if k=="hoth" and get(k,"winner")==2 then
        for i=1,3 do local a=object(k,"guard"..i);if alive(a) and not CreatureObject(a):isInCombat() then fight(a,target) end end
    end
end
local function finishRound(k,wait)
    for leg=1,2 do for i=1,6 do forget(k,"raid"..leg.."_"..i) end end
    clear(k);set(k,"cooldown",os.time()+wait)
end
function B:victory(o,killer)
    local k,role=tagged(o)
    if role~="boss" or get(k,"phase")~=2 then return 1 end
    track(k,killer)
    set(k,"phase",3)
    return 1
end
local function distribute(k)
    local post=object(k,"post")
    for _,p in ipairs(players(post,230)) do
        local pid=string.format("%d",id(p))
        if get(k,"participant"..pid)==get(k,"round") then
            B:addParticipant(post,string.format("%d:%s",get(k,"round"),pid))
        end
    end
    for pid in (readStringData(key(k,"roster")) or ""):gmatch("%d+") do
        local p=getSceneObject(tonumber(pid))
        local winner=get(k,"winner")
        if p and (k~="hoth" or get(k,"side"..pid)==winner) then
            createEvent(true,1,ns,"awardVictory",p,string.format("%s:%d:%d",k,winner,get(k,"round")))
        end
    end
    announce(k,"The battle is won. Earned rewards can be collected at the field post.")
end
function B:start()
    for k,s in pairs(sites) do
        if isZoneEnabled(s.planet) then createEvent(1000,ns,"pulse",nil,k) end
    end
end
function B:pulse(_,k)
    local s=sites[k]
    if not s then return end
    local ready=setUp(k)
    createEvent(4000,ns,"pulse",object(k,"post"),k)
    if not ready then return end
    local stage=get(k,"phase")
    if stage==3 then distribute(k);finishRound(k,1200);return end
    if stage==0 then
        if os.time()>=get(k,"cooldown") then
            open(k)
            if get(k,"registered")==0 and alive(object(k,"ally1")) and alive(object(k,"enemy1")) then
                set(k,"registered",1)
                print("Vlu public battlefield ready on "..s.planet)
            end
        end
        return
    end
    local visitors=players(object(k,"post"),220)
    if #visitors==0 then
        if get(k,"idle")==0 then set(k,"idle",os.time()) end
        if get(k,"began")>0 and os.time()-get(k,"idle")>=300 then finishRound(k,30) end
        return
    end
    set(k,"idle",0)
    if stage==2 then
        if not alive(object(k,"boss")) then
            if get(k,"bossMissing")==0 then set(k,"bossMissing",os.time());return end
            if os.time()-get(k,"bossMissing")<15 then return end
            -- A despawn without the destruction callback cannot certify a victory.
            announce(k,"The enemy withdrew. The battle will regroup.");finishRound(k,60);return
        end
        set(k,"bossMissing",0);threats(k);return
    end
    if get(k,"watchtick")<=os.time() then ranks(k);set(k,"watchtick",os.time()+45) end
    if k=="convoy" and get(k,"began")==0 then
        for _,p in ipairs(visitors) do
            if eligible(k,p) and (near(p,object(k,"med"),30) or near(p,object(k,"ammo"),30)) then begin(k);break end
        end
    end
    local began=get(k,"began")
    if began==0 then return end
    if os.time()-began>=1800 then announce(k,"The front withdraws to regroup.");finishRound(k,60);return end
    if k=="convoy" then if not convoy(k) then finishRound(k,60) end;return end
    escorts(k)
    local elapsed=os.time()-began
    if k=="hoth" and get(k,"launchWinner")>0 then boss(k,get(k,"launchWinner"))
    elseif k=="keren" and (elapsed>=240 or (get(k,"lineKills")>=4 and (get(k,"mapped")+get(k,"ready1")>0))) then boss(k)
    elseif k=="canopy" and (elapsed>=210 or (get(k,"scouted")==1 and elapsed>=45)) then boss(k)
    elseif k=="ash" and get(k,"captured")==1 and get(k,"lineKills")>=3 then boss(k) end
end
local actions={
 crew="Escort the repair crew",relay="Capture the droid relay",cannon="Fire the ion cannon",
 crossing="Lower the crossing barrier",hospital="Receive field treatment",charges="Fire an anti-armor charge",
 power="Restore launch power",target="Capture the targeting station",trail="Read the predator's trail",
 furnace="Seize furnace controls",crane1="Drop the west load",crane2="Drop the east load",
 route1="Read convoy orders",route2="Read convoy orders",
 snare1="Inspect the western snare",snare2="Inspect the eastern snare",shelter="Inspect the evacuation shelter"
}
local function label(k,role)
    if role:match("^crew") then
        if k=="canopy" and (role=="crew1" or role=="crew2") then return "Escort the trap crew" end
        return ({keren=actions.crew,hoth="Escort the flight crew",ash="Release and escort the operator",canopy="Evacuate the villagers"})[k]
    elseif role:match("^ship") then return "Launch or mark this transport" end
    return actions[role]
end
-- Resolve the actor again on selection and on the queued callback. Crew can
-- move or die between those two events, and each round spawns a fresh cast.
local function interaction(o)
    local k,role=tagged(o)
    if role=="surveyor" then return k,"post" end
    local index=role and role:match("^escort(%d+)$")
    if index then
        if not alive(o) then return end
        return k,k=="keren" and "crew" or "crew"..index
    end
    return k,role
end
VluOpenBattleMenu={}
function VluOpenBattleMenu:fillObjectMenuResponse(o,m,p)
    local k,role=interaction(o)
    if not k then return end
    local menu=LuaObjectMenuResponse(m)
    if role=="post" then
        menu:addRadialMenuItem(20,3,"Review battle orders and reward progress")
        menu:addRadialMenuItem(21,3,"Collect reserved battle rewards")
    elseif label(k,role) then menu:addRadialMenuItem(20,3,label(k,role)) end
end
local function escorted(k,p,role)
    local i=tonumber(role:match("%d+")) or 1
    if (k=="hoth" and (side(p)~=1 or get(k,"mark"..i)~=0)) or get(k,"ready"..i)==1 then
        tell(p,"This crew has no evacuation order for you.");return
    end
    local a=object(k,"escort"..i)
    if not alive(a) then
        local archetype=({ash="worker",keren="engineer",canopy=i>2 and "civilian" or "trapper",hoth="pilot"})[k]
        local s=SceneObject(object(k,role))
        forget(k,"escort"..i)
        a=mobile(k,"escort"..i,archetype,s:getWorldPositionX()-sites[k].x,s:getWorldPositionY()-sites[k].y)
    end
    if not alive(a) then return end
    local prior=object(k,"lead"..i)
    if alive(prior) and near(prior,a,35) and prior~=p then tell(p,"The crew already has an escort.");return end
    set(k,"lead"..i,id(p))
    AiAgent(a):setAiTemplate("escort");AiAgent(a):setFollowObject(p)
    local goal=object(k,escortGoal(k,i))
    if goal then
        local s=SceneObject(goal)
        tell(p,"Escort the crew to "..s:getDisplayedName().." at "..math.floor(s:getWorldPositionX())..", "..math.floor(s:getWorldPositionY())..".")
    end
end
local function briefing(k,p)
    local _,sig=rewards(k,side(p))
    local rec=record(p,sig)
    if not rec then tell(p,"Your battle reward record needs review.");return end
    local wins=rec[2]
    local text=sites[k].briefing.." Each victory earns a material, a 15% signature roll and a guaranteed signature every fifth victory."
    tell(p,text.." Wins: "..wins..". Next guarantee in "..(5-wins%5)..". Reserved: "..rec[3].." materials, "..rec[4].." signature items.")
end
local function operate(k,role,p,o)
    local stage=get(k,"phase")
    if stage~=1 and stage~=2 then tell(p,"The front is regrouping. Return when the next battle opens.");return end
    if not eligible(k,p) then tell(p,"Your faction cannot operate this objective.");return end
    begin(k)
    if stage==1 then
        if role:match("^crew") then escorted(k,p,role);return end
        if role=="route1" or role=="route2" then briefing(k,p);return end
        if role=="trail" then
            if not CreatureObject(p):hasSkill("outdoors_scout_novice") and not CreatureObject(p):hasSkill("outdoors_ranger_novice") then
                tell(p,"A trained Scout or Ranger can read these tracks.");return
            end
            if get(k,"scouted")==0 then set(k,"scouted",1);track(k,p);announce(k,"Fresh tracks lead to the eastern tree line. The hunt is closing early.") end
            return
        end
        if role:match("^ship") then
            local i=tonumber(role:sub(5))
            if get(k,"mark"..i)~=0 then tell(p,"This transport has already left the battle.");return end
            if side(p)==2 and get(k,"targeted")==1 then track(k,p);ship(k,i,2)
            elseif side(p)==1 and get(k,"powered")==1 and get(k,"ready"..i)==1 then track(k,p);ship(k,i,1)
            else tell(p,"Imperials need the targeting station. Rebels need launch power and this flight crew.") end
            return
        end
        if stations[role] then
            if (role=="power" and side(p)~=1) or (role=="target" and side(p)~=2) then tell(p,"This objective belongs to the other side.");return end
            if get(k,stations[role])==1 then tell(p,"Your forces already control this objective.");return end
            local sentry=object(k,"sentry"..role)
            if alive(sentry) and near(sentry,o,25) then
                fight(sentry,p);tell(p,"Drive the defending sentry away before taking the controls.");return
            end
            if get(k,"capture"..role)>os.time() then tell(p,"A capture is already in progress.");return end
            set(k,"capture"..role,os.time()+13)
            tell(p,"Hold this position for twelve seconds to secure it.")
            createEvent(12000,ns,"captureFinished",object(k,"post"),string.format("%s:%s:%d:%d",k,role,get(k,"round"),id(p)))
            return
        end
        tell(p,"Prepare this position for the world boss. See the field post for orders.");return
    end
    local enemy=object(k,"boss")
    if not alive(enemy) then return end
    if role=="hospital" and get(k,"hospitalReady")==1 then
        local c=CreatureObject(p)
        if get(k,"treatment"..id(p))>os.time() then tell(p,"The medics are preparing your next treatment.");return end
        set(k,"treatment"..id(p),os.time()+30)
        for _,pool in ipairs({0,3,6}) do c:healDamage(15000,pool) end
        return
    end
    if get(k,"nextTool")>os.time() then tell(p,"The equipment is reloading.");return end
    if role=="cannon" and get(k,"ready1")==1 and get(k,"warn")>0 then
        set(k,"warn",0);expose(k,12);announce(k,"Ion strike! The barrage is interrupted and the shield core is exposed.")
    elseif role=="crossing" and near(enemy,o,18) then
        expose(k,12);announce(k,"The crossing barrier catches the walker's legs!")
    elseif role=="charges" and get(k,"ammoReady")==1 and near(enemy,o,100) then
        CreatureObject(enemy):inflictDamage(p,0,450000,1)
    elseif role:match("^crane") then
        local i=tonumber(role:sub(6))
        local load=object(k,"load"..i)
        if not load or get(k,"ready"..i)==0 or not near(enemy,o,18) then
            tell(p,"Rescue the operator and draw Krail underneath an unused load.");return
        end
        local loc=SceneObject(load)
        loc:teleport(loc:getWorldPositionX(),SceneObject(o):getWorldPositionZ(),loc:getWorldPositionY(),0)
        forget(k,"load"..i);set(k,"armor",get(k,"armor")+1);expose(k,12)
        announce(k,"The falling load strips a plate from Krail's exosuit!")
    else tell(p,"That position is unavailable. Check its crew, range and timing.");return end
    track(k,p);set(k,"nextTool",os.time()+16)
end
function B:captureFinished(post,args)
    local k,role,stamp,pid=args:match("^(%a+):(%a+):(%d+):(%d+)$")
    local p=pid and getSceneObject(tonumber(pid))
    if not sites[k] or object(k,"post")~=post or not stations[role] or get(k,"phase")~=1 or get(k,"round")~=tonumber(stamp) then return end
    set(k,"capture"..role,0)
    local station=object(k,role)
    if not eligible(k,p) or not alive(p) or CreatureObject(p):isIncapacitated() or not near(station,p,8) then return end
    if (role=="power" and side(p)~=1) or (role=="target" and side(p)~=2) or get(k,stations[role])==1 then return end
    local sentry=object(k,"sentry"..role)
    if alive(sentry) and near(sentry,station,25) then tell(p,"The defending sentry broke the capture.");return end
    set(k,stations[role],1);track(k,p);announce(k,SceneObject(station):getDisplayedName().." secured.")
    if role=="power" then
        for i=1,3 do if get(k,"phase")==1 and get(k,"ready"..i)==1 then ship(k,i,1) end end
    end
end
function VluOpenBattleMenu:handleObjectMenuSelect(o,p,n)
    if not p or not o or not SceneObject(p):isPlayerCreature() or not alive(p) or CreatureObject(p):isIncapacitated() or not near(p,o,8) then return 0 end
    local k,role=interaction(o)
    if not k then return 0 end
    if role=="post" then
        if n==20 then briefing(k,p) elseif n==21 then claim(k,p) end
    elseif n==20 and label(k,role) then
        createEvent(1,ns,"usePosition",object(k,"post"),string.format("%d:%d:%d",id(o),id(p),get(k,"round")))
    end
    return 0
end
function B:usePosition(post,args)
    local oid,pid,stamp=args:match("^(%d+):(%d+):(%d+)$")
    if not oid then return end
    local o,p=getSceneObject(tonumber(oid)),getSceneObject(tonumber(pid))
    local k,role=interaction(o)
    if not k or object(k,"post")~=post or get(k,"round")~=tonumber(stamp) or not eligible(k,p) or not alive(p)
        or CreatureObject(p):isIncapacitated() or not near(p,o,8) then return end
    operate(k,role,p,o)
end
