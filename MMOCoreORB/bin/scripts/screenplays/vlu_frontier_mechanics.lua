-- Called on the same per-entrance event thread as the public encounter ledger.
return function(api)
local get,set,obj,remove,move,tele,near,alive,engage=api.get,api.set,api.obj,api.remove,api.move,api.tele,api.near,api.alive,api.engage
local mobile,prop,tag,boss,say,announce=api.mobile,api.prop,api.tag,api.spawnBoss,api.say,api.announce
local F={}
local function captive(k,role,room,name,template)
    local o=mobile(k,role,template or "vlu_front_civilian",room,role=="survivor2" and -2 or 2,1,name)
    if o then CreatureObject(o):setPvpStatusBitmask(0) end
    return o
end
local function free(k,role,dest)
    if get(k,"saved"..role)==1 then return end
    set(k,"saved"..role,1)
    local o=obj(k,role)
    if o then move(o,obj(k,dest)) end
    set(k,"rescues",get(k,"rescues")+1)
end
local function sound(o,path)
    for _,p in ipairs(SceneObject(o):getPlayersInRange(65) or {}) do CreatureObject(p):playMusicMessage(path) end
end
local function scene(k,role,path,room,x,y,z,label)
    local o=assert(prop(k,"object/"..path..".iff",room,x,y,z),k.." "..role)
    if label then SceneObject(o):setCustomObjectName(label) end
    return tag(k,role,o)
end
local wreck="static/structure/general/lucky_despot_debris_lg_engine_s01"
local crate="static/structure/military/bunker_crate_style_01"
local pipes="static/structure/general/allum_mine_pipes_s01"
local bones="static/structure/tatooine/skeleton_krayt_ribcage"
local trunk="tangible/furniture/decorative/vlu_frontier_roots"
local dish="static/structure/tatooine/debris_tatt_radar_dish"
local catwalk="static/structure/endor/endor_catwalk"
local model="tangible/furniture/decorative/vlu_frontier_"
local decor={
 ordmantell={{"wreck",wreck,"entry",-8,6},{"boom",model.."yardcrane","entry",5,1,0,"Salvage Crane"},{"roof",model.."roof","entry",15,2,6,"Freighter Roof Plate"},{"load",model.."magnet","arena",1,1,5,"Salvage Magnet"}},
 naboo={{"idol","static/structure/naboo/gungan_sacred_head_s01","entry",-7,6},{"watchSluice",pipes,"arena",-3,1},{"watergate",pipes,"middle",3,2},{"watchWater",model.."water","middle",0,0},{"bellWater",model.."water","arena",0,0,1},{"bellArt","tangible/loot/collectible/collectible_rewards/gong","arena",1,2}},
 kashyyyk={{"deck",model.."lift","entry",-6,2},{"chainwheel",pipes,"inner",1,4},{"raisedDeck",model.."lift","middle",-4,3}},
 talus={{"westLight",model.."light","arena",-5,2,2},{"eastLight",model.."light","arena",5,2,2},{"relayA",dish,"entry",-5,3},{"relayB",dish,"entry",13,8},{"relayC",dish,"entry",-17,15}},
 endor={{"roots",trunk,"entry",8,5},{"rootArch",trunk,"outer",-3,3},{"branches",catwalk,"inner",1,4},{"larderBones",bones,"outer",-4,2},{"canopy",catwalk,"arena",0,2,1},{"logArt",model.."log","arena",-3,2,5}},
 lok={{"shellArt",model.."shell","arena",3,4},{"duct",pipes,"inner",2,2},{"prisonArt","static/item/item_cage_bamboo","outer",1,3},{"armoryFuse",model.."light","inner",0,1,.3},{"prisonFuse",model.."light","outer",0,1,.3}},
 hutta={{"podium","tangible/furniture/jedi/frn_all_dark_throne","outer",2,3},{"vaultArt",crate,"arena",-1,3},{"lotCrate",crate,"outer",-4,3}},
 dathomir={{"arch",model.."skeleton","entry",5,4},{"arch2",model.."skeleton","entry",-6,11},{"arch3",model.."skeleton","inner",2,1},{"boneChime",bones,"arena",-2,4,2}}
}
function F.build(k)
    for _,row in ipairs(decor[k]) do scene(k,table.unpack(row)) end
end
local fields={"engaged","lastVisitor","rescues","drained","feat","stealth","record","burned","challenge","shortcut","alarm","deadline","armorySafe","prisonSafe","stage","dishes","next","noise","grip","ground","blackout","rescueWindow"}
function F.begin(k)
    for _,f in ipairs(fields) do set(k,f,0) end
    for _,f in ipairs({"survivor1","survivor2","survivor3","operator","guard4","guard5","auctioneer","bidder1","bidder2"}) do remove(k,f);set(k,"saved"..f,0) end
    if k=="kashyyyk" then tele(obj(k,"raisedDeck"),k,"inner",1,0,-.15)
    elseif k=="endor" then tele(obj(k,"logArt"),k,"arena",-3,2,5)
    elseif k=="naboo" then tele(obj(k,"bellWater"),k,"arena",0,0,1);tele(obj(k,"watchWater"),k,"middle",0,0,1)
    elseif k=="talus" then tele(obj(k,"westLight"),k,"arena",-5,2,2);tele(obj(k,"eastLight"),k,"arena",5,2,2) end
    if k=="ordmantell" then
        for i,room in ipairs({"outer","middle","inner"}) do captive(k,"survivor"..i,room,({"Engineer","Deckhand","Navigator"})[i]) end
    elseif k=="kashyyyk" or k=="endor" then
        for i=1,2 do captive(k,"survivor"..i,k=="endor" and "outer" or "inner",k=="endor" and (i==1 and "Captive Trapper" or "Captive Pathfinder") or (i==1 and "Wookiee Scout" or "Wookiee Guide"),k=="kashyyyk" and "vlu_chainlift_captive" or nil) end
    elseif k=="talus" then captive(k,"operator","arena","Relay Operator","vlu_relay_operator")
    elseif k=="hutta" then
        captive(k,"auctioneer","outer","Auctioneer of Names");captive(k,"bidder1","middle","Bidder with a Brass Seal");captive(k,"bidder2","outer","Masked Information Broker");set(k,"record",getRandomNumber(3))
        for i=1,3 do local guard=obj(k,"guard"..i);if guard then CreatureObject(guard):setPvpStatusBitmask(ATTACKABLE) end end
    elseif k=="dathomir" then captive(k,"survivor1","arena","Surviving Quarry");boss(k,"inner")
    elseif k=="lok" then tele(obj(k,"armoryFuse"),k,"inner",0,1,.3);tele(obj(k,"prisonFuse"),k,"outer",0,1,.3);captive(k,"survivor1","outer","Powder Magazine Prisoner") end
end
local function rideLift(k,p,room)
    local station=obj(k,room=="middle" and "ascend" or "brake")
    local platform=obj(k,"raisedDeck")
    tele(platform,k,room,1,1,-.15)
    for _,rider in ipairs(SceneObject(station):getPlayersInRange(12) or {}) do
        if near(rider,station,12) then tele(rider,k,room,2,1) end
    end
    tele(p,k,room,2,1)
    for i=1,2 do local o=obj(k,"survivor"..i);if o then tele(o,k,room,i,2) end end
end
local colors={"crimson","golden","cobalt"}
function F.act(k,r,p)
    local b=obj(k,"boss")
    local now=os.time()
    set(k,"engaged",1);set(k,"lastVisitor",now)
    if k=="ordmantell" then
        local i=r:match("^crew(%d)$")
        if i then free(k,"survivor"..i,"bridge");set(k,"feat",get(k,"rescues")==3 and 1 or 0)
        elseif r=="board" then tele(p,k,"outer",0,0)
        elseif r=="bridge" then tele(p,k,"arena",-4,2);boss(k)
        elseif r=="magnet" and alive(b) then
            if near(b,obj(k,r),9) then set(k,"ground",now+30);CreatureObject(b):setPosture(KNOCKEDDOWN);announce(b,"The magnet tears the plating off the loader!")
            else say(p,"Draw the loader beneath the magnet first.") end
        end
    elseif k=="naboo" then
        if r=="bell" then
            if not b then set(k,"feat",get(k,"drained")==2 and 1 or 0);b=boss(k);if b then tele(b,k,"arena",-8,-3) end end
            sound(obj(k,r),"sound/vlu_frontier_bell.snd"); move(b,obj(k,r));engage(b,p)
        else set(k,"drained",r=="sluice1" and 1 or 2);tele(obj(k,"watchWater"),k,"middle",0,0,r=="sluice1" and -1 or 1);tele(obj(k,"bellWater"),k,"arena",0,0,r=="sluice1" and 1 or -1);announce(p,"Water rushes out of this chamber and into the other.") end
    elseif k=="kashyyyk" then
        if r=="descend" then
            tele(p,k,"inner",1,0);tele(obj(k,"raisedDeck"),k,"inner",1,0,-.15);say(p,"The empty counterweight carries you down to the slaver camp.")
        elseif r=="chains" or r=="chains2" then free(k,r=="chains" and "survivor1" or "survivor2","ascend")
        elseif r=="ascend" and get(k,"rescues")==2 then
            if get(k,"stage")==0 then rideLift(k,p,"middle");set(k,"stage",1);boss(k,"middle")
            else tele(p,k,get(k,"stage")==2 and "entry" or "middle",1,1) end
        elseif r=="brake" and alive(b) then rideLift(k,p,"entry");tele(b,k,"entry",4,0);set(k,"stage",2) end
    elseif k=="talus" then
        local i=tonumber(r:match("^dish(%d)$"))
        if i then
            if i>get(k,"dishes")+1 then say(p,"The preceding relay still needs tuning.");return end
            set(k,"dishes",math.max(i,get(k,"dishes")))
            local lines={"Recording: Relay One reporting nominal traffic.","Recording: Relay Two reporting nominal traffic.","I can hear you! I'm below the third dish. Get to the listening post!"}
            say(p,lines[i]);CreatureObject(p):playMusicMessage("sound/vlu_frontier_relay"..i..".snd")
        elseif get(k,"dishes")==3 and get(k,"alarm")==0 then
            b=boss(k);engage(b,p)
        else say(p,"Trace the operator's live frequency first.") end
    elseif k=="endor" then
        if r=="rootdoor" then tele(p,k,"outer",1,0)
        elseif r=="larder" or r=="larder2" then free(k,r=="larder" and "survivor1" or "survivor2","climb")
        elseif r=="climb" and get(k,"rescues")==2 then tele(p,k,"arena",2,1);boss(k)
        elseif r=="log" and alive(b) and get(k,"grip")~=0 then
            tele(obj(k,"logArt"),k,"arena",-3,2,.1);local victim=getSceneObject(get(k,"grip"));if victim then CreatureObject(victim):setPosture(UPRIGHT) end
            set(k,"grip",0);CreatureObject(b):setPosture(KNOCKEDDOWN);set(k,"ground",now+6);announce(b,"The falling log breaks the Bonekeeper's grip!")
        end
    elseif k=="lok" then
        if r=="hatch" and not b then set(k,"shortcut",1);say(p,"The duct between the armory and the prison is open.")
        elseif r=="shell" and not b then boss(k);set(k,"deadline",now+55);announce(p,"Both fuses are burning. You have 55 seconds!")
        elseif r=="cross" and get(k,"shortcut")==1 then tele(p,k,"outer",1,1)
        elseif alive(b) and now<=get(k,"deadline") then
            if r=="armory" then set(k,"armorySafe",1);tele(obj(k,"armoryFuse"),k,"inner",0,1,-2)
            elseif r=="prison" then set(k,"prisonSafe",1);tele(obj(k,"prisonFuse"),k,"outer",0,1,-2);free(k,"survivor1","hatch") end
            if get(k,"armorySafe")+get(k,"prisonSafe")==2 then set(k,"ground",now+600);announce(p,"Both fuse lines are cold.") end
        end
    elseif k=="hutta" then
        if r=="pitch" then spatialChat(obj(k,"auctioneer"),"Going once! The "..colors[get(k,"record")].." warrant buys the names of every guard on this floor.")
        elseif r=="seal" and get(k,"alarm")==0 then set(k,"stealth",1);say(p,"You pocket the bidder's seal.")
        elseif r=="raid" then set(k,"alarm",1);for i=1,3 do engage(obj(k,"guard"..i),p) end
        elseif r=="vault" and (get(k,"stealth")==1 or get(k,"alarm")==1) then tele(p,k,"arena",2,0);boss(k)
        elseif alive(b) and (r=="red" or r=="gold" or r=="blue") then
            if r==({"red","gold","blue"})[get(k,"record")] then set(k,"burned",1);set(k,"feat",get(k,"alarm")==0 and get(k,"stealth")==1 and 1 or 0);announce(p,"The guards' contracts go up in smoke. You take the ledger.")
            else set(k,"alarm",1);set(k,"feat",0);announce(p,"The wrong record! The auction floor is on alert.") end
        end
    elseif k=="dathomir" and alive(b) then
        if r=="marks" then tele(p,k,"outer",1,0)
        elseif r=="ribs" then tele(b,k,"arena",-4,2);engage(b,p);set(k,"rescueWindow",now+15);announce(p,"The Marrow Mother charges the ringing bones!")
        elseif r=="quarry" and now<=get(k,"rescueWindow") then free(k,"survivor1","marks");say(p,"The quarry slips free and makes for the canyon mouth.") end
    end
end
local function recent(k,f,now,seconds)
    if now<get(k,f) then return false end
    set(k,f,now+seconds);return true
end
local function wave(k,p)
    for i=4,5 do
        local g=obj(k,"guard"..i)
        if not alive(g) then remove(k,"guard"..i);g=mobile(k,"guard"..i,"vlu_encounter_"..k.."_guard","arena",i-6,3) end
        engage(g,p)
    end
end
function F.tick(k,now)
    local b=obj(k,"boss")
    if get(k,"engaged")>0 then
        if #(SceneObject(obj(k,"entry")):getPlayersInRange(220) or {})>0 then set(k,"lastVisitor",now)
        elseif now-get(k,"lastVisitor")>600 then api.reset(k);return end
    end
    if k=="naboo" and recent(k,"ambient",now,26) then
        sound(obj(k,"entry"),"sound/vlu_frontier_bell.snd")
    elseif k=="ordmantell" and recent(k,"ambient",now,37) then
        announce(obj(k,"entry"),"Freighter to salvage control! We have three crew trapped below the bridge!")
    end
    if k=="ordmantell" and recent(k,"noise",now,8) then
        local lifted=get(k,"stage")==0
        SceneObject(obj(k,"boom")):updateDirection(lifted and .65 or 0)
        tele(obj(k,"roof"),k,"entry",lifted and 13 or 15,lifted and 7 or 2,lifted and 10 or 5);set(k,"stage",lifted and 1 or 0)
    elseif k=="naboo" and get(k,"drained")~=0 and recent(k,"noise",now,6) then
        local flooded=obj(k,get(k,"drained")==1 and "bell" or "sluice1")
        for _,p in ipairs(SceneObject(flooded):getPlayersInRange(7) or {}) do if near(p,flooded,7) then api.damage(p,flooded,.08) end end
    end
    if not alive(b) then return end
    if get(k,"ground")>0 and now>=get(k,"ground") then CreatureObject(b):setPosture(UPRIGHT);set(k,"ground",0) end
    if k=="dathomir" and get(k,"rescues")==0 and get(k,"rescueWindow")<now then
        for _,p in ipairs(SceneObject(b):getPlayersInRange(40) or {}) do
            if near(b,p,40) then
                local creature=CreatureObject(p)
                if creature:getCurrentSpeed()>creature:getWalkSpeed()+.4 then engage(b,p) end
            end
        end
    elseif k=="lok" and get(k,"deadline")>0 and now>get(k,"deadline") then
        for _,line in ipairs({{"armory","armorySafe"},{"prison","prisonSafe"}}) do
            if get(k,line[2])==0 then
                local fuse=obj(k,line[1]);announce(fuse,"The "..line[1].." fuse reaches the shell!")
                for _,p in ipairs(SceneObject(fuse):getPlayersInRange(18) or {}) do if near(p,fuse,18) then api.damage(p,b,.65) end end
                if line[1]=="prison" then remove(k,"survivor1") end
            end
        end
        set(k,"deadline",0)
    elseif k=="hutta" and get(k,"burned")==0 and recent(k,"next",now,22) then
        local target=api.bossTarget(b);if target then wave(k,target) end
    elseif k=="talus" and recent(k,"next",now,16) then
        local operator=obj(k,"operator")
        if alive(operator) then
            local side=get(k,"blackout")%2+1;set(k,"blackout",side)
            tele(obj(k,"westLight"),k,"arena",-5,2,side==1 and -2 or 2);tele(obj(k,"eastLight"),k,"arena",5,2,side==2 and -2 or 2)
            tele(b,k,"arena",side==1 and -5 or 5,2)
            announce(operator,side==1 and "West circuit down! He's at the west speaker!" or "East circuit down! The Marshal's on the east side!")
            CreatureObject(operator):setPvpStatusBitmask(ATTACKABLE);engage(b,operator)
        else announce(b,"The operator has fallen. The expedition must regroup.");api.reset(k) end
    elseif k=="endor" then
        local grip=get(k,"grip")
        if grip~=0 then
            local p=getSceneObject(grip)
            if now>=get(k,"rescueWindow") then
                if p and near(p,b,15) then api.damage(p,b,.35);CreatureObject(p):setPosture(UPRIGHT) end
                set(k,"grip",0)
            end
        elseif recent(k,"next",now,20) then
            local p=api.bossTarget(b)
            if p then tele(p,k,"arena",0,1,1);CreatureObject(p):setPosture(KNOCKEDDOWN);set(k,"grip",SceneObject(p):getObjectID());set(k,"rescueWindow",now+8);announce(b,"The Bonekeeper has a hunter in his fist. Cut the log!") end
        end
    end
end
function F.finish(k)
    if k=="talus" and not alive(obj(k,"operator")) then
        announce(obj(k,"entry"),"The operator was lost. The listening post has gone silent.")
        api.reset(k);return false
    end
    if k=="ordmantell" and get(k,"rescues")<3 then announce(obj(k,"entry"),"The wreck collapses around the missing crew.") end
    if k=="endor" and get(k,"grip")~=0 then
        local held=getSceneObject(get(k,"grip"))
        if held then CreatureObject(held):setPosture(UPRIGHT) end
        set(k,"grip",0)
    elseif k=="hutta" then remove(k,"guard4");remove(k,"guard5") end
    return true
end
function F.shielded(k)
    return (k=="ordmantell" and get(k,"ground")<=os.time()) or (k=="naboo" and get(k,"drained")~=2)
end
return F
end
