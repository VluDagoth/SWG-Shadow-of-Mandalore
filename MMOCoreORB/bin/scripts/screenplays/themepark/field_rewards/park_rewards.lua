ParkRewards=ScreenPlay:new{screenplayName="ParkRewards", actions={}}
registerScreenPlay("ParkRewards",true)
local R=ParkRewards
local dir="scripts/screenplays/themepark/field_rewards/"
R.sites=dofile(dir.."sites.lua")
local prefix="ParkRewards:"
R.givers={
 nym={108,"transponder"},bib_fortuna={105,"musicbox"},palpatine={106,"imperial"},
 luke_skywalker={107,"rebel"},sabine_wren={253,"stand"},lady_valarian={146,"briefcase"},
 gethzerion={144,"brazier"},zideera={145,"stones"},king_terak={143,"standard"},
}
function R.id(o) return string.format("%d",SceneObject(o):getObjectID()) end
function R.get(p,k) return readScreenPlayData(p,"ParkRewards",k) or "" end
function R.set(p,k,v) writeScreenPlayData(p,"ParkRewards",k,tostring(v)) end
function R.tag(o,k) return TangibleObject(o):getLuaStringData("park_"..k) end
function R.mark(o,k,v) TangibleObject(o):setLuaStringData("park_"..k,tostring(v)) end
function R.say(p,s) CreatureObject(p):sendSystemMessage(s) end
function R.has(p,n)
    local g=CreatureObject(p):getPlayerObject()
    return g and PlayerObject(g):hasBadge(n)
end
function R:badge(p,n)
    local g=CreatureObject(p):getPlayerObject()
    if g and not PlayerObject(g):hasBadge(n) then PlayerObject(g):awardBadge(n) end
end
function R.near(p,o,range)
    if not p or not o then return false end
    local zone=SceneObject(o):getZoneName()
    local cell=SceneObject(o):getParentID()
    return SceneObject(p):getZoneName()==zone and SceneObject(p):getParentID()==cell and SceneObject(p):isInRangeWithObject(o,range)
end
function R.inv(p) return SceneObject(p):getSlottedObject("inventory") end
function R.held(p,o)
    local inv=R.inv(p)
    local parent=SceneObject(o):getParentID()
    return inv and parent==SceneObject(inv):getObjectID()
end
function R.give(p,path,name)
    local inv=R.inv(p)
    if not inv or SceneObject(inv):isContainerFullRecursive() then R.say(p,"Make room in your inventory and try again."); return end
    local item=giveItem(inv,path,-1)
    if not item then R.say(p,"The item could not be delivered. Return to try again.");return end
    if name then SceneObject(item):setCustomObjectName(name) end
    return item
end
function R.remove(o)
    if o then SceneObject(o):destroyObjectFromWorld();SceneObject(o):destroyObjectFromDatabase() end
end
function R.lock(o)
    SceneObject(o):setContainerInheritPermissionsFromParent(false)
    for _,v in ipairs({MOVEIN,MOVEOUT,MOVECONTAINER}) do
        SceneObject(o):clearContainerDefaultAllowPermission(v);SceneObject(o):setContainerDefaultDenyPermission(v)
    end
    TangibleObject(o):setPvpStatusBitmask(0)
end
function R.way(p,zone,x,y,label)
    local g=CreatureObject(p):getPlayerObject()
    if g then
        local key="waypoint_"..label
        local old=tonumber(R.get(p,key))
        local marker=PlayerObject(g):addWaypoint(zone,label,"",x,y,6,true,true,0)
        if marker then
            R.set(p,key,string.format("%d",marker))
            if old and old~=marker then PlayerObject(g):removeWaypoint(old,true) end
        end
    end
end
function R.object(role) return getSceneObject(readData(prefix..role)) end
function R:bindGiver(o,name)
    name=name:gsub("_vlu_ground$","")
    if self.givers[name] or name=="kais" or name=="diax" or name=="vurlene" or name=="vhaunda" then
        self.mark(o,"giver",name)
        writeData(prefix.."giver:"..name,SceneObject(o):getObjectID())
        createObserver(STARTCONVERSATION,self.screenplayName,"onTalk",o)
    end
end
function R:onTalk(o,p)
    if not p or not SceneObject(p):isPlayerCreature() then return 0 end
    createEvent(1,self.screenplayName,"visit",p,self.id(o));return 0
end
function R:visit(p,oid)
    local o=getSceneObject(oid)
    if not self.near(p,o,12) then return end
    local who=self.tag(o,"giver")
    local offer=self.givers[who]
    if offer and self.has(p,offer[1]) then
        local key="claim_"..offer[2]
        if self.get(p,key)=="" then
            local item=self.give(p,"object/tangible/park_rewards/"..offer[2]..".iff")
            if item then
                self.mark(item,"owner",self.id(p));self.set(p,key,self.id(item))
                self.say(p,SceneObject(o):getDisplayedName().." recognizes your service and hands you "..SceneObject(item):getDisplayedName()..".")
            end
        end
    end
    self:clanVisit(p,who)
end
function R:place(role,path,label,zone,x,z,y,cell,heading)
    local o
    if path:find("/") then
        if role:match("^mural%d$") then
            local yaw=({mural1=-90,mural2=180,mural3=90})[role]
            local half=math.rad(yaw)/2
            local a,b=math.cos(half)/math.sqrt(2),math.sin(half)/math.sqrt(2)
            o=spawnSceneObject(zone,"object/tangible/"..path..".iff",x,z+1.5,y,cell,a,a,b,-b)
        else
            o=spawnSceneObject(zone,"object/tangible/"..path..".iff",x,z,y,cell,heading or 0)
        end
        if o then self.lock(o) end
    else
        o=spawnMobile(zone,path,0,x,z,y,heading or 0,cell)
        if o then TangibleObject(o):setPvpStatusBitmask(0) end
    end
    if o then
        SceneObject(o):setCustomObjectName(label);self.mark(o,"role",role)
        SceneObject(o):setObjectMenuComponent("ParkSiteMenu")
    end
    return o
end
function R:start()
    self:loadHouseDisplays()
    for zone,rows in pairs(self.sites) do
        if isZoneEnabled(zone) then
            -- A zoned creature supplies the terrain service, including on custom worlds.
            local anchor=spawnMobile(zone,"commoner_tatooine",0,rows[1][4],0,rows[1][5],0,0)
            if anchor then
                for _,r in ipairs(rows) do
                    if not self.object(r[1]) then
                        local z=r[7] or getTerrainHeight(anchor,r[4],r[5])
                        local o=self:place(r[1],r[2],r[3],zone,r[4],z,r[5],r[6] or 0)
                        if o then writeData(prefix..r[1],SceneObject(o):getObjectID())
                        else printLuaError("ParkRewards could not place "..r[1].." on "..zone) end
                    end
                end
                self.remove(anchor)
            else printLuaError("ParkRewards could not survey "..zone) end
        end
    end
end
function R.action(role,label,fn)
    local list=R.actions[role] or {};R.actions[role]=list
    list[#list+1]={label,fn}
end
function R.role(o)
    return SceneObject(o):getTemplateObjectPath():match("^object/tangible/park_rewards/(%a+)%.iff$") or R.tag(o,"role")
end
function R.menu(o,m)
    for i,a in ipairs(R.actions[R.role(o)] or {}) do LuaObjectMenuResponse(m):addRadialMenuItem(100+i,3,a[1]) end
end
function R.select(o,p,n)
    if o and p and n>=101 and n<=119 then createEvent(1,R.screenplayName,"interact",p,R.id(o)..":"..n) end
    return 0
end
function R:interact(p,args)
    local oid,n=args:match("^(%d+):(%d+)$");local o=oid and getSceneObject(oid)
    if not o or not p or not SceneObject(p):isPlayerCreature() or CreatureObject(p):isDead() or CreatureObject(p):isIncapacitated() then return end
    if not self.held(p,o) and not self.near(p,o,9) then return end
    local role=self.role(o)
    local a=(self.actions[role] or {})[tonumber(n)-100]
    if a then a[2](p,o) end
end
ParkPrizeMenu={}
function ParkPrizeMenu:fillObjectMenuResponse(o,m,p) R.menu(o,m) end
function ParkPrizeMenu:handleObjectMenuSelect(o,p,n) return R.select(o,p,n) end
ParkSiteMenu=ParkPrizeMenu
dofile(dir.."stories.lua")
dofile(dir.."salvage.lua")
dofile(dir.."rescue.lua")
dofile(dir.."keepsakes.lua")
dofile(dir.."squad.lua")
