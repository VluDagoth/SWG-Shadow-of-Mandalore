LothalFieldQuests = ScreenPlay:new {screenplayName = "LothalFieldQuests"}
local Q = LothalFieldQuests
local zone = "lothal"
local ns = Q.screenplayName
registerScreenPlay(ns, true)

local quests = {
    shift = {title="The Fourth Lunch Pail", giver="tavi", reward="object/weapon/ranged/carbine/fourth_shift_riveter.iff"},
    rain = {title="Six Seconds of Rain", giver="ves", reward="object/tangible/loot/tool/rainline_survey_glass.iff"}
}
local roles = {tavi="shift", oren="shift", pail="shift", tin="shift",
    ves="rain", west="rain", east="rain", kip="rain"}
local places = {
    tavi={"Fourth Shift Canteen",-1550,-3020}, pail={"Lantern Spur loading apron",-1670,-2840},
    oren={"Lantern Spur brake shed",-1694,-2818}, ves={"Rainline Listening Post",-885,-2840},
    west={"Split-Vane west dish",-735,-2550}, east={"Split-Vane east coil",-711,-2550},
    kip={"Downed freight pilot",-691,-2512}
}
local function bind(role,o)
    writeData(ns..":"..role,SceneObject(o):getObjectID())
end
local function roleOf(o)
    if not o or SceneObject(o):getZoneName()~=zone then return end
    local id=SceneObject(o):getObjectID()
    for role in pairs(roles) do if readData(ns..":"..role)==id then return role end end
end
local function near(p,o)
    return p and o and SceneObject(p):isPlayerCreature() and SceneObject(p):getZoneName()==zone
        and SceneObject(p):getParentID()==0 and SceneObject(o):getParentID()==0
        and SceneObject(p):isInRangeWithObject(o,12)
end
local function stage(p,key) return tonumber(readScreenPlayData(p,ns,key)) or 0 end
local function say(p,words) CreatureObject(p):sendSystemMessage(words) end
local function waypoint(p,key,role)
    local ghost=CreatureObject(p):getPlayerObject()
    if not ghost then return end
    local old=tonumber(readScreenPlayData(p,ns,key.."Waypoint"))
    local wp=0
    if role then
        local site=places[role]
        wp=PlayerObject(ghost):addWaypoint(zone,site[1],quests[key].title,site[2],site[3],WAYPOINTGREEN,true,true,0,0)
        if not wp or wp==0 then
            say(p,site[1].." on Lothal: "..site[2]..", "..site[3]..".")
            return
        end
    end
    if old and old~=0 and old~=wp then PlayerObject(ghost):removeWaypoint(old,true) end
    writeScreenPlayData(p,ns,key.."Waypoint",string.format("%d",wp))
end
local function advance(p,key,n,role)
    writeScreenPlayData(p,ns,key,tostring(n))
    waypoint(p,key,role)
end

function Q:start()
    if not isZoneEnabled(zone) then return end
    local first=places.tavi
    local ground=assert(getSpawnPoint(zone,first[2],first[3],0,1,true),"No ground at Fourth Shift Canteen")
    local anchor=assert(spawnMobile(zone,"lothal_field_tavi",-1,ground[1],ground[2],ground[3],110,0))
    bind("tavi",anchor)
    local function prop(path,x,y,heading)
        return assert(spawnSceneObject(zone,"object/"..path..".iff",x,getTerrainHeight(anchor,x,y),y,0,math.rad(heading or 0)),path)
    end
    local function worker(role,heading)
        local site=places[role]
        local npc=assert(spawnMobile(zone,"lothal_field_"..role,-1,site[2],getTerrainHeight(anchor,site[2],site[3]),site[3],heading,0))
        bind(role,npc)
    end
    local function clue(role,path,x,y,name)
        local o=prop(path,x,y)
        SceneObject(o):setCustomObjectName(name)
        SceneObject(o):setObjectMenuComponent("LothalFieldClueMenu")
        bind(role,o)
    end
    worker("oren",-60)
    worker("ves",90)
    worker("kip",180)
    local tent="static/structure/general/camp_tent_s01"
    local bench="tangible/furniture/all/frn_bench_generic"
    local crate="static/structure/military/bunker_crate_style_01"
    local lamp="tangible/loot/misc/worklight"
    prop(tent,-1556,-3026,20); prop(bench,-1553,-3020,90); prop(lamp,-1547,-3018)
    prop(crate,-1676,-2842,90); prop(crate,-1676,-2846,90); prop(lamp,-1672,-2837)
    prop(tent,-1700,-2824,60); prop("tangible/furniture/all/frn_all_toolchest_med_s01",-1697,-2818)
    clue("pail","tangible/loot/misc/basket_expensive_s01",-1670,-2840,"Lunch pail with three dents")
    clue("tin","tangible/furniture/decorative/basket_closed",-1667,-2841,"Lunch basket with a blue ribbon")
    prop(tent,-891,-2846); prop(bench,-888,-2840); prop(lamp,-882,-2838)
    prop("static/structure/tatooine/antenna_tatt_style_1",-742,-2557)
    prop("static/structure/tatooine/antenna_tatt_style_2",-704,-2557)
    clue("west","tangible/furniture/decorative/radio",-735,-2550,"West weather dish")
    clue("east","tangible/furniture/decorative/radio",-711,-2550,"East receiver coil")
    prop(crate,-695,-2515); prop("tangible/loot/tool/datapad_broken",-689,-2512)
end

function Q:opening(p,o)
    local role=roleOf(o)
    if not role or not near(p,o) then return "away" end
    local n=stage(p,roles[role])
    if role=="oren" then return n==4 and "oren_choice" or "oren_idle" end
    if role=="kip" then return n==4 and "kip_choice" or "kip_idle" end
    if role=="tavi" then
        return ({[0]="tavi_offer",[5]="tavi_signed",[6]="tavi_record",[7]="tavi_done_signed",[8]="tavi_done_record"})[n] or "tavi_search"
    end
    if role=="ves" then
        return ({[0]="ves_offer",[5]="ves_private",[6]="ves_open",[7]="ves_done_private",[8]="ves_done_open"})[n] or "ves_search"
    end
    return "away"
end

local actions={
    tavi_accept={"tavi",0,1,"pail"}, ves_accept={"ves",0,1,"west"},
    oren_sign={"oren",4,5,"tavi"}, oren_record={"oren",4,6,"tavi"},
    kip_private={"kip",4,5,"ves"}, kip_open={"kip",4,6,"ves"}
}
function Q:answer(p,o,screen)
    local role=roleOf(o)
    if not role or not near(p,o) then return "away" end
    local key=roles[role]
    local n=stage(p,key)
    local action=actions[screen]
    if action then
        if role~=action[1] or n~=action[2] then return self:opening(p,o) end
        advance(p,key,action[3],action[4])
        if n==0 then say(p,"Quest accepted: "..quests[key].title) end
    elseif screen=="tavi_claim" or screen=="ves_claim" then
        if role~=quests[key].giver or screen~=role.."_claim" or (n~=5 and n~=6) then return self:opening(p,o) end
        local inv=SceneObject(p):getSlottedObject("inventory")
        if not inv or SceneObject(inv):isContainerFullRecursive() then return "full" end
        if not giveItem(inv,quests[key].reward,-1) then return "retry" end
        advance(p,key,n+2,nil)
        say(p,"Quest complete: "..quests[key].title)
    elseif screen=="tavi_rumor" or screen=="ves_rumor" then
        if role~=quests[key].giver or screen~=role.."_rumor" or n<7 then return self:opening(p,o) end
        local other=key=="shift" and "rain" or "shift"
        if stage(p,other)==0 then waypoint(p,other,quests[other].giver) end
    elseif screen=="tavi_search" then
        waypoint(p,key,n==4 and "oren" or "pail")
    elseif screen=="ves_search" then
        waypoint(p,key,n==4 and "kip" or (n==2 and "east" or "west"))
    end
    return screen
end

LothalFieldDialogue=conv_handler:new{}
function LothalFieldDialogue:getInitialScreen(p,o,template)
    return LuaConversationTemplate(template):getScreen(Q:opening(p,o))
end
function LothalFieldDialogue:runScreenHandlers(template,p,o,option,screen)
    if not screen then return nil end
    return LuaConversationTemplate(template):getScreen(Q:answer(p,o,LuaConversationScreen(screen):getScreenID()))
end

local labels={pail="Feel under the lid",tin="Open the lunch tin",west="Listen to the west dish",east="Listen to the east coil"}
LothalFieldClueMenu={}
function LothalFieldClueMenu:fillObjectMenuResponse(o,menu,p)
    local label=labels[roleOf(o)]
    if label and near(p,o) then LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,label) end
end
function LothalFieldClueMenu:handleObjectMenuSelect(o,p,selection)
    local role=roleOf(o)
    if selection~=20 or not labels[role] or not near(p,o) then return 0 end
    local key=roles[role]
    local n=stage(p,key)
    if role=="tin" then
        say(p,"Onion skins and a little wooden bantha. Someone has carved a child's name on its foot.")
    elseif role=="pail" and n==1 then
        say(p,"A brake pin holds a note under the lid. 'Tavi. Come to the shed beyond the buffers. Knock three times. O.'")
        advance(p,key,4,"oren")
    elseif key=="rain" and n>=1 and n<=3 then
        local west=role=="west"
        if (west and n==2) or (not west and n==3) then
            say(p,"You already have this bearing. Try the other receiver.")
        elseif n==1 then
            say(p,west and "A click, a breath, a click. The west dish points northeast." or "A voice under the static. The east coil points almost due north.")
            advance(p,key,west and 2 or 3,west and "east" or "west")
        else
            say(p,"The bearings cross at the scattered freight crates. Someone out there is tapping a microphone.")
            advance(p,key,4,"kip")
        end
    else
        say(p,key=="shift" and "The pail bears the Noll family mark." or "Through the static comes a pair of soft clicks.")
    end
    return 0
end

LothalSurveyGlassMenu={}
function LothalSurveyGlassMenu:fillObjectMenuResponse(o,menu,p)
    if o and p and SceneObject(o):isASubChildOf(p) then LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,"Sight the terrain ahead") end
end
function LothalSurveyGlassMenu:handleObjectMenuSelect(o,p,selection)
    if selection~=20 or not o or not p or not SceneObject(o):isASubChildOf(p) then return 0 end
    if SceneObject(p):getParentID()~=0 then say(p,"Take the glass outdoors for a ground sighting.");return 0 end
    local x,y=SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY()
    local bearing=math.rad(SceneObject(p):getDirectionAngle())
    local ground=getTerrainHeight(p,x,y)
    local changes={}
    for _,d in ipairs({50,100,150}) do
        local h=getTerrainHeight(p,x+d*math.sin(bearing),y+d*math.cos(bearing))
        changes[#changes+1]=string.format("%d m: %+.0f m",d,h-ground)
    end
    say(p,"Terrain rise (+) or fall (-) ahead: "..table.concat(changes,", ")..".")
    return 0
end
