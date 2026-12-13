VluFortifiedBunkers=ScreenPlay:new{screenplayName="VluFortifiedBunkers"}
local E=VluFortifiedBunkers
local ns=E.screenplayName
registerScreenPlay(ns,true)
local sites=dofile("scripts/screenplays/vlu_bunker_sites.lua")

-- Cell-local coordinates follow the Cobral bunker floor, including both stair landings.
local rooms={{2,-.4,.3,0},{3,4.5,.3,-4.4},{4,-5.1,-6.8,5.3},{7,-1,-13.8,7.4},
             {9,1,-20.7,8},{10,1.6,-20.8,26.5}}
local guards={
    {1,-3,-2,1},{1,1.2,2.6,1},{2,-.3,.4,2},{3,0,0,1},
    {4,-8,2.5,2},{4,-7,-2.5,1},{4,6,1.7,3},{4,7,-.5,1},{4,-4,0,2},
    {5,-2.8,-2.5,3},{5,3.8,-2.8,2},{5,.3,3.4,4},
    {6,-4.1,-4,3},{6,3.6,-4,4},{6,3.7,5.4,3}}
-- Place decorations against the edges of each room. The middle line stays open to the next door.
local dressing={{1,-3,-3},{1,2,2.5},{1,-2.8,-1.8},{2,.6,.6},{3,-.7,.5},
    {4,-8.5,2.7},{4,-7,2.8},{4,-5.5,2.8},{4,6.5,2.5},{4,7,.6},{4,6.5,-1.7},
    {5,-2.8,-2.7},{5,3.7,-2.8},{5,.7,3.7},{5,-2.1,-1.4},
    {6,-4.1,-4.3},{6,-4.1,-2.5},{6,-4.1,2},{6,-4.1,4.9},{6,3.7,4.9},{6,3.7,2.7},{6,3.6,-3.9}}
local function id(o) return SceneObject(o):getObjectID() end
local function player(o) return o and SceneObject(o):isPlayerCreature() end
local function owner(o)
    if not o or not SceneObject(o):isCreatureObject() then return end
    if player(o) then return o end
    return CreatureObject(o):getOwner()
end
local function number(o,k) return tonumber(TangibleObject(o):getLuaStringData(k)) or 0 end
local function set(o,k,n) TangibleObject(o):setLuaStringData(k,tostring(n)) end
local function ref(o,k)
    local n=number(o,k)
    if n~=0 then return getSceneObject(n) end
end
local function save(o,k,p) TangibleObject(o):setLuaStringData(k,string.format("%d",id(p))) end
local function building(o)
    local cell=SceneObject(o):getParent()
    return cell and SceneObject(cell):getParent()
end
local function inside(o,b)
    return o and b and SceneObject(o):isASubChildOf(b)
end
local function near(o,p,r)
    return p and SceneObject(o):getParentID()==SceneObject(p):getParentID() and SceneObject(o):isInRangeWithObject(p,r)
end
local function positioned(b,n,dx,dy)
    local r=rooms[n]
    return r[2]+dx,r[3],r[4]+dy,id(assert(BuildingObject(b):getCell(r[1])))
end
local function prop(b,path,n,dx,dy,h,angle,label)
    local x,z,y,c=positioned(b,n,dx,dy)
    local o=assert(spawnSceneObject(SceneObject(b):getZoneName(),"object/"..path..".iff",x,z+h,y,c,math.rad(angle)),path)
    if label then SceneObject(o):setCustomObjectName(label) end
    return o
end
local function mob(b,role,n,dx,dy,respawn)
    local k=SceneObject(b):getZoneName()
    local x,z,y,c=positioned(b,n,dx,dy)
    return assert(spawnMobile(k,"vlu_bunker_"..k.."_"..role,respawn,x,z,y,180,c),k.."/"..role)
end
local function notice(b,text)
    for _,p in ipairs(SceneObject(b):getPlayersInRange(120) or {}) do
        if inside(p,b) then CreatureObject(p):sendSystemMessage(text) end
    end
end
local function remove(o)
    if o then SceneObject(o):destroyObjectFromWorld() end
end
local function engage(o,p)
    if o and p then AiAgent(o):setDefender(p);CreatureObject(o):engageCombat(p) end
end
local function hurt(p,source,fraction)
    if player(p) and not CreatureObject(p):isIncapacitated() and not CreatureObject(p):isDead() then
        CreatureObject(p):inflictDamage(source,0,math.floor(CreatureObject(p):getMaxHAM(0)*fraction),0)
    end
end
local function signal(o)
    SceneObject(o):playEffect("clienteffect/trap_electric_01.cef","")
end
local function move(o,b,n,dx,dy)
    local x,z,y,cell=positioned(b,n,dx,dy)
    -- SceneObject is a shared Lua wrapper. Resolve all cell coordinates before binding the mover.
    SceneObject(o):teleport(x,z,y,cell)
end
local function auxiliary(b,role,dx,dy,p)
    local n=number(b,"auxCount")+1
    local o=mob(b,role,6,dx,dy,-1)
    save(b,"aux"..n,o);set(b,"auxCount",n)
    engage(o,p)
    return o
end
local function clearAdds(b)
    for n=1,number(b,"auxCount") do remove(ref(b,"aux"..n));set(b,"aux"..n,0) end
    set(b,"auxCount",0)
end
local function hasControl(b,i) return number(b,"used"..i)==1 end
local function sceneControl(b,i)
    local k=SceneObject(b):getZoneName()
    local control=sites[k].controls[i]
    local o=prop(b,"tangible/"..control[3],control[4],.6,1.2,.15,45,control[1])
    SceneObject(o):setObjectMenuComponent("VluBunkerControlMenu")
    set(o,"index",i);save(b,"control"..i,o)
end
function E:arm(b)
    local k=SceneObject(b):getZoneName()
    clearAdds(b)
    for i in ipairs(sites[k].controls) do
        remove(ref(b,"control"..i));set(b,"used"..i,0);sceneControl(b,i)
    end
    for _,field in ipairs({"turn","started","droids","doubles","mountPhase","shieldUntil","coolant","lastTarget","shot","trail","cast"}) do set(b,field,0) end
    set(b,"mount",0)
    if k=="hoth" then
        local x,z,y,c=positioned(b,6,-2,3)
        SceneObject(ref(b,"feature")):teleport(x,z+1.65,y,c)
    end
    if k=="hutta" then
        remove(ref(b,"glass"))
        save(b,"glass",prop(b,"tangible/loot/mustafar/must_display_case",6,-2.5,1.5,0,90,"Mirrored display case"))
    end
    local o=mob(b,5,6,0,4.6,-1)
    save(b,"boss",o)
    createObserver(DAMAGERECEIVED,ns,"hit",o)
    createObserver(OBJECTDESTRUCTION,ns,"victory",o)
end
function E:build(k,s)
    -- The public doorway is 11 m north of the foundation on this bunker model.
    local b=assert(spawnSceneObject(k,"object/building/general/rori_cobral_bunker.iff",s.x,s.foundationZ,s.y-(s.doorOffset or 11),0,0))
    SceneObject(b):setCustomObjectName(s.name)
    for i,d in ipairs(dressing) do
        local path=s.decor[(i-1)%#s.decor+1]
        local high=path:find("chandelier") and 2.7 or 0
        prop(b,"tangible/"..path,d[1],d[2],d[3],high,i*67)
    end
    if k=="hoth" or k=="mustafar" or k=="mandalore" then
        local x,y=s.x+16,s.y+12
        assert(spawnSceneObject(k,"object/"..s.feature..".iff",x,getTerrainHeight(b,x,y),y,0,.6))
    end
    local feature=({hoth="tangible/vlu_bunker/repair_cradle",mustafar="tangible/vlu_bunker/recoil_rail",
        mandalore="tangible/furniture/decorative/vlu_frontier_lift"})[k] or s.feature
    local o=prop(b,feature,6,-2,3,k=="hoth" and 1.65 or 0,90,s.featureName)
    save(b,"feature",o)
    if k=="moraband" then
        prop(b,"tangible/vlu_bunker/seal_chains",6,-2,3,0,90)
    elseif k=="hutta" then
        prop(b,"tangible/furniture/decorative/vlu_frontier_water",6,.2,-.8,.02,0)
        for i=1,11 do
            local angle=2*math.pi*i/11
            prop(b,"tangible/furniture/all/frn_all_chair_upholstered_s1",6,math.cos(angle)*2.6,math.sin(angle)*3,0,-i*360/11,"A veiled guest's place")
        end
    elseif k=="mustafar" then
        save(b,"lamp",prop(b,"tangible/furniture/decorative/vlu_frontier_light",6,1,-3,1.1,0,"Battery warning lamp"))
    end
    for _,g in ipairs(guards) do mob(b,g[4],g[1],g[2],g[3],900) end
    self:arm(b)
    print("Vlu bunker ready: "..s.name)
    return b
end
function E:start()
    for k,s in pairs(sites) do
        if isZoneEnabled(k) then
            local ok,err=pcall(self.build,self,k,s)
            if not ok then printLuaError("Failed bunker "..s.name.." "..tostring(err)) end
        end
    end
end
local function living(o) return o and not CreatureObject(o):isDead() end
local function target(b,boss)
    local p=owner(getSceneObject(CreatureObject(boss):getTargetID()))
    if player(p) and inside(p,b) and near(p,boss,48) and living(p) then return p end
    for _,o in ipairs(SceneObject(boss):getPlayersInRange(48) or {}) do
        if near(o,boss,48) and living(o) and number(boss,"fighter"..id(o))==1 then return o end
    end
end
local function heal(o,amount)
    local c=CreatureObject(o)
    c:setHAM(0,math.min(c:getMaxHAM(0),c:getHAM(0)+math.floor(amount)))
end
function E:hit(o,attacker,amount)
    local b=building(o)
    local p=owner(attacker)
    if not b or ref(b,"boss")~=o or not player(p) or not inside(p,b) or (tonumber(amount) or 0)<=0 then return 0 end
    set(o,"fighter"..id(p),1)
    if number(b,"started")==0 then
        set(b,"started",1)
        createEvent(2400,ns,"pulse",b,string.format("%d",id(o)))
    end
    local k=SceneObject(b):getZoneName()
    if k=="mustafar" and number(b,"shieldUntil")<=os.time() or k=="moraband" and not hasControl(b,3) then heal(o,amount*.86) end
    return 0
end
local function ash(b,o,p,t)
    if t%3==1 then
        signal(ref(b,"lamp"));notice(b,"The amber lamps flare. Kharos plants a burning boot on the deck.")
        local s=SceneObject(p)
        set(b,"trailX",s:getPositionX());set(b,"trailY",s:getPositionY())
        set(b,"trail",1)
    elseif t%3==2 and number(b,"trail")==1 then
        for _,pc in ipairs(SceneObject(o):getPlayersInRange(36) or {}) do
            local x,y=SceneObject(pc):getPositionX(),SceneObject(pc):getPositionY()
            if near(o,pc,36) and (x-number(b,"trailX"))^2+(y-number(b,"trailY"))^2<10 then
                SceneObject(pc):playEffect("clienteffect/combat_explosion_lair_large.cef","");hurt(pc,o,.32)
            end
        end
    elseif t%3==0 and number(b,"shieldUntil")<=os.time() then
        signal(o);notice(b,"The recoil shield closes. Steam pours from the loading aisle.")
        for _,pc in ipairs(SceneObject(o):getPlayersInRange(8) or {}) do if near(pc,o,8) then hurt(pc,o,.16) end end
    end
end
local function iron(b,o,p,t)
    if number(b,"mountPhase")==0 then
        if t==1 then
            notice(b,"Kord drops from the gantry. The hoist starts lowering her Basilisk.")
            if not hasControl(b,1) then
                local x,z,y,c=positioned(b,6,-2,3)
                SceneObject(p):teleport(x,z,y,c)
                CreatureObject(p):setPosture(KNOCKEDDOWN)
                hurt(p,o,.12)
                notice(b,"The hook catches a fighter against the gantry. Jam the hoist to stop the next pass!")
            end
        end
        if t<3 then return end
        if not hasControl(b,1) then
            local d=auxiliary(b,6,-1,1,p)
            save(b,"mount",d);notice(b,"The Basilisk clears the hoist. Its cannon tracks the forge floor.")
        end
        set(b,"mountPhase",1)
    end
    local mount=ref(b,"mount")
    if not hasControl(b,1) and living(mount) then
        local saddle=SceneObject(mount)
        local x,z,y,cell=saddle:getPositionX(),saddle:getPositionZ()+.9,saddle:getPositionY(),saddle:getParentID()
        SceneObject(o):teleport(x,z,y,cell)
        signal(mount);hurt(p,mount,.16)
    else
        if number(b,"mountPhase")==1 then
            notice(b,"Kord takes up the Beskar Breaker. Sparks jump where its head scrapes the floor.")
            set(b,"mountPhase",2)
        end
        if t%2==0 then
            move(o,b,6,0,1)
            for _,pc in ipairs(SceneObject(o):getPlayersInRange(7) or {}) do if near(pc,o,7) then hurt(pc,o,.27) end end
        end
    end
end
local function garrison(b,o,p,t)
    if hasControl(b,1) then
        if t%4==0 then notice(b,"Voss levels his repeater and rakes the line in front of him.");hurt(p,o,.20) end
        return
    end
    local head=ref(b,"feature")
    if t%2==1 then
        SceneObject(head):faceObject(p,true);set(b,"lane",SceneObject(p):getPositionX())
        notice(b,"The crippled walker's targeting lamp sweeps the motor pool. Clear its firing lane!")
    else
        signal(head)
        for _,pc in ipairs(SceneObject(o):getPlayersInRange(48) or {}) do
            if near(pc,o,48) and math.abs(SceneObject(pc):getPositionX()-number(b,"lane"))<2 then hurt(pc,o,.42) end
        end
    end
end
local function banquet(b,o,p,t)
    local count=number(b,"droids")
    if t%2==1 and count<11 then
        local wavesize=math.min(2,11-count)
        for i=1,wavesize do
            local a=2*math.pi*(count+i)/11
            auxiliary(b,6,math.cos(a)*2.6,math.sin(a)*3,p)
        end
        set(b,"droids",count+wavesize)
        notice(b,wavesize==1 and "The last covered guest rises, blades extended." or "Two veils fall away. Assassin droids step over the banquet chairs.")
    end
    if t%4==2 and number(b,"doubles")<3 and not hasControl(b,1) then
        local n=number(b,"doubles")+1
        local d=auxiliary(b,"mirror",n%2==0 and -2 or 2,3-n,p)
        save(b,"double"..n,d);set(b,"doubles",n)
        move(o,b,6,math.random(-2,2),math.random(-2,3))
        signal(o);notice(b,"Three reflections move on the glass. Only the prince's boots disturb the water.")
    end
end
local function ossuary(b,o,p,t)
    if not hasControl(b,1) and t%3==0 then heal(o,CreatureObject(o):getMaxHAM(0)*.055);signal(o) end
    if not hasControl(b,2) and t%2==0 then signal(p);hurt(p,o,.23) end
    if t%5==1 then
        local remaining={}
        for i=1,3 do if not hasControl(b,i) then table.insert(remaining,i) end end
        if #remaining>0 then
            local mask=remaining[(math.floor(t/5)%#remaining)+1]
            local room=sites.moraband.controls[mask][4]
            notice(b,"A sarcophagus chain snaps taut and drags a fighter into an apprentice's chamber!")
            move(p,b,room,0,0)
            if not living(ref(b,"apprentice"..mask)) then
                local a=mob(b,6,room,.7,-.3,-1);save(b,"apprentice"..mask,a)
                local n=number(b,"auxCount")+1;set(b,"auxCount",n);save(b,"aux"..n,a)
            end
            engage(ref(b,"apprentice"..mask),p)
        end
    end
end
local turns={mandalore=iron,hoth=garrison,hutta=banquet,moraband=ossuary,mustafar=ash}
function E:pulse(b,stamp)
    local o=ref(b,"boss")
    if not living(o) or id(o)~=tonumber(stamp) then return end
    local p=target(b,o)
    if p then
        set(b,"lastTarget",os.time())
        local t=number(b,"turn")+1;set(b,"turn",t)
        turns[SceneObject(b):getZoneName()](b,o,p,t)
    else
        if number(b,"lastTarget")==0 then set(b,"lastTarget",os.time()) end
        if os.time()-number(b,"lastTarget")>=120 then
            remove(o);self:arm(b);return
        end
    end
    createEvent(4500,ns,"pulse",b,stamp)
end
function E:victory(o,killer)
    local b=building(o)
    if not b or ref(b,"boss")~=o then return 1 end
    local s=sites[SceneObject(b):getZoneName()]
    local members={}
    local function include(p)
        if player(p) and inside(p,b) then members[id(p)]=p end
    end
    local function credit(actor)
        local p=owner(actor)
        if not player(p) or not inside(p,b) then return end
        include(p)
        local c=CreatureObject(p)
        for i=0,c:getGroupSize()-1 do
            local peer=c:getGroupMember(i)
            if player(peer) and near(p,peer,55) then include(peer) end
        end
    end
    credit(killer)
    for _,p in ipairs(CreatureObject(o):getDamageDealerList() or {}) do credit(p) end
    for _,p in ipairs(CreatureObject(o):getHealingThreatList() or {}) do credit(p) end
    for _,p in ipairs(SceneObject(b):getPlayersInRange(120) or {}) do
        if number(o,"fighter"..id(p))==1 then credit(p) end
    end
    for _,p in pairs(members) do
        local ghost=CreatureObject(p):getPlayerObject()
        if ghost and not PlayerObject(ghost):hasBadge(s.index+1) then PlayerObject(ghost):awardBadge(s.index+1) end
    end
    set(b,"boss",0);clearAdds(b)
    notice(b,s.cast[5][1].." has fallen.")
    createEvent(1800000,ns,"arm",b,"")
    return 1
end
VluBunkerControlMenu={}
local function controlContext(o,p)
    if not player(p) or not near(o,p,8) or not living(p) or CreatureObject(p):isIncapacitated() then return end
    local b=building(o)
    if not b then return end
    local s=sites[SceneObject(b):getZoneName()]
    local i=number(o,"index")
    if s and s.controls[i] and ref(b,"control"..i)==o and ref(b,"boss") then return b,s,i end
end
function VluBunkerControlMenu:fillObjectMenuResponse(o,m,p)
    local b,s,i=controlContext(o,p)
    if b then LuaObjectMenuResponse(m):addRadialMenuItem(20,3,s.controls[i][2]) end
end
function VluBunkerControlMenu:handleObjectMenuSelect(o,p,n)
    local b,s,i=controlContext(o,p)
    if n==20 and b then
        createEvent(1,ns,"operate",b,string.format("%d:%d:%d",id(o),id(p),id(ref(b,"boss"))))
    end
    return 0
end
function E:operate(b,args)
    local oid,pid,bid=args:match("^(%d+):(%d+):(%d+)$")
    local o,p=getSceneObject(tonumber(oid)),getSceneObject(tonumber(pid))
    if not o then return end
    local structure,s,i=controlContext(o,p)
    if structure~=b or id(ref(b,"boss"))~=tonumber(bid) then return end
    local k=SceneObject(b):getZoneName()
    if k=="mustafar" then
        if i==1 then set(b,"coolant",os.time()+45);notice(b,"Coolant jets hiss. The recoil catch can be pulled for 45 seconds.")
        elseif number(b,"coolant")>=os.time() then
            set(b,"coolant",0);set(b,"shieldUntil",os.time()+35);signal(ref(b,"feature"))
            notice(b,"The breech kicks back. Kharos loses his recoil shield for 35 seconds.")
        else CreatureObject(p):sendSystemMessage("Bleed the coolant before pulling the catch.") end
        return
    end
    if hasControl(b,i) then return end
    set(b,"used"..i,1);set(ref(b,"boss"),"fighter"..id(p),1)
    if k=="hoth" then
        move(ref(b,"feature"),b,6,-2,3);signal(ref(b,"feature"))
        notice(b,"The cradle shears off. The walker crashes into the trench and its guns fall silent.")
    elseif k=="mandalore" then
        local mount=ref(b,"mount")
        if living(mount) then remove(mount) end
        notice(b,"The hoist dog locks. The suspended Basilisk slams into the forge gantry.")
    elseif k=="hutta" then
        signal(ref(b,"glass"));remove(ref(b,"glass"));set(b,"glass",0)
        for n=1,number(b,"doubles") do remove(ref(b,"double"..n)) end
        notice(b,"The shutters crash through the display glass. The prince's reflections disappear.")
    else
        signal(o);notice(b,s.controls[i][1].." breaks. Its apprentice's gift fades from the keeper.")
    end
    SceneObject(o):setCustomObjectName(s.controls[i][1].." (broken)")
end
VluBunkerTrophyMenu={}
local actions={walker_head="Engage the tracking servo",battery_breech="Cycle the breech",funerary_mask="Listen at the mask"}
local function trophy(o,p)
    if not player(p) or not near(o,p,8) then return end
    local b=building(o)
    if not b or not SceneObject(b):isBuildingObject() then return end
    local key=SceneObject(o):getTemplateObjectPath():match("^object/tangible/vlu_bunker/(%w+_%w+)%.iff$")
    return key,b
end
function VluBunkerTrophyMenu:fillObjectMenuResponse(o,m,p)
    local key=trophy(o,p)
    if actions[key] then LuaObjectMenuResponse(m):addRadialMenuItem(131,3,actions[key]) end
end
function VluBunkerTrophyMenu:handleObjectMenuSelect(o,p,n)
    if n~=131 then return 0 end
    local key,b=trophy(o,p)
    if key=="walker_head" then
        if BuildingObject(b):getOwnerID()~=id(p) then return 0 end
        save(b,"trackingHead",o)
        dropObserver(ENTEREDBUILDING,ns,"visitor",b)
        createObserver(ENTEREDBUILDING,ns,"visitor",b,1)
        SceneObject(o):faceObject(p,true)
        CreatureObject(p):sendSystemMessage("The tracking servo engages. The walker head will follow arriving visitors.")
    elseif key=="battery_breech" then
        local turn=1-number(o,"turned");set(o,"turned",turn)
        SceneObject(o):updateDirection(turn*math.pi/2);signal(o)
    elseif key=="funerary_mask" then
        CreatureObject(p):playMusicMessage("sound/vlu_encounter_keeper.snd")
        CreatureObject(p):sendSystemMessage("From behind the mask a voice whispers, 'Eight seals were mercy.'")
    end
    return 0
end
function E:visitor(b,p)
    local head=ref(b,"trackingHead")
    if not head or not inside(head,b) then return 1 end
    if player(p) then SceneObject(head):faceObject(p,true) end
    return 0
end
