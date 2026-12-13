VluWorldEncounters=ScreenPlay:new{screenplayName="VluWorldEncounters"}
local E=VluWorldEncounters
local ns=E.screenplayName
registerScreenPlay(ns,true)
local sites=dofile("scripts/screenplays/vlu_encounter_sites.lua")
for planet,site in pairs(dofile("scripts/screenplays/vlu_frontier_sites.lua")) do sites[planet]=site end
local frontier
local rooms={outer={2,-22.5,-29.5,-33},middle={6,-108.4,-51.8,-62.6},
    inner={10,-175.6,-49.8,-72.9},arena={29,-52.4,-65.3,-229.2}}
local hallRooms={outer={3,-1.8,0,12.7},middle={9,0,0,-32},inner={11,2.5,-6,-24.5},arena={9,0,0,-38}}
local bunkerRooms={outer={2,-4.2,.25,-2.1},middle={7,1.3,-13.75,7.9},inner={9,2,-20.7,9},arena={10,.8,-20.7,14.5}}
local freighterRooms={outer={3,-.6,5.1,6.4},middle={5,-5.8,5.247,-5},inner={6,6.4,5.3,-5.1},bridge={2,13.1,7.1,12.7}}
local auctionRooms={outer={6,10.7,4.7,3.2},middle={9,-4.6,-.9,8},inner={10,5.7,-.9,8},arena={13,-1,16.5,6.5}}
-- Walkable floor at the public ground-floor portal, relative to the building origin.
local caveDoor={.264,-4.0775,18}
local bunkerDoor={0,.25,11}
local entranceFloors={ordmantell={-5.8373,-.7831,-.0115},hutta={0,1.1,-3.4},lok=bunkerDoor,talus=bunkerDoor}
local floorLayouts={ordmantell=freighterRooms,talus=bunkerRooms,lok=bunkerRooms,hutta=auctionRooms,
    moraband=hallRooms,mandalore=hallRooms}
local function layout(k) return floorLayouts[k] or rooms end
local trail={outer={10,0},middle={43,8},inner={75,16},arena={110,22}}
local fieldObjects=dofile("scripts/screenplays/vlu_encounter_field_objects.lua")
local function fieldPath(part) return "object/tangible/"..part..".iff" end
local function key(k,f) return ns..":"..k..":"..f end
local function get(k,f) return readData(key(k,f)) end
local function set(k,f,v) writeData(key(k,f),v) end
local function id(o) return SceneObject(o):getObjectID() end
local function obj(k,f)
    local n=get(k,f)
    if n~=0 then return getSceneObject(n) end
end
local function tag(k,role,o)
    if o then
        set(k,role,id(o))
        writeStringData(key(id(o),"role"),role)
    end
    return o
end
local function tagged(o)
    if not o then return end
    local k=SceneObject(o):getZoneName()
    local role=readStringData(key(id(o),"role"))
    if sites[k] and role and get(k,role)==id(o) then return k,role end
end
local function near(p,o,r)
    return p and o and SceneObject(p):getParentID()==SceneObject(o):getParentID()
        and SceneObject(p):getZoneName()==SceneObject(o):getZoneName() and SceneObject(p):isInRangeWithObject(o,r)
end
local function player(p) return p and SceneObject(p):isPlayerCreature() end
local function say(p,text) CreatureObject(p):sendSystemMessage(text) end
local function announce(o,text)
    if o then for _,p in ipairs(SceneObject(o):getPlayersInRange(140) or {}) do say(p,text) end end
end
local function coords(k,room,dx,dy)
    local entry=obj(k,"entry")
    if room=="entry" or (k=="ordmantell" and room=="arena") or get(k,"indoor")==0 or (k=="mandalore" and room~="arena") then
        local offset=k=="ordmantell" and room=="arena" and {32,12} or trail[room] or {0,0}
        local x,y=sites[k].x+offset[1]+dx,sites[k].y+offset[2]+dy
        return x,getTerrainHeight(entry,x,y),y,0
    end
    local r=layout(k)[room]
    local factor=(k=="ordmantell" or k=="hutta" or k=="lok" or k=="talus") and .35 or 1
    if k=="ordmantell" and room=="bridge" then factor=.15
    elseif (k=="lok" or k=="talus") and room=="outer" then factor=.25 end
    return r[2]+dx*factor,r[3],r[4]+dy*factor,get(k,"cell"..room)
end
local function prop(k,path,room,dx,dy,height,heading)
    local x,z,y,cell=coords(k,room,dx,dy)
    return spawnSceneObject(k,path,x,z+(height or 0),y,cell,math.rad(heading or 0))
end
local function mobile(k,role,template,room,dx,dy,name)
    local x,z,y,cell=coords(k,room,dx,dy)
    local o=tag(k,role,spawnMobile(k,template,-1,x,z,y,0,cell))
    if o then
        if name then SceneObject(o):setCustomObjectName(name) end
        AiAgent(o):setAiTemplate("")
    end
    return o
end
local function remove(k,role)
    local o=obj(k,role)
    if o then
        deleteStringData(key(id(o),"role"))
        SceneObject(o):destroyObjectFromWorld()
    end
    deleteData(key(k,role))
end
local function use(k,role,o,label)
    if not o then error("Unable to create "..k.." "..role) end
    tag(k,role,o)
    if label then SceneObject(o):setCustomObjectName(label) end
    SceneObject(o):setObjectMenuComponent("VluWorldEncounterMenu")
end
local function mark(k,p)
    if not player(p) or (get(k,"phase")~=1 and get(k,"phase")~=2) or get(k,"member"..id(p))==get(k,"round") then return end
    set(k,"member"..id(p),get(k,"round"))
    dropObserver(HEALINGRECEIVED,ns,"healed",p)
    createObserver(HEALINGRECEIVED,ns,"healed",p)
    createEvent(1,ns,"enrol",obj(k,"entry"),string.format("%d:%d",get(k,"round"),id(p)))
end
function E:healed(patient,healer,amount)
    if not player(patient) or not player(healer) or patient==healer or (tonumber(amount) or 0)<=0 then return 0 end
    local k=SceneObject(patient):getZoneName()
    if not sites[k] or get(k,"member"..id(patient))~=get(k,"round") then return 1 end
    if near(patient,healer,55) and (get(k,"phase")==1 or get(k,"phase")==2) then mark(k,healer);return 0 end
    return 1
end
function E:enrol(entry,args)
    local k=tagged(entry)
    local stamp,pid=args:match("^(%d+):(%d+)$")
    if not k or tonumber(stamp)~=get(k,"round") or get(k,"listed"..pid)==tonumber(stamp) then return end
    set(k,"listed"..pid,tonumber(stamp))
    local roster=key(k,"roster")
    writeStringData(roster,(readStringData(roster) or "").." "..pid)
end
local function move(o,dest)
    if not o or not dest or CreatureObject(o):isDead() then return end
    local d=SceneObject(dest)
    local x,z,y,cell=d:getPositionX(),d:getPositionZ(),d:getPositionY(),d:getParentID()
    local ai=AiAgent(o)
    if cell==0 and SceneObject(o):getParentID()==0 then
        if not CreatureObject(o):isInCombat() then ai:setManualDestination(x,z,y,0) end
        return
    end
    ai:stopWaiting();ai:setWait(0);ai:setFollowState(4)
    ai:setNextPosition(x,z,y,cell)
    ai:executeBehavior()
end
local function engage(o,target)
    if o and target and not CreatureObject(o):isDead() then
        AiAgent(o):setDefender(target);CreatureObject(o):engageCombat(target)
    end
end
local function tele(o,k,room,dx,dy,dz)
    local x,z,y,cell=coords(k,room,dx,dy)
    SceneObject(o):teleport(x,z+(dz or 0),y,cell)
end
local function alive(o) return o and not CreatureObject(o):isDead() end
local function damage(p,source,fraction)
    local c=CreatureObject(p)
    c:inflictDamage(source,0,math.max(1,math.floor(c:getMaxHAM(0)*fraction)),0)
end
local function spawnBoss(k,room)
    if get(k,"phase")~=1 then return obj(k,"boss") end
    local boss=mobile(k,"boss","vlu_encounter_"..k.."_boss",room or "arena",0,0)
    if not boss then return end
    set(k,"phase",2)
    createObserver(DAMAGERECEIVED,ns,"hit",boss)
    createObserver(OBJECTDESTRUCTION,ns,"won",boss)
    announce(boss,sites[k].boss.." enters the fight!")
    return boss
end
local function begin(k)
    for _,field in ipairs({"boss","prizeBeast","bait","echo1","echo2","escort1","escort2","beast1","beast2","beast3","wagon","penned1","penned2","penned3"}) do remove(k,field) end
    for i=1,3 do remove(k,"guard"..i);set(k,"opened"..i,0) end
    for _,field in ipairs({"phase","frees","hook","exposed","craneActive","grounded","beaconUntil","lastSpecial","ambush","stage","echoDamage","step"}) do
        set(k,field,0)
    end
    set(k,"round",math.max(os.time(),get(k,"round")+1))
    writeStringData(key(k,"roster"),"")
    set(k,"phase",1)
    for i,room in ipairs({"outer","middle","inner"}) do
        local guard=mobile(k,"guard"..i,"vlu_encounter_"..k.."_guard",room,-3,0)
        if guard then createObserver(DAMAGERECEIVED,ns,"hit",guard) end
    end
    if sites[k].frontier then frontier.begin(k)
    elseif k=="hoth" then
        mobile(k,"escort1","vlu_front_civilian","arena",4,1,"Missing Surveyor")
        mobile(k,"escort2","vlu_front_civilian","arena",-4,1,"Expedition Cartographer")
        spawnBoss(k)
    elseif k=="tatooine" then
        for i,room in ipairs({"outer","middle","inner"}) do
            remove(k,"captive"..i)
            mobile(k,"captive"..i,"vlu_front_civilian",room,1,1,"Captive Barge Hand")
        end
        spawnBoss(k)
    elseif k=="rori" then
        mobile(k,"wagon","vlu_front_freight","outer",1,0,"Poachers' Beast Transport")
        for i=1,3 do
            tele(obj(k,"cage"..i),k,"outer",i*4,2)
            local captive=mobile(k,"penned"..i,"gualama","outer",i*4,2,"Caged Marsh Gualama")
            if captive then CreatureObject(captive):setPvpStatusBitmask(0);AiAgent(captive):setAiTemplate("stationary") end
        end
    end
    for role,actor in pairs(fieldObjects[k].actors or {}) do
        use(k,role,obj(k,actor))
    end
end
local function bossTarget(boss)
    local p=getSceneObject(CreatureObject(boss):getTargetID())
    if player(p) and near(boss,p,65) then return p end
end
frontier=dofile("scripts/screenplays/vlu_frontier_mechanics.lua")({
    get=get,set=set,obj=obj,remove=remove,move=move,tele=tele,near=near,alive=alive,engage=engage,
    mobile=mobile,prop=prop,tag=tag,spawnBoss=spawnBoss,say=say,announce=announce,damage=damage,bossTarget=bossTarget,reset=begin})
function E:hit(o,a,amount)
    local k,role=tagged(o)
    if not k or not a or not SceneObject(a):isCreatureObject() or tonumber(amount or 0)<=0 then return 0 end
    if not player(a) then a=CreatureObject(a):getOwner() end
    if not player(a) then return 0 end
    mark(k,a)
    if k=="hutta" and role:match("^guard") and get(k,"burned")==0 then set(k,"alarm",1);set(k,"feat",0) end
    if role=="boss" and (k=="mustafar" and get(k,"exposed")<os.time() or sites[k].frontier and frontier.shielded(k)) then
        local c=CreatureObject(o)
        c:setHAM(0,math.min(c:getMaxHAM(0),c:getHAM(0)+math.floor(amount*.95)))
    end
    return 0
end
local function eligible(k,p)
    return get(k,"member"..id(p))==get(k,"round")
end
function E:won(o,killer)
    local k,role=tagged(o)
    if role~="boss" or get(k,"phase")~=2 then return 1 end
    if sites[k].frontier and not frontier.finish(k) then return 1 end
    if k=="moraband" then
        remove(k,"echo1");remove(k,"echo2")
    end
    if killer and SceneObject(killer):isCreatureObject() and not player(killer) then killer=CreatureObject(killer):getOwner() end
    mark(k,killer)
    set(k,"phase",3);set(k,"reset",os.time()+900)
    createEvent(5,ns,"distribute",obj(k,"entry"),tostring(get(k,"round")))
    announce(o,sites[k].boss.." has fallen. The fighting is over.")
    return 1
end
function E:distribute(entry,stamp)
    local k=tagged(entry)
    if not k or get(k,"round")~=tonumber(stamp) or get(k,"phase")~=3 then return end
    local boss=obj(k,"boss")
    if boss then
        for _,p in ipairs(SceneObject(boss):getPlayersInRange(240) or {}) do
            if eligible(k,p) then self:enrol(entry,string.format("%s:%d",stamp,id(p))) end
        end
    end
    for pid in (readStringData(key(k,"roster")) or ""):gmatch("%d+") do
        local p=getSceneObject(tonumber(pid))
        if p then createEvent(true,1,ns,"pay",p,k..":"..stamp..":"..(sites[k].feat and get(k,"feat") or get(k,"frees"))) end
    end
end
-- Persist owed items before attempting delivery. Callbacks that touch the inventory
-- run on the player's event queue, including a retry from a field object.
local function ledger(p,k)
    local raw=readScreenPlayData(p,ns,k.."Ledger")
    if not raw or raw=="" then return {0,0,0} end
    local stamp,first,second=raw:match("^field:(%d+):(%d+):(%d+)$")
    if stamp then return {tonumber(stamp),tonumber(first),tonumber(second)} end
    local last,marks,bonus,feat=raw:match("^(%d+):(%d+):(%d+):(%d+)$")
    if last then
        -- Round partial sets up so even a single previously earned mark has value.
        local earned=math.ceil(tonumber(marks)/5)+tonumber(bonus)
        local alternate=(sites[k].feat or k=="rori") and 0 or math.floor(earned/2)
        return {tonumber(last),earned-alternate,alternate+tonumber(feat)}
    end
end
local function save(p,k,r) writeScreenPlayData(p,ns,k.."Ledger","field:"..table.concat(r,":")) end
local collect
function E:pay(p,args)
    local k,stamp,freed=args:match("^(%a+):(%d+):(%d+)$")
    if not sites[k] or not player(p) then return end
    local r=ledger(p,k)
    if not r or r[1]>=tonumber(stamp) then return end
    r[1]=tonumber(stamp)
    local special=sites[k].feat or k=="rori"
    local slot=special and 1 or getRandomNumber(2)
    r[1+slot]=r[1+slot]+1
    if (k=="rori" and tonumber(freed)==3) or (sites[k].feat and tonumber(freed)==1) then r[3]=r[3]+1 end
    save(p,k,r)
    collect(p,k,r)
end
local function freeCage(k,p,i)
    if get(k,"opened"..i)==1 then return end
    set(k,"opened"..i,1);set(k,"frees",get(k,"frees")+1)
    if k=="rori" then
        remove(k,"penned"..i)
        local animal=mobile(k,"beast"..i,"vlu_freed_marsh_gualama","outer",0,0,"Rescued Gualama")
        local cage=SceneObject(obj(k,"cage"..i))
        if animal then
            SceneObject(animal):teleport(cage:getPositionX()+2,cage:getPositionZ(),cage:getPositionY(),0)
            engage(animal,obj(k,"boss"))
        end
    else
        local captive=obj(k,"captive"..i)
        if captive then
            AiAgent(captive):setAiTemplate("escort");AiAgent(captive):setFollowObject(p)
            spatialChat(captive,({"He drags people in with that winch. Cut the line when it goes taut!","Keep moving. I can hear the drum turning.","You came back for me. Lead the way!"})[tonumber(i)])
        end
    end
    say(p,k=="rori" and "The gualama shoulders the cage open and bounds clear." or "The barge hand slips out behind you.")
end
local function arrival(k,p)
    if get(k,"phase")~=1 then return end
    local boss=spawnBoss(k,"arena")
    if not boss then return end
    if k=="mandalore" and get(k,"grounded")==0 then
        tele(boss,k,"arena",0,0,4)
        announce(boss,"The captain's jetpack ignites. Blaster fire rains from the rafters!")
    end
    if k=="rori" then
        local animal=mobile(k,"prizeBeast","blood_frenzied_boar_wolf","arena",4,1,"Huntmaster's Prize Beast")
        if get(k,"frees")>0 then engage(animal,boss) else engage(animal,p) end
        for i=1,3 do engage(obj(k,"beast"..i),boss) end
        for _,listener in ipairs(SceneObject(boss):getPlayersInRange(160) or {}) do CreatureObject(listener):playMusicMessage("sound/vlu_encounter_whistle.snd") end
        announce(boss,"A whistle sounds across the landing field.")
    end
    if p and near(boss,p,65) then engage(boss,p) end
end
local function addBeaconLight(k,role,point)
    remove(k,role)
    local pos=SceneObject(point)
    local lamp=spawnSceneObject(k,"object/static/particle/pt_light_blink_orange.iff",
        pos:getPositionX(),pos:getPositionZ()+1,pos:getPositionY(),pos:getParentID(),0)
    return tag(k,role,lamp)
end
local function act(k,role,p)
    if get(k,"phase")~=1 and get(k,"phase")~=2 then return end
    mark(k,p)
    local boss=obj(k,"boss")
    if sites[k].frontier then frontier.act(k,role,p);return end
    local i=role:match("^cage(%d)$")
    if i then freeCage(k,p,i)
    elseif role=="gear" or role=="cable" then
        local hooked=get(k,"hook")
        if hooked~=0 and ((role=="cable" and hooked~=id(p)) or (role=="gear" and hooked==id(p))) then
            set(k,"hook",0);announce(boss,"The tow cable snaps and the winch spins free.")
        end
    elseif role=="ford" then
        if get(k,"phase")==1 and get(k,"stage")<2 then
            set(k,"ambush",1);say(p,"The ambush is set. Wait for the train at the ford.")
        end
    elseif role=="landing" and get(k,"stage")>=3 then arrival(k,p)
    elseif role=="crane" then
        set(k,"craneActive",1)
        local crane=obj(k,"craneHead")
        if crane then tele(crane,k,"arena",0,0,6) end
        spawnBoss(k);say(p,"The overhead crane swings a full ladle above the mold bed.")
    elseif role=="ladle" then
        if get(k,"craneActive")==1 and alive(boss) and near(boss,obj(k,"mold"),9) and get(k,"exposed")<=os.time() then
            set(k,"exposed",os.time()+18)
            local crane=obj(k,"craneHead")
            if crane then tele(crane,k,"arena",0,0,3) end
            SceneObject(boss):playEffect("clienteffect/combat_explosion_lair_large.cef","")
            damage(boss,p,.15);announce(boss,"The casting burns through the foreman's armor!")
        end
    elseif role=="beacons" then
        local inv=SceneObject(p):getSlottedObject("inventory")
        if not inv then return end
        local path="object/tangible/vlu_encounter/beacon.iff"
        local found=false
        for idx=0,SceneObject(inv):getContainerObjectsSize()-1 do
            local item=SceneObject(inv):getContainerObject(idx)
            if item and SceneObject(item):getTemplateObjectPath()==path then found=true;break end
        end
        if not found and (SceneObject(inv):isContainerFullRecursive() or not giveItem(inv,path,-1)) then
            say(p,"Make room for a survey beacon.");return
        end
        set(k,"hasBeacon"..id(p),get(k,"round"));say(p,"Throw the beacon from your inventory while inside Frostmaw's den.")
    elseif role=="throw" and get(k,"hasBeacon"..id(p))==get(k,"round") then
        set(k,"beaconUntil",os.time()+18)
        say(p,"Your beacon rattles on the far side of the den.")
        if alive(boss) then
            CreatureObject(boss):clearCombatState(1)
            move(boss,obj(k,"throw"))
        end
    elseif role=="survey1" or role=="survey2" then
        local escort=obj(k,"escort"..role:sub(-1))
        if alive(escort) then AiAgent(escort):setAiTemplate("escort");AiAgent(escort):setFollowObject(p) end
    elseif role=="ravine" then
        tele(p,k,"inner",2,1)
        say(p,"You climb the ravine and smell fuel leaking from the captain's jetpack manifold.")
    elseif role=="gate" or role=="fuel" or role=="vault" then
        if get(k,"phase")==1 then
            set(k,"grounded",role=="fuel" and 1 or 0)
            arrival(k,p)
        end
    elseif role=="stair" then arrival(k,nil);tele(p,k,"arena",-3,1)
    elseif role=="mirror" then
        if alive(boss) then say(p,"Only one reflection moves across the polished floor.") end
    end
end
local function winch(k,boss,now)
    local p=obj(k,"hook")
    if p then
        if not near(p,boss,32) or near(p,obj(k,"gear"),3) then set(k,"hook",0);return end
        local a,b=SceneObject(p),SceneObject(boss)
        a:teleport((a:getPositionX()*2+b:getPositionX())/3,b:getPositionZ(),(a:getPositionY()*2+b:getPositionY())/3,b:getParentID())
        if near(p,boss,3) then damage(p,boss,.35);set(k,"hook",0) end
    elseif now>=get(k,"lastSpecial") then
        p=bossTarget(boss)
        if p then
            set(k,"hook",id(p));set(k,"lastSpecial",now+24)
            announce(boss,"The Pit Warden fires his harpoon! Cut the cable or drag it across the exposed gear.")
        end
    end
end
local function train(k)
    if get(k,"phase")~=1 then return end
    local step=get(k,"step")+1
    set(k,"step",step)
    local stage=math.min(3,math.floor(step/12))
    set(k,"stage",stage)
    local stop=get(k,"ambush")==1 and step>=12
    local room=({"outer","middle","inner","arena"})[stage+1]
    local a=trail[room]
    local b=trail[({"middle","inner","arena","arena"})[stage+1]]
    local f=step%12/12
    local entry=obj(k,"entry")
    for i=1,3 do
        local cage=obj(k,"cage"..i)
        local x=sites[k].x+a[1]+(b[1]-a[1])*f-i*3
        local y=sites[k].y+a[2]+(b[2]-a[2])*f+2
        SceneObject(cage):teleport(x,getTerrainHeight(entry,x,y),y,0)
        if i==1 then move(obj(k,"wagon"),cage) end
        local captive=obj(k,"penned"..i)
        if captive then SceneObject(captive):teleport(x,getTerrainHeight(entry,x,y),y,0) end
        move(obj(k,"guard"..i),cage)
    end
    if stop or stage==3 then
        arrival(k,nil)
        if stop then
            local boss=obj(k,"boss")
            if boss then tele(boss,k,"middle",1,1);if obj(k,"prizeBeast") then tele(obj(k,"prizeBeast"),k,"middle",2,1) end end
        end
    end
end
function E:tick(entry)
    local k=tagged(entry)
    if not k then return end
    createEvent(2500,ns,"tick",entry,"")
    local now=os.time()
    if get(k,"phase")==3 then
        if now>=get(k,"reset") then set(k,"step",0);begin(k) end
        return
    end
    if sites[k].frontier then frontier.tick(k,now);return end
    if k=="rori" then
        train(k)
        if get(k,"phase")==2 and not CreatureObject(obj(k,"boss")):isInCombat() and
            #(SceneObject(entry):getPlayersInRange(190) or {})==0 and now-get(k,"round")>600 then begin(k) end
    elseif k=="mustafar" then
        local mold=obj(k,"mold")
        if now>=get(k,"nextPour") then
            set(k,"nextPour",now+22);set(k,"pourAt",now+5)
            for _,p in ipairs(SceneObject(mold):getPlayersInRange(60) or {}) do CreatureObject(p):playMusicMessage("sound/amb_alarm_air_raid.snd") end
            announce(mold,"The casting lamps flare orange. The ladle alarm rises!")
            for i=1,3 do
                local point=i==3 and mold or obj(k,"pour"..i)
                if point then addBeaconLight(k,"lamp"..i,point) end
            end
        elseif get(k,"pourAt")>0 and now>=get(k,"pourAt") then
            set(k,"pourAt",0)
            for i=1,3 do
                local point=i==3 and mold or obj(k,"pour"..i)
                if point then
                    SceneObject(point):playEffect("clienteffect/combat_explosion_lair_large.cef","")
                    for _,p in ipairs(SceneObject(point):getPlayersInRange(9) or {}) do
                        if near(p,point,9) then damage(p,p,.4) end
                    end
                end
                remove(k,"lamp"..i)
            end
        end
    end
    local boss=obj(k,"boss")
    if not alive(boss) then return end
    if k=="moraband" then
        local reflection=obj(k,"reflection")
        if reflection then
            local c=SceneObject(boss)
            SceneObject(reflection):teleport(c:getPositionX(),c:getPositionZ()+.035,c:getPositionY()-1,c:getParentID())
        end
    end
    if k=="tatooine" then winch(k,boss,now)
    elseif k=="hoth" then
        if get(k,"beaconUntil")>now then
            CreatureObject(boss):clearCombatState(1);move(boss,obj(k,"throw"))
        else
            for _,p in ipairs(SceneObject(boss):getPlayersInRange(35) or {}) do
                if near(boss,p,35) and (CreatureObject(p):isInCombat() or CreatureObject(p):getCurrentSpeed()>2 or CreatureObject(p):isDancing() or CreatureObject(p):isPlayingMusic()) then engage(boss,p);break end
            end
        end
        for i=1,2 do
            local escort=obj(k,"escort"..i)
            if alive(escort) and near(escort,obj(k,"beacons"),9) then
                announce(escort,"A surveyor reaches the rescue camp.");remove(k,"escort"..i)
            end
        end
    elseif k=="mandalore" and get(k,"grounded")==0 and now>=get(k,"lastSpecial") then
        local target=bossTarget(boss)
        if target then
            set(k,"lastSpecial",now+9);tele(boss,k,"arena",0,0,4)
            SceneObject(target):playEffect("clienteffect/combat_explosion_lair_large.cef","")
            damage(target,boss,.15)
        end
    elseif k=="moraband" and now>=get(k,"lastSpecial") then
        local p=bossTarget(boss)
        if p then
            set(k,"lastSpecial",now+16)
            announce(boss,"The Keeper borrows "..CreatureObject(p):getFirstName().."'s name.")
            SceneObject(boss):setCustomObjectName(CreatureObject(p):getFirstName())
            for i=1,2 do
                remove(k,"echo"..i)
                local echo=mobile(k,"echo"..i,"vlu_reliquary_echo","arena",i==1 and -3 or 3,1,CreatureObject(p):getFirstName())
                if echo then
                    TangibleObject(echo):setLuaStringData("borrowedTarget",string.format("%d",id(p)))
                    local attack=TangibleObject(boss):getLuaStringData("borrowed:"..string.format("%d",id(p)))
                    TangibleObject(echo):setLuaStringData("borrowedAttack",attack or "")
                    engage(echo,p)
                end
            end
        end
    end
end
local decor={
 tatooine={{"tangible/furniture/decorative/vlu_warrens_hull","entry",-40,8},{"static/structure/general/lucky_despot_debris_lg_engine_s01","entry",-20,8}},
 rori={{"static/vehicle/static_lambda_shuttle","arena",22,6},{"static/structure/general/landing_pad_shuttle","arena",22,6}},
 mustafar={{"static/structure/general/allum_mine_pipes_s02","middle",-5,12},{"static/structure/military/bunker_pillar_style_02","arena",8,8},{"tangible/furniture/ep3_rewards/ritual_fire_pit","arena",-4,2}},
 hoth={{"static/structure/general/camp_tent_s01","entry",-8,1},{"tangible/loot/tool/comlink_naboo_broken","entry",1,3},
 {"static/structure/general/allum_mine_pipes_s01","entry",5,3},{"static/structure/general/allum_mine_pipes_s01","entry",12,3}},
 mandalore={{"static/structure/corellia/corl_imprv_gate_sm_s01","outer",2,1},{"tangible/event_perk/banner_generic_s01","outer",-4,4},{"tangible/loot/dungeon/death_watch_bunker/jetpack_base","inner",0,2},
 {"static/structure/endor/endor_catwalk","arena",0,0,4}},
 moraband={{"tangible/furniture/jedi/frn_all_dark_throne","entry",0,12},
 {"static/structure/corellia/corl_fountain_statue_contemplate_s01","entry",-8,4,0,50},{"static/structure/corellia/corl_fountain_statue_contemplate_s01","entry",-8,10,0,80},
 {"static/structure/corellia/corl_fountain_statue_contemplate_s01","entry",8,4,0,-50},{"static/structure/corellia/corl_fountain_statue_contemplate_s01","entry",8,10,0,-80}}
}
function E:start()
    for k,s in pairs(sites) do
        if isZoneEnabled(k) then
            local ok,err=pcall(self.build,self,k,s)
            if not ok then printLuaError("Failed to initialize "..s.name..": "..tostring(err)) end
        end
    end
end
function E:build(k,s)
    local at=s.entryZ and {s.x,s.entryZ,s.y} or getSpawnPoint(k,s.x,s.y,0,2,true)
    if not at then error("No encounter entrance terrain for "..k) end
    local field=assert(fieldObjects[k],k)
    local entry=spawnSceneObject(k,fieldPath(field.entry[1]),at[1],at[2],at[3],0,0)
    use(k,"entry",entry,field.entry[2])
    local indoor= s.kind=="ice" or s.kind=="cave" or s.kind=="tomb" or s.kind=="hall"
    set(k,"indoor",indoor and 1 or 0)
    if indoor then
        local path=s.kind=="tomb" and "vlu_encounter_reliquary_tomb" or s.kind=="hall" and "vlu_encounter_clan_hall" or s.kind=="ice" and "cave_03_ice" or "cave_03_damprock"
        local interiors={ordmantell="vlu_frontier_freighter",lok="rori_cobral_bunker",talus="rori_cobral_bunker",hutta="vlu_frontier_auction"}
        local template="object/building/general/"..(interiors[k] or path)..".iff"
        local cave
        if s.temple then
            -- Both north-facing temple doors meet the surveyed ground south of the courtyard.
            cave=spawnSceneObject(k,template,s.temple.x,s.temple.z,s.temple.y,0,0)
        elseif s.kind=="hall" then
            cave=prop(k,template,"entry",95,0)
        else
            local door=entranceFloors[k] or caveDoor
            local x,y=s.x+16,s.y
            local foundation=getTerrainHeight(entry,x+door[1],y+door[3])-door[2]
            cave=spawnSceneObject(k,template,x,foundation,y,0,0)
        end
        assert(cave,"Missing encounter cave "..k)
        for room,r in pairs(layout(k)) do
            set(k,"cell"..room,id(assert(BuildingObject(cave):getCell(r[1]),k.."/"..room)))
        end
    end
    if s.frontier then frontier.build(k) end
    for _,row in ipairs(decor[k] or {}) do
        assert(prop(k,"object/"..row[1]..".iff",row[2],row[3],row[4],row[5],row[6]),row[1])
    end
    if k=="moraband" then
        local floor=prop(k,"object/tangible/tarkin_custom/decorative/corellia_marble_floor_a.iff","arena",0,0,.01)
        tag(k,"polishedFloor",assert(floor))
        SceneObject(floor):setCustomObjectName("Polished Tomb Floor")
    end
    if k=="mustafar" then
        for i,room in ipairs({"outer","middle"}) do
            tag(k,"pour"..i,assert(prop(k,"object/tangible/furniture/ep3_rewards/ritual_fire_pit.iff",room,1,0)))
        end
        tag(k,"craneHead",assert(prop(k,"object/static/structure/military/bunker_crate_style_01.iff","middle",1,0,6)))
    elseif k=="moraband" then
        tag(k,"reflection",assert(prop(k,"object/tangible/furniture/decorative/vlu_keeper_reflection.iff","arena",0,-1,.035)))
    end
    for n,row in ipairs(s.stations) do
        local role=row[1]
        local appearance=(field.props or {})[role]
        local source=(field.scenery or {})[role]
        local control
        if source then
            use(k,role,obj(k,source))
        elseif appearance then
            control=prop(k,fieldPath(appearance[1]),row[3],role=="stair" and 8 or (n%2==0 and -4 or 4),role=="stair" and 13 or 2,role=="stair" and .4 or 0)
            use(k,role,control,appearance[2])
        else
            assert(field.actors and field.actors[role],"No scene interaction for "..k.."/"..role)
        end
        if k=="talus" and role:match("^dish") then
            local offsets={ {-5,3},{13,8},{-17,15} };local offset=offsets[tonumber(role:sub(-1))]
            tele(control,k,"entry",offset[1]+2,offset[2])
        end
    end
    begin(k)
    createEvent(2500,ns,"tick",entry,"")
    print("Vlu encounter ready on "..k..": "..s.name)
end
local prizes={harpoon="Pit Warden's Harpoon Schematic",lift="Warrens Cage Lift",whistle="Huntmaster's Whistle",
    hide="Scarred Hide Pattern",segment="Heat-Scored Armor Segment",crucible="Glowing Foundry Crucible",
    mantle="Frostmaw Tracking Mantle",comlink="Survey Expedition Wall Comlink",signet="Broken-Clan Signet",
    banner="Oathbreaker's Scorched Clan Banner",reliquary="Whispering Reliquary",focus="Cracked Saber Focusing Component"}
local frontierRewards=dofile("scripts/screenplays/vlu_frontier_prizes.lua")
for item,data in pairs(frontierRewards) do prizes[item]=data[1] end
local function deliver(inv,reward)
    if reward=="segment" or reward=="focus" or (frontierRewards[reward] and frontierRewards[reward][3]=="material") then
        local before=SceneObject(inv):getContainerObjectsSize()
        createLoot(inv,"vlu_encounter_"..reward,350,true)
        return SceneObject(inv):getContainerObjectsSize()>before
    end
    return giveItem(inv,"object/tangible/vlu_encounter/"..reward..".iff",-1)
end
collect=function(p,k,r)
    if r[2]+r[3]==0 then return end
    local inv=SceneObject(p):getSlottedObject("inventory")
    for slot,reward in ipairs(sites[k].rewards) do
        while r[slot+1]>0 do
            if not inv or SceneObject(inv):isContainerFullRecursive() or not deliver(inv,reward) then
                say(p,"Your finds are set aside. Make room, then return to the "..fieldObjects[k].entry[2].." to recover them.")
                return
            end
            r[slot+1]=r[slot+1]-1
            save(p,k,r)
            say(p,"You recovered "..prizes[reward]..".")
        end
    end
end
function E:recover(p,k)
    if not sites[k] or not player(p) or not near(p,obj(k,"entry"),10) then return end
    local r=ledger(p,k)
    if r then collect(p,k,r) end
end
VluWorldEncounterMenu={}
function VluWorldEncounterMenu:fillObjectMenuResponse(o,m,p)
    local k,role=tagged(o)
    if not k then return end
    local menu=LuaObjectMenuResponse(m)
    if role=="entry" then
        menu:addRadialMenuItem(20,3,fieldObjects[k].entry[3])
    else
        for _,r in ipairs(sites[k].stations) do
            if role==r[1] then menu:addRadialMenuItem(20,3,r[2]);break end
        end
    end
end
function VluWorldEncounterMenu:handleObjectMenuSelect(o,p,n)
    local k,role=tagged(o)
    if not k or not player(p) or not near(p,o,9) then return 0 end
    if role=="entry" then
        if n==20 then
            say(p,fieldObjects[k].entry[4])
            createEvent(1,ns,"recover",p,k)
        end
    elseif n==20 then
        createEvent(1,ns,"operate",obj(k,"entry"),string.format("%d:%d:%d",id(o),id(p),get(k,"round")))
    end
    return 0
end
function E:operate(entry,args)
    local k=tagged(entry)
    local oid,pid,round=args:match("^(%d+):(%d+):(%d+)$")
    if not k or tonumber(round)~=get(k,"round") then return end
    local o,p=getSceneObject(tonumber(oid)),getSceneObject(tonumber(pid))
    local site,role=tagged(o)
    if site==k and player(p) and near(p,o,10) and not CreatureObject(p):isDead() then act(k,role,p) end
end
local prizeActions={
    beacon="Toss the survey beacon",lift="Operate the cage lift",whistle="Learn or perform the Huntmaster's call",hide="Apply the scarred hide to your creature mount",
    signet="Apply weathered clan paint to carried Mandalorian armor",comlink="Play the expedition's last transmission",reliquary="Listen to the whispers"
}
for item,data in pairs(frontierRewards) do
    if data[3] and data[3]~="material" then prizeActions[item]=data[3] end
end
prizeActions.scrambler="Scramble your identity at the auction"
local function prizeKey(o)
    return SceneObject(o):getTemplateObjectPath():match("^object/tangible/vlu_encounter/(%a+)%.iff$")
end
VluEncounterPrizeMenu={}
function VluEncounterPrizeMenu:fillObjectMenuResponse(o,m,p)
    local label=prizeActions[prizeKey(o)]
    if label then LuaObjectMenuResponse(m):addRadialMenuItem(131,3,label) end
end
function VluEncounterPrizeMenu:handleObjectMenuSelect(o,p,n)
    if n~=131 or not player(p) then return 0 end
    local k=prizeKey(o)
    local own=SceneObject(o):isASubChildOf(p)
    if k=="scrambler" and own then
        if near(p,obj("hutta","seal"),18) and get("hutta","phase")==1 and get("hutta","alarm")==0 then
            act("hutta","seal",p);say(p,"Your forged bidder identity passes the vault check.")
        else say(p,"The scrambler needs a quiet auction floor and a bidder signal nearby.") end
    elseif frontierRewards[k] and frontierRewards[k][3] and not own then
        if not near(o,p,8) then return 0 end
        local cell=SceneObject(o):getParent()
        local building=cell and SceneObject(cell):getParent()
        if not building or not SceneObject(building):isBuildingObject() then return 0 end
        if k=="auctionDroid" then
            if BuildingObject(building):getOwnerID()~=id(p) then return 0 end
            TangibleObject(building):setLuaStringData("auctionHerald",string.format("%d",id(o)))
            dropObserver(ENTEREDBUILDING,ns,"welcomeVisitor",building)
            createObserver(ENTEREDBUILDING,ns,"welcomeVisitor",building,1)
            say(p,"The auction droid will announce visitors to this house.")
        elseif k=="craneModel" then
            local s=SceneObject(o)
            local turned=TangibleObject(o):getLuaStringData("turned")=="1"
            s:updateDirection(turned and 0 or math.pi/2)
            TangibleObject(o):setLuaStringData("turned",turned and "0" or "1")
            say(p,"The boom swings its load across the miniature yard.")
        elseif k=="drum" or k=="radio" or k=="houseBell" then
            local sound=k=="drum" and "drum" or k=="radio" and "signoff" or "bell"
            for _,listener in ipairs(SceneObject(o):getPlayersInRange(35) or {}) do
                if near(o,listener,35) then CreatureObject(listener):playMusicMessage("sound/vlu_frontier_"..sound..".snd") end
            end
        end
    elseif k=="beacon" and own then
        if SceneObject(p):getZoneName()=="hoth" and near(p,obj("hoth","boss"),65) then act("hoth","throw",p) end
    elseif k=="lift" or k=="comlink" or k=="reliquary" then
        if not near(o,p,7) or SceneObject(o):getParentID()==0 then return 0 end
        local cell=SceneObject(o):getParent()
        local building=SceneObject(cell):getParent()
        if not building or not SceneObject(building):isBuildingObject() then return 0 end
        if k=="lift" then
            if BuildingObject(building):getOwnerID()~=id(p) then return 0 end
            local raised=TangibleObject(o):getLuaStringData("liftRaised")=="1"
            local s=SceneObject(o)
            s:teleport(s:getPositionX(),s:getPositionZ()+(raised and -1.5 or 1.5),s:getPositionY(),s:getParentID())
            TangibleObject(o):setLuaStringData("liftRaised",raised and "0" or "1")
        elseif k=="comlink" then
            CreatureObject(p):playMusicMessage("sound/vlu_encounter_survey.snd")
            say(p,"Survey Three to camp. It follows the noise. I'll keep the beacon on until you're clear.")
        else
            CreatureObject(p):playMusicMessage("sound/vlu_encounter_keeper.snd")
            say(p,"Three voices speak at once. The fourth whispers your name.")
        end
    elseif own and k=="whistle" then
        writeScreenPlayData(p,ns,"petCall","1")
        say(p,"The call is yours. Target your pet and use /whistle whenever you wish.")
        CreatureObject(p):doAnimation("whistle")
        CreatureObject(p):playMusicMessage("sound/vlu_encounter_whistle.snd")
        local pet=getSceneObject(CreatureObject(p):getTargetID())
        if pet and SceneObject(pet):isAiAgent() and CreatureObject(pet):getOwner()==p then CreatureObject(pet):doAnimation("happy") end
    elseif own and k=="signet" then
        local inv=SceneObject(p):getSlottedObject("inventory")
        local count=0
        for idx=0,SceneObject(inv):getContainerObjectsSize()-1 do
            local piece=SceneObject(inv):getContainerObject(idx)
            if piece and SceneObject(piece):getTemplateObjectPath():match("/armor/mandalorian/") then
                local applied=false
                for j,color in ipairs({47,103}) do
                    local key="/private/index_color_"..j
                    if TangibleObject(piece):getPaletteColorCount(key)>color then
                        TangibleObject(piece):setCustomizationVariable(key,color);applied=true
                    end
                end
                if applied then count=count+1 end
            end
        end
        say(p,"Weathered clan paint applied to "..count.." armor pieces.")
    elseif own and k=="hide" then
        local mount=SceneObject(p):getParent()
        if not CreatureObject(p):isRidingMount() or not mount or not SceneObject(mount):isAiAgent() or CreatureObject(mount):getOwner()~=p then
            say(p,"Ride your creature mount before applying this pattern.");return 0
        end
        local count=0
        for _,key in ipairs({"/private/index_color_1","/private/index_color_2","/private/index_color_skin"}) do
            local colors=TangibleObject(mount):getPaletteColorCount(key)
            if colors>1 then TangibleObject(mount):setCustomizationVariable(key,math.floor(colors*.7));count=count+1 end
        end
        say(p,count>0 and "The scarred hide pattern is applied." or "This mount's hide has no dye channels.")
    end
    return 0
end

function E:welcomeVisitor(building,p)
    if not player(p) then return 0 end
    local herald=getSceneObject(tonumber(TangibleObject(building):getLuaStringData("auctionHerald")) or 0)
    if not herald or not SceneObject(herald):isASubChildOf(building) then return 1 end
    local message="The auction droid announces the arrival of "..CreatureObject(p):getFirstName().."."
    say(p,message)
    for _,listener in ipairs(SceneObject(herald):getPlayersInRange(60) or {}) do
        if listener~=p and SceneObject(listener):isASubChildOf(building) then say(listener,message) end
    end
    return 0
end
