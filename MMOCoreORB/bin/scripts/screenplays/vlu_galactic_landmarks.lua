VluGalacticLandmarks = ScreenPlay:new {screenplayName="VluGalacticLandmarks"}
registerScreenPlay("VluGalacticLandmarks", true)
local sites = dofile("scripts/screenplays/galactic_landmark_sites.lua")

-- Template, east, north, heading in degrees, height above the local surface.
local general = "static/structure/general/"
local crate = "static/structure/military/bunker_crate_style_01"
local cable = general.."allum_mine_pipes_s01"
local lamp = general.."streetlamp_small_blue_style_01_on"
local spire = "static/terrain/tatooine/rock_spire_skinny_tatooine"
local hull = general.."lucky_despot_debris_forward_hull"
local crawler = "static/vehicle/static_sandcrawler"
local chair = general.."bench_generic_style_1"
local shelter = "static/structure/corellia/corl_tent_hut_s01"
local scenery = {
    yavin4={{"static/structure/tatooine/debris_tatt_radar_dish",-26,14,35,8},
        {"static/structure/tatooine/antenna_tatt_style_2",-26,14}, {cable,-17,9,60},{cable,-10,5,62},
        {cable,-5,2,62},{general.."camp_tent_s01",1,4,180}},
    tatooine={{crawler,-33,0,90},{crawler,25,27,220},{crawler,26,-28,320},
        {crate,-3,4},{crate,3,4},{general.."poi_powerdroidleg",3,4,0,1}},
    dantooine={{spire,-10,-4,60},{spire,8,-6,130},{spire,0,12,210},
        {cable,-5,4,35,2},{cable,5,3,145,2}},
    dathomir={{"static/item/item_cage_bamboo",171,-154,50},{"tangible/loot/misc/slave_collar",116,-103,70},
        {"tangible/loot/misc/slave_collar",59,-52,115},{general.."camp_tent_s01",4,5,170}},
    corellia={{hull,-20,9,0},{general.."lucky_despot_debris_aft_hull",21,-7,10},
        {general.."lucky_despot_debris_lg_engine_s01",31,24},
        {"static/structure/corellia/corl_imprv_gate_sm_s01",0,8},{"static/structure/corellia/corl_imprv_gate_sm_s01",0,18}},
    rori={{lamp,1,2},{chair,5,4},{lamp,-47,-10},{chair,-50,-9},
        {general.."camp_tent_s01",-52,-14}},
    lok={{general.."allum_mine_pipes_s01",10,4},{general.."allum_mine_pipes_s02",-9,4},
        {"static/structure/endor/endor_catwalk",-1,19},{"static/item/item_turbine_generator",12,-8}},
    endor={{general.."transport_debris_01",11,5,35,8},{crate,15,-6,70,6},
        {crate,21,-15,115,4},{crate,30,-22,70,2},{"static/structure/endor/endor_cap",-5,4},{"static/structure/endor/endor_catwalk",-5,14}},
    naboo={{"tangible/furniture/all/meatlump_reward_rock_chair_01",1,2,120},{"static/structure/naboo/gungan_statue_s01",5,5,205}},
    talus={{shelter,-4,3},{lamp,8,-12},{lamp,-8,-12},{lamp,8,-28},{lamp,-8,-28},
        {lamp,8,-45},{lamp,-8,-45},{"static/structure/tatooine/antenna_tatt_style_1",-10,4}}
}

local function terrainObject(planet, anchor, template, x,y, heading, dz)
    local z=getTerrainHeight(anchor,x,y)
    return spawnSceneObject(planet,"object/"..template..".iff",x,z+(dz or 0),y,0,math.rad(heading or 0))
end

local function key(planet, field) return "vluGalacticLandmarks:"..planet..":"..field end
local function say(p,text) CreatureObject(p):sendSystemMessage(text) end
local function effect(o)
    if o then SceneObject(o):playEffect("clienteffect/trap_electric_01.cef","") end
end

function VluGalacticLandmarks:build(planet, s)
    local guards=planet=="tatooine" and {{-6,-48},{0,54},{54,2}} or {{-31,-24},{34,8},{16,34}}
    local anchor
    for i,pos in ipairs(guards) do
        local at=getSpawnPoint(planet,s.x+pos[1],s.y+pos[2],0,4,true)
        if not at then return false end
        local leader=i==3
        local name="vlu_landmark_"..s.key..(leader and "_chief" or "_guard")
        local mob=spawnMobile(planet,name,leader and 1200 or 600,at[1],at[2],at[3],i*90,0)
        if not mob then return false end
        anchor=mob
    end
    for _,row in ipairs(scenery[planet]) do
        if not terrainObject(planet,anchor,row[1],s.x+row[2],s.y+row[3],row[4],row[5]) then return false end
    end
    local x,y=s.x,s.y
    if planet=="rori" then x,y=x-46,y-8 end
    local control=terrainObject(planet,anchor,"tangible/terminal/terminal_command_console",x,y)
    if not control then return false end
    SceneObject(control):setCustomObjectName(s.action)
    SceneObject(control):setObjectMenuComponent("VluLandmarkMenu")
    if planet=="tatooine" then
        local p=spawnMobile(planet,"protocol_droid_3po_silver",600,x+4,getTerrainHeight(anchor,x+4,y),y,270,0)
        if not p then return false end
        SceneObject(p):setCustomObjectName("Lot Seventeen's Previous Owner")
    elseif planet=="dantooine" then
        createEvent(5000,self.screenplayName,"harp",control,"")
    elseif planet=="lok" then
        createEvent(18000,self.screenplayName,"warnSteam",control,"")
    end
    return true
end

function VluGalacticLandmarks:start()
    for planet,s in pairs(sites) do
        if isZoneEnabled(planet) then
            if self:build(planet,s) then
                print("Vlu galactic landmark ready on "..planet)
            else
                printLuaError("Failed to initialize galactic landmark on "..planet)
            end
        end
    end
end

local function outdoorPlayers(o,range)
    local result={}
    for _,p in ipairs(SceneObject(o):getPlayersInRange(range) or {}) do
        if SceneObject(p):getParentID()==0 then table.insert(result,p) end
    end
    return result
end

local bell="sound/vlu_keeper_bell.snd"
function VluGalacticLandmarks:harp(o)
    if not o then return end
    for _,p in ipairs(outdoorPlayers(o,48)) do
        local c=CreatureObject(p)
        if SceneObject(o):isInRangeWithObject(p,10) and (c:isDancing() or c:isPlayingMusic()) then
            c:playMusicMessage("sound/vlu_harp_chords.snd")
            say(p,"A second harmony answers your performance from the tallest spire.")
        else
            c:playMusicMessage("sound/vlu_harp_breeze.snd")
        end
    end
    createEvent(30000,self.screenplayName,"harp",o,"")
end

local function temporaryProp(planet,p,path,x,y,duration)
    local o=terrainObject(planet,p,path,x,y)
    if o then createEvent(duration,"VluGalacticLandmarks","removeProp",o,"") end
end
function VluGalacticLandmarks:removeProp(o)
    if o then SceneObject(o):destroyObjectFromWorld() end
end

function VluGalacticLandmarks:warnSteam(o)
    if not o then return end
    local players=outdoorPlayers(o,60)
    if players[1] then
        local s=sites.lok
        temporaryProp("lok",players[1],"static/particle/pt_light_streetlamp_red",s.x,s.y+5,5000)
        for _,p in ipairs(players) do say(p,"The warning lamp turns red. Move away from the control wheel!") end
    end
    createEvent(5000,self.screenplayName,"ventSteam",o,"")
end
function VluGalacticLandmarks:ventSteam(o)
    if not o then return end
    local nearby=outdoorPlayers(o,60)
    if nearby[1] then
        temporaryProp("lok",nearby[1],"static/particle/pt_steam_rise_2x2",sites.lok.x,sites.lok.y+2,4000)
    end
    for _,p in ipairs(outdoorPlayers(o,9)) do
        local c=CreatureObject(p)
        local health=c:getHAM(0)
        if health>1 then c:inflictDamage(p,0,math.max(1,math.floor(health*0.15)),0) end
    end
    createEvent(18000,self.screenplayName,"warnSteam",o,"")
end

VluLandmarkMenu={}
function VluLandmarkMenu:fillObjectMenuResponse(o,menu,p)
    local s=sites[SceneObject(o):getZoneName()]
    if s then LuaObjectMenuResponse(menu):addRadialMenuItem(20,3,s.action) end
end
function VluLandmarkMenu:handleObjectMenuSelect(o,p,n)
    if n~=20 or not o or not p or not SceneObject(p):isPlayerCreature()
        or SceneObject(p):getParentID()~=0 or not SceneObject(p):isInRangeWithObject(o,8) then return 0 end
    local planet=SceneObject(o):getZoneName()
    local s=sites[planet]
    if not s then return 0 end
    say(p,s.message)
    if planet=="rori" or planet=="yavin4" then
        local cooldown=key(planet,"next")
        if readData(cooldown)>os.time() then return 0 end
        if planet=="rori" then
            CreatureObject(p):playMusicMessage(bell)
            temporaryProp(planet,p,"static/particle/pt_light_streetlamp_gold",s.x,s.y,6000)
            writeData(cooldown,os.time()+6)
        else
            CreatureObject(p):playMusicMessage("sound/vlu_relay_burst.snd")
            effect(o)
            local at=getSpawnPoint(planet,s.x-16,s.y-10,0,3,true)
            if at then
                local d=spawnMobile(planet,"vlu_landmark_last_light_array_guard",-1,at[1],at[2],at[3],80,0)
                if d then
                    writeData(cooldown,os.time()+300)
                    createEvent(240000,"VluGalacticLandmarks","removeProp",d,"")
                end
            end
        end
    end
    return 0
end
