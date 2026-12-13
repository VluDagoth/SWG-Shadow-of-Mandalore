-- Private, rotating wilderness hunts. This inherits the serialized encounter,
-- durable journal and ownership checks used by excavation, not existing taming
-- hunts or their rewards. No registration in the public loaders yet.
assert(VluExcavation,"Load the wilderness encounter base before Great Hunts")
VluGreatHunts=VluExcavation:new{screenplayName="VluGreatHunts",routeId="hunt",
    label="Great Hunt",fieldMenu="VluGreatHuntMenu"}
registerScreenPlay("VluGreatHunts",false)
local E=dofile("scripts/screenplays/vlu_living_ecology.lua")
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local species={"rancor","gurreck","dewback"}
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local function validPoint(zone,at)
    if type(at)~="table" or #at~=3 then return false end
    for _,n in ipairs(at) do
        if type(n)~="number" or n~=n or math.abs(n)==math.huge then return false end
    end
    return math.abs(at[1])<8000 and math.abs(at[3])<8000 and
        not (at[1]==0 and at[2]==0 and at[3]==0) and
        getCityRegionAt(zone,at[1],at[3])==nil and getPlayerCitySpawnStatus(zone,at[1],at[3])==0
end
function VluGreatHunts:admitPlanet(zone) return zone=="mandalore" end
function VluGreatHunts:enemyTemplate(r)
    return "vlu_great_hunt_"..(r.species or species[1+(r.run%#species)])..(r.stage==4 and "_ancient" or "_pack")
end
function VluGreatHunts:enemyCount(r)
    local count=VluExcavation.enemyCount(self,r)
    if self.routeId=="hunt" and r.stage==3 then count=count+(r.pressure or 0) end
    return count
end
function VluGreatHunts:stageEntered(owner,r)
    if self.routeId=="hunt" and r.stage==1 then
        local p=getSceneObject(owner);local backend=p and A.native(p)
        local journal=backend and A.load(backend,owner,C)
        if not journal or not journal.active or journal.active.generation~=r.generation then return false end
        local profile=E.profile(journal.ecology,os.time())
        r.species=profile.species;r.pressure=profile.pressure
        self:message(p,"Fresh "..r.species.." feeding tracks mark the seasonal migration. Recent hunting pressure: "..
            r.pressure.." of 4. Follow the trail toward the nesting ground; repeated hunts bring extra pack defenders.")
    end
    if r.stage==2 or r.stage==3 then
        if not self:moveTrail(owner,r) then return false end
    end
    if self.routeId=="hunt" and r.stage==3 then
        local marker=getSceneObject(r.console)
        if not marker then return false end
        for n=1,2 do
            local young=spawnMobile(r.planet,"vlu_great_hunt_"..r.species.."_young",-1,
                SceneObject(marker):getWorldPositionX(),SceneObject(marker):getPositionZ(),SceneObject(marker):getWorldPositionY(),0,0)
            if not young then return false end
            r.mobs[id(young)]=true
            TangibleObject(young):setLuaStringData("vlu_excavation_generation",r.generation)
            AiAgent(young):setAiTemplate("escort")
        end
        self:message(getSceneObject(owner),"The pack is protecting two young at its nest. The young are not hunt targets. Defeat every adult defender to continue.")
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluGreatHunts:moveTrail(owner,r)
    local old=getSceneObject(r.console);local p=getSceneObject(owner)
    if not old or not self:ready(p) or
        TangibleObject(old):getLuaStringData("vlu_excavation_generation")~=r.generation then return false end
    local at=getSpawnPoint(r.planet,SceneObject(old):getWorldPositionX(),SceneObject(old):getWorldPositionY(),180,300,false)
    if not validPoint(r.planet,at) then return false end
    local dx=at[1]-SceneObject(old):getWorldPositionX()
    local dy=at[3]-SceneObject(old):getWorldPositionY()
    if dx*dx+dy*dy<180^2 or dx*dx+dy*dy>300^2 then return false end
    if not self:siteAvailable(r.planet,at[1],at[3],owner) then return false end
    local marker=self:spawnObjective(owner,r,at[1],at[2],at[3],0)
    if not marker then return false end
    if not self:replaceObjective(r,old,marker) then return false end
    local name=SceneObject(marker):getDisplayedName()
    if not self:markObjective(owner,r,marker,name) then return false end
    self:message(p,"Follow your waypoint to "..name..".")
    return true
end
function VluGreatHunts:inspect(_,args)
    local owner,object=args:match("^(%d+):(%d+)$")
    local p=owner and getSceneObject(owner);local marker=object and getSceneObject(object)
    local state=self:load();local r=state and state.runs[owner]
    if not r or r.closing or r.console~=object or not self:near(p,marker,8) then return end
    if not CreatureObject(p):hasSkill("outdoors_ranger_master") and
        not CreatureObject(p):hasSkill("outdoors_creaturehandler_master") then return end
    self:message(p,"Your field experience identifies "..(r.species or species[1+(r.run%#species)])..
        " feeding and nesting tracks. Recent hunting pressure adds "..(r.pressure or 0)..
        " adult pack defenders. Each completed hunt adds two pressure, capped at four; one pressure fades every two hours. "..
        "The adults have heavy protection and are weakest against electricity. The young are protected and cannot be tamed.")
end
VluGreatHuntMenu={}
function VluGreatHuntMenu:fillObjectMenuResponse(obj,response,p)
    if not obj or not p or TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return end
    local menu=LuaObjectMenuResponse(response)
    menu:addRadialMenuItem(20,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
    menu:addRadialMenuItem(21,3,"Abandon the Great Hunt")
    if CreatureObject(p):hasSkill("outdoors_ranger_master") or CreatureObject(p):hasSkill("outdoors_creaturehandler_master") then
        menu:addRadialMenuItem(22,3,"Analyze the prey")
    end
end
function VluGreatHuntMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or not VluGreatHunts:near(p,obj,8) or
        TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return 0 end
    if selection==20 then VluGreatHunts:queue("use",p,obj)
    elseif selection==21 then VluGreatHunts:queue("cancel",p,obj)
    elseif selection==22 then
        local controller=getSceneObject(readData(VluGreatHunts:worldKey("controller")))
        if controller then createEvent(1,"VluGreatHunts","inspect",controller,id(p)..":"..id(obj)) end
    end
    return 0
end
