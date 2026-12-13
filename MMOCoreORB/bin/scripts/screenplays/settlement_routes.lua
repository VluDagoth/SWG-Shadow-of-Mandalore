VluSettlementRoutes = ScreenPlay:new {screenplayName = "VluSettlementRoutes"}
local Q = VluSettlementRoutes
local ns = Q.screenplayName
registerScreenPlay(ns, true)

local wood, lava = "kashyyyk", "mustafar"
local residents = {
    {wood,"chewbacca",-704,-158,100}, {wood,"vryyyr",-707,-160,-35},
    {wood,"ortha",-711,-128,70}, {wood,"ikvizi",-639,-128,-60},
    {wood,"ovarra",-747,-105,45}, {wood,"shaey",-1372,1270,-15},
    {wood,"chief",-1420,1416,45}, {wood,"servant",733,2161,40}, {wood,"lorn",767,2185,-50},
    {wood,"lift1",1209.7,3849.1,25,16.9}, {wood,"lift2",1380.8,3994.1,-40,61.4},
    {wood,"lift3",1205.2,3862.9,-45,101.8}, {wood,"lift4",1674.1,3964.4,115,119.2},
    {lava,"jo",-2493,1634,80,230.2}
}
-- Each sector accepts its own report in any order. Identity is saved by key.
local sectors = {
    {"mining_field","Mensix Mining Field",-2248,1517,"A worn zero scratched into the tripod still lines up with the chimney."},
    {"crystal_flats","Crystal Flats",-4378,3230,"A hairline in the lens splits the image. The second sight gives a clean bearing."},
    {"smoking_forest","Smoking Forest",-3148,698,"You wipe the ash from the glass until two scorched trunks come into focus."},
    {"volcano","Central Volcano",-912,923,"Bubbles in the spirit level settle between tremors. You take the reading."},
    {"burning_plains","Burning Plains",655,-132,"A copper shim under the eastern foot is all that keeps this marker level."},
    {"berkens_flow","Berken's Flow",-2604,21,"You line up the old smuggler's pad across the flow and note how far the bank has slipped."},
    {"nesting_grounds","Tulrus Nesting Grounds",-1637,2767,"Hoofprints circle the marker. Its plumb bob is still swinging."}
}
local clues = {
    {"manifest",wood,550,466,"Slavers' brass-bound manifest","Compare the torn cargo sheets","tangible/loot/tool/datapad_broken"},
    {"bowl",wood,-1452,1508,"Wroshyr sap bowl","Take a crust of black sap","tangible/loot/misc/basket_expensive_s01"},
    {"seam",wood,751,2176,"Red drill core","Lift the red crystal free","tangible/loot/misc/force_crystal"}
}
local locations, zones = {}, {}
for _,r in ipairs(residents) do zones[r[2]]=r[1]; locations[r[2]]={r[1],r[2],r[3],r[4]} end
for _,r in ipairs(clues) do zones[r[1]]=r[2]; locations[r[1]]={r[2],r[5],r[3],r[4]} end
local sites = dofile("scripts/screenplays/settlement_field_sites.lua")
local sectorByName, markerSector = {}, {}
for _,r in ipairs(sectors) do
    zones[r[1]]=lava
    locations[r[1]]={lava,r[2],r[3],r[4]}
    sectorByName[r[1]]=r
end
for _,m in ipairs(sites.markers) do
    markerSector[m[1]]=m[2]
    zones[m[1]]=lava
    locations[m[1]]={lava,m[3],m[4],m[5]}
end
locations.hunt={wood,"Ortha's feeding grounds",-890,-405}
for key, title in pairs({jo="Surveyor Jo Kelsev",chief="Chief Kerritamba",ovarra="Elder Ovarra",ikvizi="Ikvizi",
    servant="The silent droid",lorn="Treun Lorn",ortha="Ortha Ledox"}) do locations[key][2]=title end
local surveyItem="object/tangible/loot/misc/force_crystal.iff"
local carving="object/tangible/furniture/ep3_rewards/wookiee_totem_runner.iff"
local function get(p,key) return readScreenPlayData(p,ns,key) or "" end
local function put(p,key,val) writeScreenPlayData(p,ns,key,tostring(val)) end
local function number(p,key) return tonumber(get(p,key)) or 0 end
local function tell(p,words) CreatureObject(p):sendSystemMessage(words) end
local function point(p,quest,key)
    local ghost=PlayerObject(CreatureObject(p):getPlayerObject())
    local old=number(p,quest.."Waypoint")
    local id=0
    if key then
        local r=locations[key]
        id=ghost:addWaypoint(r[1],r[2],"Field notes",r[3],r[4],WAYPOINTGREEN,true,true,0,1) or 0
        if id==0 then tell(p,string.format("%s: %s (%d, %d).",r[2],r[1],r[3],r[4])) end
    end
    if old~=0 and old~=id then ghost:removeWaypoint(old,true) end
    put(p,quest.."Waypoint",string.format("%d",id))
end
local function bind(key,o) writeData(ns..":"..key,SceneObject(o):getObjectID()) end
local function role(p,o)
    if not p or not o or not SceneObject(p):isPlayerCreature() or not SceneObject(p):isInRangeWithObject3d(o,12)
        or SceneObject(p):getParentID()~=SceneObject(o):getParentID() then return end
    local zone=SceneObject(p):getZoneName()
    if zone~=SceneObject(o):getZoneName() then return end
    local id=SceneObject(o):getObjectID()
    for key,z in pairs(zones) do if z==zone and readData(ns..":"..key)==id then return key end end
end
local function prop(z,path,x,y,h,heading)
    return assert(spawnSceneObject(z,"object/"..path..".iff",x,h,y,0,math.rad(heading or 0)),path)
end
local function actor(z,name,x,y,h,angle,respawn)
    return assert(spawnMobile(z,name,respawn or -1,x,h,y,angle or 0,0),name)
end

function Q:start()
    for _,zone in ipairs({wood,lava}) do
        if isZoneEnabled(zone) then self:populate(zone) end
    end
end

function Q:populate(zone)
    local anchor
    local function ground(x,y)
        if anchor then return getTerrainHeight(anchor,x,y) end
        return assert(getSpawnPoint(zone,x,y,0,1,true))[2]
    end
    for _,r in ipairs(residents) do
        if r[1]==zone then
            local npc=actor(zone,"vlu_settlement_"..r[2],r[3],r[4],r[6] or ground(r[3],r[4]),r[5])
            anchor=anchor or npc
            bind(r[2],npc)
        end
    end
    local function scenery(path,x,y,heading)
        return prop(zone,path,x,y,ground(x,y),heading)
    end
    local function clue(key,path,x,y,title)
        local o=scenery(path,x,y)
        SceneObject(o):setCustomObjectName(title)
        SceneObject(o):setObjectMenuComponent("VluSettlementClueMenu")
        bind(key,o)
    end
    local function wild(name,x,y,angle)
        actor(zone,"vlu_wild_"..name,x,y,ground(x,y),angle,180)
    end
    for _,r in ipairs(clues) do if r[2]==zone then clue(r[1],r[7],r[3],r[4],r[5]) end end
    if zone==wood then
        local x,y=-5918,170
        bind("fortressPort",prop(zone,"building/tatooine/shuttleport_tatooine",x,y,ground(x,y),90))
        scenery("building/military/military_outpost_guard_house_imperial",-5858,176,160)
        scenery("building/military/mun_all_military_tower_impl_guard_s01",-5845,209,-30)
        scenery("static/structure/military/bunker_crate_style_01",-5867,191,85)
        scenery("static/structure/tatooine/antenna_tatt_style_1",-5840,187)
        wild("stormtrooper",-5867,178,190)
        wild("stormtrooper_squad_leader",-5860,187,225)
        wild("stormtrooper_sniper",-5836,213,30)
        scenery("static/item/item_cage_bamboo",-636,-132,20)
        scenery("static/structure/military/bunker_crate_style_01",552,470,50)
        scenery("tangible/loot/misc/slave_collar",548,468)
        scenery("tangible/furniture/all/frn_bench_generic",-1423,1418,20)
        scenery("tangible/loot/misc/worklight",738,2163)
        for i=1,8 do
            local angle=2*math.pi*i/8
            wild("varactyl",-890+24*math.cos(angle),-405+24*math.sin(angle),i*45)
        end
        for _,r in ipairs(sites.forest) do wild(r[1],r[2],r[3],r[4]) end
        wild("ep3_trando_slaver",567,483,30)
        wild("ep3_trando_slavemaster_01",575,492,-90)
        wild("webweaver",-1476,1488,180)
        wild("webweaver_stalker",805,2202,20)
        wild("ep3_rryatt_lost_rodian_frantic_01",-2240,1102,70)
        wild("ep3_etyyy_chiss_poacher_hunter",66,-2950,130)
    else
        for _,m in ipairs(sites.markers) do
            local path="tangible/quest/"..m[1]
            clue(m[1],path,m[4],m[5],m[3])
        end
        for _,r in ipairs(sites.residents) do
            local npc=actor(zone,"vlu_settlement_"..r[1],r[3],r[4],ground(r[3],r[4]),r[6],r[2])
            self:setMoodString(npc,r[7])
        end
        -- Place a native shuttle pad within range of each authored travel point.
        -- Mensix has an elevated deck. The cargo and steam fittings are at 230.2 m;
        -- surface height can be almost a hundred metres below the passenger landing.
        bind("mensixTerminal",prop(zone,"tangible/terminal/terminal_travel",-2486,1632,230.2,-90))
        bind("mensixCollector",prop(zone,"tangible/travel/ticket_collector/ticket_collector",-2479,1628,230.2,130))
        bind("mensixShuttle",prop(zone,"creature/npc/theme_park/player_shuttle",-2471,1619,230.2,110))
        bind("banditPort",prop(zone,"building/tatooine/shuttleport_tatooine",5036,-2366,ground(5036,-2366),90))
        scenery("static/structure/general/camp_tent_s01",5011,-2402,85)
        scenery("static/structure/tatooine/antenna_tatt_style_1",5002,-2386,35)
        scenery("tangible/loot/misc/worklight",5017,-2394)
        actor(zone,"vlu_settlement_treasure_hunter_merc",4995,-2414,ground(4995,-2414),55,180)
        actor(zone,"vlu_settlement_treasure_hunter_protector",4988,-2396,ground(4988,-2396),115,180)
        scenery("static/structure/military/bunker_crate_style_01",5018,-2388)
        scenery("tangible/furniture/all/frn_all_toolchest_med_s01",5015,-2391,90)
        wild("tulrus",-1661,2754,130)
        wild("lava_flea_smoldering",-3125,682,30)
        wild("mustafarian_phantom_bandit",4960,-2430,65)
        wild("mustafarian_salvage_bandit_leader",4954,-2435,-60)
        wild("xandank_onyx_plated",-4337,3260,40)
    end
end

local function nextMarker(p,sector)
    for _,m in ipairs(sites.markers) do
        if m[2]==sector and number(p,"mark_"..m[1])==0 then return m[1] end
    end
end
local function completedSectors(p)
    local n=0
    for _,r in ipairs(sectors) do n=n+number(p,"survey_"..r[1]) end
    return n
end
local paths={evidence={"manifest","ovarra","ikvizi"}, roots={"bowl","servant","seam","lorn","chief"}}

function Q:opening(p,key)
    if key=="jo" then
        if number(p,"crystal")==1 then return "done" end
        if completedSectors(p)==#sectors then return "crystal" end
        if sectorByName[get(p,"sector")] then return number(p,"reading")==1 and "report" or "working" end
        return completedSectors(p)>0 and "mission_one_opt_a" or "first_screen"
    elseif key=="ortha" then
        local n=number(p,"hunt")
        if n==9 then return "quest_complete" end
        if n>0 then return "quest_in_progress" end
        if number(p,"paidHunt")>0 then return "restart_repeat" end
    elseif key=="ikvizi" then
        return ({[1]="waiting",[2]="waiting",[3]="release",[4]="done"})[number(p,"evidence")] or "first_screen"
    elseif key=="ovarra" and number(p,"evidence")==2 then return "evidence"
    elseif key=="chief" then
        local n=number(p,"roots")
        return n==6 and "done" or n==5 and "return" or n>0 and "waiting" or "first_screen"
    elseif key=="servant" and number(p,"roots")==2 then return "sample"
    elseif key=="lorn" and number(p,"roots")==4 then return "heart" end
    return "first_screen"
end

local function keepsake(p,path,name)
    local inv=SceneObject(p):getSlottedObject("inventory")
    if not inv or SceneObject(inv):isContainerFullRecursive() then return false end
    local item=giveItem(inv,path,-1)
    if not item then return false end
    SceneObject(item):setCustomObjectName(name)
    return true
end

function Q:survey(p,screen)
    local sector=get(p,"sector")
    local selected=screen:match("^accept_(.+)$")
    if selected and sectorByName[selected] then
        if sectorByName[sector] then return self:opening(p,"jo") end
        if number(p,"survey_"..selected)>0 then return "marked" end
        put(p,"sector",selected); put(p,"reading",0); point(p,"survey",nextMarker(p,selected))
    elseif screen=="bearing" and sectorByName[sector] then point(p,"survey",nextMarker(p,sector))
    elseif screen=="pay" then
        if not sectorByName[sector] or number(p,"reading")~=1 or number(p,"survey_"..sector)>0 then return self:opening(p,"jo") end
        put(p,"survey_"..sector,1); put(p,"sector",""); put(p,"reading",0)
        CreatureObject(p):addBankCredits(5000,true)
        point(p,"survey",nil)
    elseif screen=="award" then
        if self:opening(p,"jo")~="crystal" then return self:opening(p,"jo") end
        if not keepsake(p,surveyItem,"Tanray Heart Crystal") then return "full" end
        put(p,"crystal",1)
    end
    return screen
end

function Q:onHuntKill(p,target)
    local n=number(p,"hunt")
    if n<1 or n>=9 then return 1 end
    if not target or not SceneObject(target):isAiAgent() or AiAgent(target):isPet() or SceneObject(p):getZoneName()~=wood
        or SceneObject(target):getZoneName()~=wood or not SceneObject(p):isInRangeWithObject(target,128) then return 0 end
    local name=AiAgent(target):getCreatureTemplateName()
    if name~="vlu_wild_varactyl" and name~="vlu_wild_varactyl_tracker" then return 0 end
    put(p,"hunt",n+1)
    tell(p,string.format("Varactyl plumes collected: %d of 8.",n))
    if n==8 then point(p,"plumes","ortha"); return 1 end
    return 0
end

function Q:hunt(p,screen)
    local n=number(p,"hunt")
    if screen=="accept_quest" or screen=="restart_quest" then
        if n~=0 then return self:opening(p,"ortha") end
        createObserver(KILLEDCREATURE,ns,"onHuntKill",p,1)
        put(p,"hunt",1); point(p,"plumes","hunt")
    elseif screen=="claim_plumes" then
        if n~=9 then return self:opening(p,"ortha") end
        put(p,"hunt",0); put(p,"paidHunt",1)
        CreatureObject(p):addBankCredits(2000,true); point(p,"plumes",nil)
    end
    return screen
end

local actions={
    ikvizi={take={"evidence",0,1},finish={"evidence",3,4}},
    ovarra={sign={"evidence",2,3}}, chief={take={"roots",0,1},finish={"roots",5,6}},
    servant={read={"roots",2,3}}, lorn={unwire={"roots",4,5}}
}
function Q:answer(p,o,screen)
    local key=role(p,o)
    if not key then return nil end
    if key=="jo" then return self:survey(p,screen) end
    if key=="ortha" then return self:hunt(p,screen) end
    local level=screen:match("^ride([1-4])$")
    if level and key:match("^lift[1-4]$") and key~="lift"..level then
        local guide=getSceneObject(readData(ns..":lift"..level))
        if not guide then return "first_screen" end
        local x,z,y=SceneObject(guide):getPositionX(),SceneObject(guide):getPositionZ(),SceneObject(guide):getPositionY()
        SceneObject(p):teleport(x,z+0.1,y,0)
        return screen
    end
    local action=actions[key] and actions[key][screen]
    if action then
        local quest,from,to=action[1],action[2],action[3]
        if number(p,quest)~=from then return self:opening(p,key) end
        if key=="chief" and screen=="finish" and not keepsake(p,carving,"Kerritamba Runner's Totem") then return "full" end
        put(p,quest,to)
        if key=="ikvizi" and screen=="finish" then CreatureObject(p):addBankCredits(7500,true) end
        point(p,quest,paths[quest][to])
    elseif screen=="remind" then
        local quest=key=="ikvizi" and "evidence" or "roots"
        point(p,quest,paths[quest][number(p,quest)])
    end
    return screen
end

VluSettlementDialogue=conv_handler:new{}
function VluSettlementDialogue:getInitialScreen(p,o,template)
    local key=role(p,o)
    if key then return LuaConversationTemplate(template):getScreen(Q:opening(p,key)) end
end
function VluSettlementDialogue:runScreenHandlers(template,p,o,option,screen)
    if not screen then return nil end
    local nextID=Q:answer(p,o,LuaConversationScreen(screen):getScreenID())
    if nextID then return LuaConversationTemplate(template):getScreen(nextID) end
end

local clueLabels={}
for _,r in ipairs(clues) do clueLabels[r[1]]=r[6] end
VluSettlementClueMenu={}
function VluSettlementClueMenu:fillObjectMenuResponse(o,menu,p)
    local key=role(p,o)
    local label=key and (clueLabels[key] or (markerSector[key] and "Take a survey bearing"))
    if label then LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,label) end
end
function VluSettlementClueMenu:handleObjectMenuSelect(o,p,selection)
    if selection~=20 then return 0 end
    local key=role(p,o)
    if not key then return 0 end
    if markerSector[key] then
        local sector=markerSector[key]
        if get(p,"sector")==sector and number(p,"mark_"..key)==0 then
            put(p,"mark_"..key,1)
            local nextKey=nextMarker(p,sector)
            if not nextKey then put(p,"reading",1) end
            point(p,"survey",nextKey or "jo")
            tell(p,locations[key][2]..". "..sectorByName[sector][5])
        else tell(p,"A Mensix survey brass. Jo keeps the register at the mining facility.") end
    elseif key=="manifest" and number(p,"evidence")==1 then
        put(p,"evidence",2); point(p,"evidence","ovarra"); tell(p,"The entries on the torn sheets match. Both bear the slaver's mark.")
    elseif key=="bowl" and number(p,"roots")==1 then
        put(p,"roots",2); point(p,"roots","servant"); tell(p,"The shaving thrums in your hand. The same note is coming from the cavern lanterns.")
    elseif key=="seam" and number(p,"roots")==3 then
        put(p,"roots",4); point(p,"roots","lorn"); tell(p,"The crystal comes free with a smell of burnt resin. A man is waiting beside the drill.")
    end
    return 0
end
