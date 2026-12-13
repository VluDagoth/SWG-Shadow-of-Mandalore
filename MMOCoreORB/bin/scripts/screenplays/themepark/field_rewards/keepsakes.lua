local R=ParkRewards
local A,S,G,W=R.action,R.say,R.get,R.set
local function keeper(p,o) return R.tag(o,"owner")==R.id(p) end
function R:clanVisit(p,name)
    if name=="sabine_wren" then
        W(p,"metSabine",1)
        S(p,"Sabine traces her maker's mark. “Look along the wall west of me, then follow my paint northeast and east.”")
    end
    local verses={kais={144,"brazier",2},diax={144,"brazier",3},vurlene={145,"stones",2},vhaunda={145,"stones",3}}
    local v=verses[name]
    if v and self.has(p,v[1]) and G(p,v[2]..v[3])=="" then W(p,v[2]..v[3],1);S(p,({vurlene="Vurlene teaches Ash, Mountain, River.",vhaunda="Vhaunda teaches Mountain, River, Ash."})[name] or "You learn another shadow scene for the ember brazier.") end
end
local function concert(p)
    local now=os.time()
    if (tonumber(G(p,"nextEncore")) or 0)>now then return end
    W(p,"nextEncore",now+9)
    for _,listener in ipairs(SceneObject(p):getPlayersInRange(24) or {}) do
        if R.near(p,listener,24) then CreatureObject(listener):playMusicMessage("sound/vlu_palace_encore.snd") end
    end
end
A("musician","Learn the palace trio's encore",function(p)
    if not R.has(p,105) or not CreatureObject(p):hasSkill("social_entertainer_novice") then return S(p,"Sela teaches performers who have earned the palace's trust.") end
    local g=CreatureObject(p):getPlayerObject()
    if not g then return end
    if not PlayerObject(g):hasAbility("startMusic+palaceencore") then PlayerObject(g):addAbility("startMusic+palaceencore") end
    S(p,"Sela taps out the Palace Encore. Equip an instrument and use /startMusic palaceencore, or lead the arrangement with /startBand palaceencore.")
end)
A("musicbox","Wind the palace music box",function(p,o)
    if R.held(p,o) then return S(p,"Set the box down in your house or cantina before winding it.") end
    concert(p)
end)
-- The keepsake owns the saved layout. Its projected children are disposable.
local layoutIndex="ParkRewards:houseLayouts"
local function inRoom(o)
    local cell=SceneObject(o):getParent()
    local building=cell and SceneObject(cell):getParent()
    return building and SceneObject(building):isBuildingObject()
end
function R:loadHouseDisplays()
    local rows=getQuestVectorMap(layoutIndex) or createQuestVectorMap(layoutIndex)
    if not rows then return end
    local index=LuaQuestVectorMap(rows)
    for i=index:getMapSize()-1,0,-1 do
        local entry=index:getMapKeyAtIndex(i)
        local id,key=entry:match("^(%d+):(%w+)$")
        local o=id and getSceneObject(id)
        if o and inRoom(o) then createEvent(1000,self.screenplayName,"restoreDisplay",o,key)
        elseif not o then index:deleteMapRow(entry) end
    end
end
function R:restoreDisplay(o,key)
    if not o or not inRoom(o) then return end
    local path,label,x,y,z,vertical=self.tag(o,"layout_"..key):match("^([^|]+)|([^|]+)|([^|]+)|([^|]+)|([^|]+)|([01])$")
    if not path then return end
    local obj=self:display(o,key,path,label,tonumber(x),tonumber(y),tonumber(z),vertical=="1")
    local piece=key:match("^piece([123])$")
    if obj and piece then self.mark(obj,"role","stone"..piece);SceneObject(obj):setObjectMenuComponent("ParkSiteMenu") end
end
function R:display(o,key,path,label,dx,dy,dz,vertical)
    local previous=self.tag(o,key)
    local old=previous~="" and getSceneObject(previous)
    if old and self.tag(old,"displayParent")==self.id(o) then self.remove(old) end
    local zone=SceneObject(o):getZoneName()
    local cell=SceneObject(o):getParentID()
    local x,y,z=SceneObject(o):getPositionX(),SceneObject(o):getPositionY(),SceneObject(o):getPositionZ()
    local obj
    if vertical then obj=spawnSceneObject(zone,path,x+dx,z+dz,y+dy,cell,.70710678,.70710678,0,0)
    else obj=spawnSceneObject(zone,path,x+dx,z+dz,y+dy,cell,0) end
    if obj then
        self.lock(obj);SceneObject(obj):setCustomObjectName(label)
        self.mark(obj,"displayParent",self.id(o));self.mark(o,key,self.id(obj))
        self.mark(obj,"key",key)
        if SceneObject(o):getTemplateObjectPath():match("^object/tangible/park_rewards/") and inRoom(o) then
            local rows=getQuestVectorMap(layoutIndex)
            if rows then
                local entry=self.id(o)..":"..key
                local index=LuaQuestVectorMap(rows)
                self.mark(o,"layout_"..key,table.concat({path,label,dx,dy,dz,vertical and 1 or 0},"|"))
                if not index:hasMapRow(entry) then index:addMapRow(entry,"1") end
            end
        end
        self.mark(obj,"origin",string.format("%.2f/%.2f/%.2f",x,y,z))
        createEvent(15000,self.screenplayName,"watchDisplay",obj,"")
    end
    return obj
end
function R:watchDisplay(obj)
    if not obj then return end
    local o=getSceneObject(self.tag(obj,"displayParent"))
    if not o or not self.near(o,obj,5) or self.tag(obj,"origin")~=string.format("%.2f/%.2f/%.2f",SceneObject(o):getPositionX(),SceneObject(o):getPositionY(),SceneObject(o):getPositionZ()) then
        local key=self.tag(obj,"key")
        local restore=o and self.tag(o,key)==self.id(obj) and self.tag(o,"layout_"..key)~=""
        self.remove(obj)
        if restore then self:restoreDisplay(o,key) end
        return
    end
    createEvent(15000,self.screenplayName,"watchDisplay",obj,"")
end
local function placed(p,o)
    if R.held(p,o) or SceneObject(o):getParentID()==0 then S(p,"Place the keepsake in a room first.");return false end
    return true
end
local function paint(o,i)
    local m=R.murals[i]
    R:display(o,"backboard","object/tangible/furniture/decorative/vlu_park_mural"..i..".iff",m[1].." • Sabine Wren",0,.35,1.15,true)
end
for i,m in ipairs(R.murals) do
    A("stand","Mount the "..m[1].." design",function(p,o)
        if not keeper(p,o) or not placed(p,o) then return end
        if G(p,"mural"..i)=="" then return S(p,"Find and sight along this mural on Lothal first.") end
        R.mark(o,"design",i);paint(o,i)
    end)
end
A("stand","Frame the helmet on this stand",function(p,o)
    if not keeper(p,o) or not placed(p,o) then return end
    -- The displayed helmet is the owner's actual house decoration.
    local helmet=getSceneObject(CreatureObject(p):getTargetID())
    if not helmet or not R.near(o,helmet,2) or not SceneObject(helmet):getTemplateObjectPath():find("helmet") then
        return S(p,"Set your helmet on the rack using house placement, select it, then frame it from the stand.")
    end
    R.mark(o,"helmet",R.id(helmet))
    local design=tonumber(R.tag(o,"design"))
    if design then paint(o,design) end
    S(p,"Sabine's mark frames "..SceneObject(helmet):getDisplayedName()..".")
end)
local shadows={
 {"The initiate at the gate","night_sister","A lone witch lifts her staff at the gate."},
 {"The huntress at dusk","night_sister_ranger","A huntress crouches over the track of a rancor."},
 {"The mother's vigil","night_sister_elder","The elder raises a ward over the sleeping clan."},
}
for i,row in ipairs(shadows) do
    A("brazier","Light the embers: "..row[1],function(p,o)
        if not keeper(p,o) or not placed(p,o) then return end
        if i>1 and G(p,"brazier"..i)=="" then return S(p,i==2 and "Ask Kais for this scene." or "Ask Diax for this scene.") end
        R:display(o,"shadow","object/tangible/furniture/decorative/vlu_park_shadow"..i..".iff",row[3],0,.7,1.3,true)
        R:display(o,"embers","object/tangible/camp/campfire_logs_smoldering.iff","Glowing embers",0,0,.1);S(p,row[3])
    end)
end
local verses={
 "Before there were paths, the river drew a line through the night. Our mothers followed it home.",
 "When the mountain burned, one girl carried its ember into the snow. In spring she brought the fire back.",
 "The wind asked the stone its name. For a hundred winters the stone listened, and the wind became its song.",
}
A("stones","Arrange the three story stones",function(p,o)
    if not keeper(p,o) or not placed(p,o) then return end
    for i,name in ipairs({"River","Ash","Mountain"}) do
        local stone=R:display(o,"piece"..i,"object/tangible/loot/misc/artifact_rare_s01.iff",name.." story stone",(i-2)*.65,0,.1)
        if stone then R.mark(stone,"role","stone"..i);SceneObject(stone):setObjectMenuComponent("ParkSiteMenu") end
    end
    S(p,"Touch River, Ash, Mountain for the first verse. Vurlene and Vhaunda know other orders.")
end)
for i=1,3 do
    A("stone"..i,"Touch the story stone",function(p,o)
        local parent=getSceneObject(R.tag(o,"displayParent"))
        if not parent or not R.near(p,parent,9) then return end
        local k="notes"..R.id(parent);local notes=G(p,k)..i
        if #notes<3 then W(p,k,notes);return end
        W(p,k,"")
        local verse=({["123"]=1,["231"]=2,["312"]=3})[notes]
        if verse and (verse==1 or G(p,"stones"..verse)~="") then
            for _,listener in ipairs(SceneObject(o):getPlayersInRange(10) or {}) do
                if R.near(listener,o,10) then CreatureObject(listener):playMusicMessage("sound/vlu_park_"..({"river","ash","mountain"})[verse]..".snd");S(listener,verses[verse]) end
            end
        else S(p,"The order fades without forming a story.") end
    end)
end

local beasts={boar_wolf="boar-wolf",gurreck="gurreck",bordok_herd_master="bordok herd master"}
local function bannerFor(p)
    local ref=G(p,"huntBanner");local o=ref~="" and getSceneObject(ref)
    if o and R.tag(o,"role")=="huntBanner" then return o end
end
A("standard","Plant the standard and muster a hunt",function(p,o)
    if not keeper(p,o) or not R.held(p,o) then return end
    if SceneObject(p):getZoneName()~="endor" or CreatureObject(p):getGroupSize()<2 or SceneObject(p):getParentID()~=0 then
        return S(p,"Take the standard outdoors on Endor with a hunting party.")
    end
    if bannerFor(p) then return S(p,"Your standard already stands in the field.") end
    if not CreatureObject(p):isInCamp() then return S(p,"Plant the standard beside your party’s Scout or Ranger camp on Endor.") end
    local party={}
    for i=0,CreatureObject(p):getGroupSize()-1 do
        local other=CreatureObject(p):getGroupMember(i)
        if other and SceneObject(other):isPlayerCreature() and R.near(p,other,30) and not bannerFor(other) then party[#party+1]=other end
    end
    if #party<2 then return S(p,"Gather at least two hunters at camp.") end
    local x,y=SceneObject(p):getWorldPositionX()+2,SceneObject(p):getWorldPositionY()
    local banner=R:place("huntBanner","event_perk/banner_generic_s01","Terak's planted hunt standard","endor",x,getTerrainHeight(p,x,y),y,0)
    if not banner then return end
    R.mark(banner,"owner",R.id(p));R.mark(banner,"prize",R.id(o));R.mark(banner,"until",os.time()+3600)
    R:display(banner,"campStool","object/tangible/camp/camp_stool_short.iff","Hideworker's stool",1,0,0)
    for _,hunter in ipairs(party) do
        W(hunter,"huntBanner",R.id(banner))
        dropObserver(KILLEDCREATURE,R.screenplayName,"hunted",hunter)
        createObserver(KILLEDCREATURE,R.screenplayName,"hunted",hunter)
        R.way(hunter,"endor",x,y,"Terak's hunting camp")
        S(hunter,"Return together with a boar-wolf, gurreck or bordok herd master's trophy to carve the standard.")
    end
    createEvent(3600000,R.screenplayName,"expireHunt",banner,"")
end)
function R:expireHunt(o) if o and self.tag(o,"role")=="huntBanner" then self.remove(o) end end
function R:hunted(p,victim)
    local banner=bannerFor(p)
    if not banner then return 1 end
    if not victim or SceneObject(victim):isPlayerCreature() or SceneObject(p):getZoneName()~="endor" then return 0 end
    local species=SceneObject(victim):getObjectName()
    if not beasts[species] or AiAgent(victim):isPet() then return 0 end
    local witness=false
    for i=0,CreatureObject(p):getGroupSize()-1 do
        local other=CreatureObject(p):getGroupMember(i)
        if other and SceneObject(other):isPlayerCreature() and R.id(other)~=R.id(p) and G(other,"huntBanner")==R.id(banner) and R.near(p,other,64) then witness=true end
    end
    if not witness then return 0 end
    local prize=getSceneObject(R.tag(banner,"prize"))
    if not prize or R.tag(prize,"carving_"..species)~="" then return 0 end
    local old=G(p,"trophy");local previous=old~="" and getSceneObject(old)
    if previous and R.tag(previous,"camp")==R.id(banner) then return 0 end
    local item=R.give(p,"object/tangible/loot/misc/loot_skull_bol.iff",beasts[species].." hunt trophy")
    if item then R.mark(item,"quarry",species);R.mark(item,"camp",R.id(banner));W(p,"trophy",R.id(item)) end
    return 0
end
local function carvings(o)
    local list={}
    for _,key in ipairs({"boar_wolf","gurreck","bordok_herd_master"}) do
        if R.tag(o,"carving_"..key)~="" then list[#list+1]=beasts[key] end
    end
    return table.concat(list,", ")
end
A("huntBanner","Cut a trophy carving into the pole",function(p,o)
    local ref=G(p,"trophy");local item=ref~="" and getSceneObject(ref)
    local prize=getSceneObject(R.tag(o,"prize"))
    if not prize or not item or not R.held(p,item) or R.tag(item,"camp")~=R.id(o) then return S(p,"Bring a trophy from this camp's group hunt.") end
    local beast=R.tag(item,"quarry")
    if not beasts[beast] then return end
    R.mark(prize,"carving_"..beast,R.id(p));R.remove(item);W(p,"trophy","")
    local title="Terak's Hunt Standard — "..carvings(prize)
    local i=({boar_wolf=1,gurreck=2,bordok_herd_master=3})[beast]
    R:display(o,"cut"..i,"object/tangible/furniture/decorative/vlu_park_cut"..i..".iff",beasts[beast].." carving",.12,0,.45*i,true)
    SceneObject(o):setCustomObjectName(title);SceneObject(prize):setCustomObjectName(title);S(p,"You cut the beast's likeness below the bindings.")
end)
A("huntBanner","Strike the hunting camp",function(p,o) if keeper(p,o) then R:expireHunt(o) end end)
A("standard","Read the hunt carvings",function(p,o)
    if not R.held(p,o) then
        for i,b in ipairs({"boar_wolf","gurreck","bordok_herd_master"}) do
            if R.tag(o,"carving_"..b)~="" then R:display(o,"cut"..i,"object/tangible/furniture/decorative/vlu_park_cut"..i..".iff",beasts[b].." carving",.12,0,.45*i,true) end
        end
    end
    local list=carvings(o);S(p,list=="" and "The pole is still smooth." or "Cut into the grain: "..list..".")
end)
