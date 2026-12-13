local sites=dofile("scripts/screenplays/events/vlu_homeward_sites.lua")
local H=ScreenPlay:new {screenplayName="VluHomeward"}
VluHomeward=H
registerScreenPlay("VluHomeward",true)
local season="LifeDayHomeward2026"
local close=1798761600 -- 2027-01-01 00:00 UTC
local function active() return os.time()>=1796083200 and os.time()<close end
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function key(k) return season..":"..k end
local function val(p,k) return tonumber(readScreenPlayData(p,season,k)) or 0 end
local function mark(p,k,v) writeScreenPlayData(p,season,k,tostring(v or 1)) end
local function tell(p,s) CreatureObject(p):sendSystemMessage(s) end
local function obj(k) return getSceneObject(readData(key(k))) end
local function bind(p,k)
    writeData(key(k),SceneObject(p):getObjectID())
    writeStringSharedMemory(key("role"..id(p)),k)
end
local function role(p) return readStringSharedMemory(key("role"..id(p))) end
local function erase(k)
    local p=obj(k)
    if p then deleteStringSharedMemory(key("role"..id(p)));SceneObject(p):destroyObjectFromWorld() end
    deleteData(key(k))
end
local function near(p,q,r)
    return p and q and SceneObject(p):isPlayerCreature() and SceneObject(p):getZoneName()==SceneObject(q):getZoneName()
        and SceneObject(p):getParentID()==SceneObject(q):getParentID() and SceneObject(p):isInRangeWithObject(q,r)
end
local function gift(p,path,name,flag)
    if val(p,flag)>0 then return true end
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv or SceneObject(inv):isContainerFullRecursive() then tell(p,"Make room and speak to us again for your gift.");return false end
    local item=giveItem(inv,path,-1)
    if not item then tell(p,"Your gift is still waiting. Please try again.");return false end
    if name then SceneObject(item):setCustomObjectName(name) end
    mark(p,flag)
    return true
end
local orb="object/tangible/loot/quest/lifeday_orb.iff"
local invitation="object/tangible/loot/quest/vlu_homeward_invitation.iff"
local rescues={"glass","family","apprentice","pilot"}
local guests={glass={"sister","Varra the Glassworker"},family={"child","Ralla and her Family"},apprentice={"apprentice","Kel the Bell Keeper"},pilot={"courier","Orro the Pilot"}}
local function bowcasterGift(p)
    if val(p,"assembly")>0 then return end
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv or SceneObject(inv):isContainerFullRecursive() then tell(p,"Make room for your bowcaster assembly and return.");return end
    local bag=SceneObject1(inv)
    local before={}
    for i=0,bag:getContainerObjectsSize()-1 do before[id(bag:getContainerObject(i))]=true end
    createLoot(inv,"vlu_homeward_bowcaster_gift",85,true)
    for i=0,bag:getContainerObjectsSize()-1 do
        local item=bag:getContainerObject(i)
        if not before[id(item)] and SceneObject(item):getTemplateObjectPath()=="object/tangible/component/weapon/projectile_feed_mechanism.iff" then
            SceneObject(item):setCustomObjectName("Chainbreaker's Bowcaster Feed Assembly")
            mark(p,"assembly")
            return
        end
    end
    tell(p,"Your bowcaster assembly is still waiting. Speak to us again.")
end
local function prizes(p)
    local n=0
    for _,k in ipairs(rescues) do n=n+val(p,"saved"..k) end
    if n>0 then gift(p,orb,"Homecoming Lantern","lantern") end
    if n==4 then
        local ghost=CreatureObject(p):getPlayerObject()
        if ghost and not PlayerObject(ghost):hasBadge(154) then PlayerObject(ghost):awardBadge(154) end
    end
    if val(p,"savedpilot")==1 then
        bowcasterGift(p)
        gift(p,"object/tangible/loot/misc/slave_collar.iff","Chainbreaker's Broken Collar Trophy","collar")
    end
end
local function rescue(p,k)
    if val(p,"saved"..k)==0 then
        mark(p,"saved"..k);setQuestStatus(key("returned"..k),"1")
        tell(p,guests[k][2].." has passage to Kachirho. There is one less empty place by the fire.")
    end
    prizes(p)
end
local function waypoint(p,site)
    local ghost=CreatureObject(p):getPlayerObject();if not ghost then return end
    local old=val(p,"route")
    local wp=PlayerObject(ghost):addWaypoint(site.zone,site.title,"Life Day passenger manifest",site.x,site.y,WAYPOINTORANGE,true,true,0,1)
    if wp and wp~=0 then mark(p,"route",wp);if old~=0 then PlayerObject(ghost):removeWaypoint(old,true) end end
end
local function figure(site,row,anchor)
    local k,model,name,dx,dy,heading=(table.unpack or unpack)(row)
    if obj(k) then return obj(k) end
    local x,y=site.x+dx,site.y+dy
    local point=not anchor and getSpawnPoint(site.zone,x,y,0,1,true)
    if not anchor and (not point or not point[2]) then return end
    local z=anchor and getTerrainHeight(anchor,x,y) or point[2]
    local p
    if model:find("/",1,true) then
        p=spawnSceneObject(site.zone,model,x,z,y,0,heading)
        if p then SceneObject(p):setObjectMenuComponent("VluHomewardFieldMenu") end
    else p=spawnMobile(site.zone,"vlu_homeward_"..model,-1,x,z,y,heading,0) end
    if p then SceneObject(p):setCustomObjectName(name);bind(p,k) end
    return p
end
function H:start()
    if readData(key("clock"))==0 then writeData(key("clock"),1);self:tick() end
end
function H:tick()
    if not active() then
        for _,s in ipairs(sites) do for _,row in ipairs(s.rows) do erase(row[1]) end end
        for i,k in ipairs(rescues) do erase("guest"..k);erase("seat"..i) end
        for _,k in ipairs({"raider","matriarch","gaoler","captain","canopyLight","bellsmith","parent"}) do erase(k) end
        deleteData(key("clock"));return
    end
    for _,site in ipairs(sites) do
        if isZoneEnabled(site.zone) then
            local anchor=figure(site,site.rows[1])
            if anchor then for i=2,#site.rows do figure(site,site.rows[i],anchor) end end
        end
    end
    local elder=obj("elder")
    if elder and readData(key("announced"))==0 then
        writeData(key("announced"),1);print("Vlu Life Day homecoming feast ready on Kashyyyk.")
    end
    if elder then
        for i,k in ipairs(rescues) do
            figure(sites[2],{"seat"..i,"object/tangible/camp/camp_chair_s1.iff","Family Place at the Feast",i*2-3,6,180},elder)
            if getQuestStatus(key("returned"..k))=="1" then
                if k=="family" then figure(sites[2],{"parent","sister","Ralla's Mother",0,9,180},elder) end
                figure(sites[2],{"guest"..k,guests[k][1],guests[k][2],i*2-3,8,180},elder)
                if k=="glass" then figure(sites[2],{"canopyLight",orb,"Varra's First Canopy Lantern",3,2,0},elder) end
                if k=="apprentice" then figure(sites[2],{"bellsmith","smith","Vhett, Keeper of the Old Debt",8,9,180},elder) end
            end
        end
        local hour=math.floor(os.time()/3600)
        if hour%6==0 and tonumber(getQuestStatus(key("feastHour")))~=hour then
            setQuestStatus(key("feastHour"),tostring(hour))
            spatialChat(obj("guestapprentice") or elder,"Let the silver chime ring for those who found their way home.")
            if obj("guestglass") then spatialChat(obj("guestglass"),"One lantern for every name. Look up, friends.") end
            for i=1,(tonumber(getQuestStatus(key("dedications"))) or 0) do
                local name=getQuestStatus(key("name"..i))
                if name and name~="" then spatialChat(elder,"A lantern burns for "..name..".") end
                setQuestStatus(key("name"..i),"")
            end
            setQuestStatus(key("dedications"),"0")
        end
    end
    createEvent(60000,self.screenplayName,"tick",nil,"")
end
local function fight(p,anchor,k)
    local boss=obj(k)
    if boss and not CreatureObject(boss):isDead() then tell(p,"The fight is already under way.");return end
    local point=getSpawnPoint(SceneObject(anchor):getZoneName(),SceneObject(anchor):getWorldPositionX(),SceneObject(anchor):getWorldPositionY(),12,28,false)
    if not point or #point~=3 then tell(p,"The approach is blocked. Try again when it clears.");return end
    boss=spawnMobile(SceneObject(anchor):getZoneName(),"vlu_homeward_"..k,-1,point[1],point[2],point[3],0,0)
    if not boss then tell(p,"The trail has gone quiet. Try again.");return end
    bind(boss,k);createObserver(OBJECTDESTRUCTION,H.screenplayName,"defeat",boss)
    tell(p,"The enemy is within sight.")
end
function H:defeat(boss,killer)
    if not boss or not active() then return 1 end
    local k=role(boss)
    if not k or obj(k)~=boss then return 1 end
    deleteData(key(k));deleteStringSharedMemory(key("role"..id(boss)))
    local participants={}
    local function party(p)
        if not p then return end
        if not SceneObject(p):isCreatureObject() then return end
        if not SceneObject(p):isPlayerCreature() then p=CreatureObject(p):getOwner() end
        if not near(p,boss,100) then return end
        participants[id(p)]=p
        for n=0,CreatureObject(p):getGroupSize()-1 do
            local member=CreatureObject(p):getGroupMember(n)
            if near(member,boss,100) then participants[id(member)]=member end
        end
    end
    party(killer)
    for _,p in ipairs(CreatureObject(boss):getDamageDealerList() or {}) do party(p) end
    for _,p in ipairs(CreatureObject(boss):getHealingThreatList() or {}) do party(p) end
    if k=="captain" then
        for _,p in ipairs(SceneObject(boss):getPlayersInRange(100) or {}) do
            if val(p,"barge")==readData(key("voyage")) then party(p) end
        end
        deleteData(key("departure"));deleteData(key("pens"));deleteData(key("cutWinch"))
    end
    for _,p in pairs(participants) do createEvent(1,H.screenplayName,"victory",p,k) end
    return 1
end
function H:victory(p,k)
    if not p or not active() then return end
    if k=="captain" then rescue(p,"pilot") else mark(p,k);tell(p,"The way is clear. Speak to the stranded traveler.") end
end
local directions={
    courier="Four passengers never made it to Kachirho. The manifest still has their names. Take any route you like.",
    elder="I laid places for Varra, Ralla, Kel and Orro. Bring them home. The bell rings at 00:00, 06:00, 12:00 and 18:00 galaxy time (UTC).",
    glass="My lanterns survived. My axle did not. See where the oil leads, then bargain with the Jawas or take our axle back from the thief.",
    family="We heard the knocks! A tracker might find the service hatch. A crafter could warm its seals. Otherwise keep Frostjaw away while we dig out.",
    armorer="A Wookiee carried me off a battlefield. I kept his clan bell safe. My apprentice took it to polish it and never returned. Look east of the forge.",
    apprentice="My gaoler wears our colors. He has broken his oath. Get me clear, then tell Vhett I still have the bell.",
    pilot="The port pen holds our families. Someone must also cut the mooring winch before the barge pulls away. When the captain comes down, hold the gangway.",
    bearer="My city has sent me with gifts for yours. Choose a keepsake for your home.",
}
local routes={{"Caravan passenger","route3"},{"Buried transport","route4"},{"Missing apprentice","route5"},{"Captive pilot","route6"},{"Kachirho feast","route2"},{"Collect earned keepsakes","prizes"},{"Invite a gift-bearer to my city","invite"}}
local choices={
    courier=routes,elder=routes,glass={{"Help the glassworker board","glass"}},
    oil={{"Follow the spilled lantern oil","oil"}},trader={{"Offer to carry the Jawa's lanterns for an axle","trade"}},
    axle={{"Recover the stolen axle","raid"}},pod={{"Knock on the hull","knock"}},
    hatch={{"Track the second hatch","track"},{"Stand watch against Frostjaw","wampa"}},
    heater={{"Rig a heater from the spare parts","repair"}},family={{"Bring the family to safety","family"}},
    armorer={{"Give the armorer your word","promise"},{"Bring Kel and the bell home","returnBell"}},
    apprentice={{"Challenge the splinter gaoler","gaoler"},{"Free the apprentice","free"}},
    pen={{"Open the captive pen","pens"}},winch={{"Cut power to the winch","cutWinch"}},
    gangway={{"Hold the gangway","hold"}},pilot={{"Board the slaver barge","hold"},{"Collect earned keepsakes","prizes"}},
    table={{"Prepare a dish for the feast","cook"},{"Lead the procession","music"},{"Dedicate a lantern to a nearby player","dedicate"},{"Collect earned keepsakes","prizes"}},
    bell={{"Listen for the clan bell","listen"}},bearer={{"Accept a Life Day orb","cityOrb"},{"Accept a Wookiee robe","cityRobe"}},
}
local function options(k)
    if k and k:sub(1,6)=="bearer" then return choices.bearer end
    return choices[k]
end
function H:menu(p,args)
    local who=getSceneObject(tonumber(args))
    if not active() or not near(p,who,12) then return end
    local k=role(who)
    if not k then return end
    if k=="bellsmith" or k=="parent" then spatialChat(who,k=="parent" and "Hear that bell, Ralla? This is the sound of home." or "When my clan owed a life, this family answered. Tonight I keep their fire.");return end
    if k:sub(1,5)=="guest" then
        if val(p,"saved"..k:sub(6))>0 then spatialChat(who,"I remember your face. You brought me home.") else spatialChat(who,"Someone kept a place for me. Stay for the bell.") end
        return
    end
    local entries=options(k)
    if not entries then return end
    local labels={};for _,row in ipairs(entries) do labels[#labels+1]={row[1],0} end
    LuaSuiManager():sendListBox(who,p,SceneObject(who):getDisplayedName(),directions[k] or (k:sub(1,6)=="bearer" and directions.bearer) or "The Long Way Home",2,"Leave","","Choose",self.screenplayName,"selected",12,labels)
end
function H:selected(p,box,event,arg)
    if not box or not p or tonumber(event)~=0 then return end
    local who=LuaSuiBox(box):getUsingObject()
    local idx=tonumber(arg);if not who or not idx or idx~=math.floor(idx) then return end
    local rows=options(role(who))
    if rows and rows[idx+1] then createEvent(1,H.screenplayName,"act",p,id(who)..":"..rows[idx+1][2]) end
end
local function barge(p,a)
    if obj("captain")==nil and os.time()>=readData(key("departure")) then
        writeData(key("voyage"),math.max(os.time(),readData(key("voyage"))+1))
        writeData(key("departure"),os.time()+180);deleteData(key("pens"));deleteData(key("cutWinch"))
    end
    mark(p,"barge",readData(key("voyage")))
    if a=="pens" or a=="cutWinch" then writeData(key(a),1) end
    if readData(key("pens"))==1 and readData(key("cutWinch"))==1 then fight(p,obj("pilot"),"captain")
    else tell(p,"The barge sails in "..math.max(0,readData(key("departure"))-os.time()).." seconds. Open the port pen and cut the winch. Both jobs count toward the rescue.") end
end
function H:act(p,args)
    local oid,a=args:match("^(%d+):(%w+)$")
    local who=oid and getSceneObject(tonumber(oid))
    if not active() or not near(p,who,12) then return end
    local k=role(who);local allowed=false
    for _,entry in ipairs(options(k) or {}) do if entry[2]==a then allowed=true end end
    if not allowed then return end
    if a:sub(1,5)=="route" then waypoint(p,sites[tonumber(a:sub(6))]);return end
    if a=="prizes" then prizes(p)
    elseif a=="invite" then
        local inv=SceneObject(p):getSlottedObject("inventory")
        if inv and not getContainerObjectByTemplate(inv,invitation,true) and not SceneObject(inv):isContainerFullRecursive() then giveItem(inv,invitation,-1) end
        tell(p,"A mayor can use the invitation in a registered city hall to host a gift-bearer for an hour.")
    elseif a=="oil" then mark(p,"oil");tell(p,"Amber drops lead to Tikka's crawler. A second trail leads to the stripped axle.")
    elseif a=="trade" then
        if val(p,"oil")==0 then tell(p,"Find the owner of the spilled oil first.") else mark(p,"axle");tell(p,"Tikka loads his lanterns onto the sled and trades you a spare axle. Return to Varra.") end
    elseif a=="raid" then fight(p,who,"raider")
    elseif a=="glass" then
        if val(p,"axle")+val(p,"raider")>0 then rescue(p,k) else tell(p,directions.glass) end
    elseif a=="knock" then
        local count=math.min(3,val(p,"knocks")+1);mark(p,"knocks",count)
        tell(p,count<3 and "A faint knock answers from under the ice." or directions.family)
    elseif a=="track" or a=="repair" or a=="wampa" then
        if val(p,"knocks")<3 then tell(p,"Listen at the transport hull first.")
        elseif a=="wampa" then fight(p,who,"matriarch")
        elseif (a=="track" and CreatureObject(p):hasSkill("outdoors_ranger_novice")) or (a=="repair" and CreatureObject(p):hasSkill("crafting_artisan_novice")) then
            mark(p,"thaw");tell(p,"The hatch comes free. Call the family out.")
        else tell(p,"A Ranger can track the hatch and an Artisan can thaw it. Anyone can stand watch.") end
    elseif a=="family" then
        if val(p,"thaw")+val(p,"matriarch")>0 then rescue(p,k) else tell(p,directions.family) end
    elseif a=="promise" then mark(p,"promise");tell(p,directions.armorer)
    elseif a=="gaoler" then fight(p,who,"gaoler")
    elseif a=="free" then
        if val(p,"gaoler")>0 then mark(p,"freed");tell(p,"Kel wraps the chime and slips free. Return to the armorer.") else tell(p,directions.apprentice) end
    elseif a=="returnBell" then
        if val(p,"freed")+val(p,"promise")==2 then rescue(p,"apprentice") else tell(p,directions.armorer) end
    elseif a=="pens" or a=="cutWinch" or a=="hold" then barge(p,a)
    elseif a=="cook" then
        if CreatureObject(p):hasSkill("crafting_chef_novice") then spatialChat(obj("elder"),CreatureObject(p):getFirstName().." sets down a hot pot of spiced root stew.");mark(p,"dish")
        else tell(p,"A trained Chef can prepare the stew. Everyone is welcome at the table.") end
    elseif a=="music" then
        if CreatureObject(p):isDancing() or CreatureObject(p):isPlayingMusic() then
            local fire=obj("fire"); if not fire then return end
            for i,k in ipairs(rescues) do
                local guest=obj("guest"..k)
                if guest then
                    local npc=AiAgent(guest);npc:stopWaiting();npc:setWait(0)
                    npc:setNextPosition(SceneObject(fire):getWorldPositionX()+i-2,SceneObject(fire):getWorldPositionZ(),SceneObject(fire):getWorldPositionY()+2,0);npc:executeBehavior()
                end
            end
            spatialChat(obj("elder"),"Follow "..CreatureObject(p):getFirstName().." to the fire. Let the procession begin!");mark(p,"perform")
        else tell(p,"Start a dance or play an instrument here first.") end
    elseif a=="dedicate" then
        local target=getSceneObject(CreatureObject(p):getTargetID())
        if not target or target==p or not near(target,who,20) then tell(p,"Target another guest beside the feast table.");return end
        local hour=math.floor(os.time()/21600)+1
        if val(p,"dedication")==hour then tell(p,"Your lantern is already lit for this ceremony.");return end
        local n=(tonumber(getQuestStatus(key("dedications"))) or 0)
        if n>=64 then tell(p,"The lantern rack is full for this ceremony.");return end
        setQuestStatus(key("name"..(n+1)),CreatureObject(target):getFirstName());setQuestStatus(key("dedications"),tostring(n+1));mark(p,"dedication",hour)
        tell(p,"Your guest's name will be read at the next bell.")
    elseif a=="listen" then tell(p,"The silver chime rings at midnight, six, noon and eighteen hundred UTC. Leave a dedication at the feast table.")
    elseif a=="cityOrb" then gift(p,orb,"City Hall Life Day Orb","cityPresent")
    elseif a=="cityRobe" then
        if CreatureObject(p):getSpecies()==4 then gift(p,"object/tangible/wearables/wookiee/wke_lifeday_robe.iff",nil,"cityPresent")
        else tell(p,"This robe is cut for a Wookiee. Choose an orb for your home.") end
    end
end
VluHomewardFieldMenu={}
function VluHomewardFieldMenu:fillObjectMenuResponse(o,m,p)
    if active() and options(role(o)) then LuaObjectMenuResponse(m):addRadialMenuItem(20,3,"Examine closely") end
end
function VluHomewardFieldMenu:handleObjectMenuSelect(o,p,n)
    if n==20 then H:menu(p,id(o)) end
    return 0
end
VluHomewardConversation=conv_handler:new {}
function VluHomewardConversation:runScreenHandlers(t,p,npc,sel,screen)
    if screen and LuaConversationScreen(screen):getScreenID()=="talk" then createEvent(1,H.screenplayName,"menu",p,id(npc)) end
    return screen
end
VluHomewardInvitationMenu={}
function VluHomewardInvitationMenu:fillObjectMenuResponse(o,m,p)
    if active() then LuaObjectMenuResponse(m):addRadialMenuItem(20,3,"Host a city Life Day visit") end
end
function VluHomewardInvitationMenu:handleObjectMenuSelect(o,p,n)
    if n~=20 or not active() or not p or not o or not SceneObject(o):isASubChildOf(p) then return 0 end
    local player=SceneObject1(p);local cell=player:getParent()
    local hall=cell and SceneObject(cell):getParent()
    if not hall then tell(p,"Invite the gift-bearer from inside your city hall.");return 0 end
    local city=getCityRegionAt(player:getZoneName(),SceneObject(hall):getWorldPositionX(),SceneObject(hall):getWorldPositionY())
    if not city or CityRegion(city):getRegisteredHallForMayor(player:getObjectID())~=hall then tell(p,"Only the mayor of this registered city may host here.");return 0 end
    local k="bearer"..id(hall)
    if obj(k) then tell(p,"The gift-bearer is already visiting.");return 0 end
    local guest=spawnMobile(player:getZoneName(),"vlu_homeward_elder",-1,player:getPositionX(),player:getPositionZ(),player:getPositionY(),0,player:getParentID())
    if guest then
        bind(guest,k);SceneObject(guest):setCustomObjectName("Life Day Gift-Bearer")
        createEvent(math.min(3600,close-os.time())*1000,H.screenplayName,"depart",guest,k)
        spatialChat(guest,"Let the doors stand open. There are gifts for the people of this city.")
    end
    return 0
end
function H:depart(guest,k) if guest and obj(k)==guest then erase(k) end end
