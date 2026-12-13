local R=ParkRewards
local A,S,G,W=R.action,R.say,R.get,R.set
local function leader(p)
    if CreatureObject(p):getGroupSize()<2 then return false end
    local first=CreatureObject(p):getGroupMember(0)
    return first and R.id(first)==R.id(p)
end
local function inGroup(p,other)
    return other and SceneObject(other):isPlayerCreature() and CreatureObject(p):isGroupedWith(other)
end
local function manifest(o)
    return o and SceneObject(o):getTemplateObjectPath()=="object/tangible/camp/vlu_squad_manifest.iff" and
        TangibleObject(o):getLuaStringData("vlu_squad_active")=="1"
end
local function officer(p,o)
    return manifest(o) and R.near(p,o,10) and leader(p) and TangibleObject(o):getLuaStringData("vlu_squad_owner")==R.id(p)
end
local function ownedPrize(p,key)
    local ref=G(p,"claim_"..key)
    local o=ref~="" and getSceneObject(ref)
    return o and R.held(p,o) and R.tag(o,"owner")==R.id(p) and o
end
local function round(x) return math.floor(x+.5) end
local function markRally(p,o)
    if not leader(p) or R.tag(o,"owner")~=R.id(p) then return S(p,"Only the squad leader who owns this map can set its rally point.") end
    local at=getSceneObject(CreatureObject(p):getTargetID())
    if not at or not inGroup(p,at) then at=p end
    local x,y=round(SceneObject(at):getWorldPositionX()),round(SceneObject(at):getWorldPositionY())
    local zone=SceneObject(at):getZoneName()
    R.mark(o,"grid",zone..":"..x..":"..y)
    if not R.held(p,o) and (R.role(o)=="imperial" or R.tag(o,"side")=="imperial") then
        R:display(o,"projection","object/tangible/furniture/decorative/vlu_park_grid.iff","Imperial rally projection",0,0,1.1)
    end
    S(p,string.format("Rally grid marked: %s %d, %d. Your squad can copy it at the map.",zone,x,y))
end
local function copyRally(p,o)
    if R.held(p,o) then return S(p,"Place the map in a house or unfold it at an active field base.") end
    local owner=getSceneObject(R.tag(o,"owner"))
    if not owner or not leader(owner) or (R.id(owner)~=R.id(p) and not inGroup(owner,p)) then return S(p,"This is another squad's briefing.") end
    local zone,x,y=R.tag(o,"grid"):match("^([%w_]+):(-?%d+):(-?%d+)$")
    if not zone then return S(p,"The squad leader has not marked a rally point.") end
    R.way(p,zone,tonumber(x),tonumber(y),"Squad rally");S(p,"Rally coordinates copied to your datapad.")
end
for _,side in ipairs({"imperial","rebel","deployedMap"}) do
    A(side,"Mark rally here or at selected squadmate",markRally)
    A(side,"Copy squad rally waypoint",copyRally)
end
function R:baseMenu(o,m)
    if manifest(o) then
        for i,label in ipairs({"Unfold Imperial holotable","Unpack Rebel field map","Muster evacuation detail","Recover dispatch case"}) do
            LuaObjectMenuResponse(m):addRadialMenuItem(129+i,3,label)
        end
    end
end
function R:baseSelect(o,p,n)
    if n>=130 and n<=133 and manifest(o) then
        createEvent(1,self.screenplayName,"atBase",o,self.id(p)..":"..n);return true
    end
end
function R:atBase(o,args)
    local who,n=args:match("^(%d+):(%d+)$");local p=who and getSceneObject(who)
    if not p or not officer(p,o) then return end
    n=tonumber(n)
    if n<=131 then
        local side=n==130 and "imperial" or "rebel";local prize=ownedPrize(p,side)
        if not prize then return S(p,"Bring your faction themepark map to the manifest.") end
        local path=n==130 and "furniture/all/frn_all_desk_radar_topology_screen" or "furniture/all/frn_all_desk_map_table"
        local tableObj=self:display(o,"squadMap","object/tangible/"..path..".iff",n==130 and "Imperial tactical grid" or "Alliance field map and supply crate",2,0,0)
        if tableObj then
            self.mark(tableObj,"role","deployedMap");self.mark(tableObj,"side",side);self.mark(tableObj,"owner",who);self.mark(tableObj,"grid",self.tag(prize,"grid"))
            SceneObject(tableObj):setObjectMenuComponent("ParkSiteMenu")
        end
        if n==131 then self:display(o,"mapCase","object/tangible/camp/camp_crate_s1.iff","Battered Rebel map crate",2,1,0) end
        return
    end
    if n==132 then
        local previous=self.tag(o,"extract")
        if previous~="" and getSceneObject(previous) then return S(p,"An evacuation detail has already mustered here.") end
        local members={}
        for i=0,CreatureObject(p):getGroupSize()-1 do
            local member=CreatureObject(p):getGroupMember(i)
            if member and SceneObject(member):isPlayerCreature() and self.near(member,o,30) then members[#members+1]=self.id(member) end
        end
        if #members<2 then return S(p,"Muster at least one squadmate at the manifest.") end
        local zone=SceneObject(o):getZoneName();local x=SceneObject(o):getWorldPositionX()+34;local y=SceneObject(o):getWorldPositionY()
        local beacon=self:place("extraction","camp/camp_light_s1","Evacuation landing light",zone,x,getTerrainHeight(p,x,y),y,0)
        if not beacon then return end
        self.mark(o,"extract",self.id(beacon));self.mark(beacon,"manifest",self.id(o));self.mark(beacon,"members",table.concat(members,","))
        self.mark(beacon,"leader",who);self.mark(beacon,"aboard",",")
        for _,v in ipairs(members) do
            local member=getSceneObject(v);if member then self.way(member,zone,x,y,"Field evacuation");S(member,"Muster recorded. Check in at the landing light. The officer carries the dispatch case out last.") end
        end
        createEvent(600000,self.screenplayName,"expireLanding",beacon,"")
    else
        local ref=self.tag(o,"extract");local beacon=ref~="" and getSceneObject(ref)
        if not beacon or self.tag(beacon,"leader")~=who then return S(p,"Muster an evacuation detail first.") end
        local old=self.tag(beacon,"case");if old~="" and getSceneObject(old) then return S(p,"The dispatch case has already been issued.") end
        local case=self.give(p,"object/tangible/loot/misc/briefcase_s01.iff","Sealed field dispatch case")
        if case then self.mark(case,"evac",self.id(beacon));self.mark(beacon,"case",self.id(case)) end
    end
end
function R:expireLanding(o)
    if not o then return end
    local id=self.tag(o,"case");local case=id~="" and getSceneObject(id)
    if case and self.tag(case,"evac")==self.id(o) then self.remove(case) end
    self.remove(o)
end
A("extraction","Board the evacuation transport",function(p,o)
    createEvent(1,R.screenplayName,"board",o,R.id(p))
end)
function R:board(o,who)
    local p=getSceneObject(who);local base=getSceneObject(self.tag(o,"manifest"))
    if not manifest(base) or not self.near(p,o,8) or self.tag(base,"extract")~=self.id(o) then return end
    local crew=","..self.tag(o,"members")..",";local aboard=self.tag(o,"aboard");local cmd=getSceneObject(self.tag(o,"leader"))
    if not cmd or not leader(cmd) or not crew:find(","..who..",",1,true) then return end
    if self.id(cmd)~=who then
        if not inGroup(cmd,p) then return end
        if not aboard:find(","..who..",",1,true) then self.mark(o,"aboard",aboard..who..",") end
        return S(p,"Aboard. Stay with the landing light until your officer arrives.")
    end
    local cid=self.tag(o,"case");local case=cid~="" and getSceneObject(cid)
    if not case or not self.held(p,case) then return S(p,"Recover the sealed dispatch case from your manifest.") end
    local passengers={}
    for member in crew:gmatch("%d+") do
        if member~=who then
            local other=getSceneObject(member)
            if not aboard:find(","..member..",",1,true) or not inGroup(cmd,other) or not self.near(other,o,15) then return S(p,"A mustered squadmate has yet to arrive or has left the landing zone.") end
            passengers[#passengers+1]=other
        end
    end
    for _,other in ipairs(passengers) do self:badge(other,160) end
    self:badge(p,159);self:expireLanding(o)
end
