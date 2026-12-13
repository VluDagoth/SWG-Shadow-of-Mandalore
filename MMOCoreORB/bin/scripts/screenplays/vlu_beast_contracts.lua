-- Handler contracts reuse the serialized wilderness lock, durable adventure
-- journal and atomic reward delivery. No public creature is replaced or tamed.
assert(VluGreatHunts,"Load wilderness navigation before companion contracts")
local Release=dofile("scripts/screenplays/vlu_beast_release.lua")
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
local handlers={beast_experiment="VluBeastExperiment",beast_rescue="VluBeastRescue",
    beast_pack="VluBeastPack",beast_trial="VluBeastTrial"}
local roleNames={[1]="Guardian",[2]="Ravager",[3]="Stalker",[4]="Venomous",[5]="Support"}
VluBeastContracts=VluGreatHunts:new{screenplayName="VluBeastContracts",
    label="Companion Contract",fieldMenu="VluBeastContractMenu"}
function VluBeastContracts:admitPlanet(zone)
    return ({tatooine=true,naboo=true,endor=true,dathomir=true,chandrila=true,mandalore=true,hoth=true})[zone]==true
end
function VluBeastContracts:ready(p)
    return Release.admissions==true and VluExcavation.ready(self,p) and CreatureObject(p):hasSkill("outdoors_creaturehandler_master")
        and CreatureObject(p):getVluCompanion()~=nil
end
function VluBeastContracts:near(p,object,radius)
    -- Loss of a companion or profession must not prevent abandoning the run.
    return VluExcavation.ready(self,p) and object~=nil and
        SceneObject(p):getZoneName()==SceneObject(object):getZoneName() and
        SceneObject(object):getParentID()==0 and SceneObject(p):isInRangeWithObject(object,radius)
end
function VluBeastContracts:cleanupJournal(owner,r)
    local recovery=setmetatable({ready=VluExcavation.ready},{__index=self})
    return VluExcavation.cleanupJournal(recovery,owner,r)
end
function VluBeastContracts:enemyTemplate(r)
    if self.routeId=="beast_rescue" then return "vlu_beast_contract_poacher" end
    return "vlu_great_hunt_"..({"rancor","gurreck","dewback"})[1+r.run%3].."_pack"
end
function VluBeastContracts:stageEntered(owner,r)
    local p=getSceneObject(owner)
    if not self:ready(p) then return false end
    if not r.companion then r.companion=id(CreatureObject(p):getVluCompanion()) end
    if r.stage==2 and not self:moveTrail(owner,r) then return false end
    local kind=self.routeId
    if (kind=="beast_experiment" and r.stage==3) or (kind=="beast_rescue" and r.stage==3) then
        local marker=getSceneObject(r.console)
        if not marker then return false end
        local animal=spawnMobile(r.planet,"vlu_beast_contract_captive",-1,
            SceneObject(marker):getWorldPositionX(),SceneObject(marker):getPositionZ(),
            SceneObject(marker):getWorldPositionY(),0,0)
        if not animal then return false end
        r.captive=id(animal);r.mobs[r.captive]=true
        TangibleObject(animal):setLuaStringData("vlu_excavation_generation",r.generation)
        self:message(p,kind=="beast_rescue" and
            "The captive creature is alive. Use a Support companion to stabilize it, then escort it to extraction." or
            "The escaped experiment has taken the bait. A Guardian must contain it without killing it, then a Support companion can calm it.")
    elseif kind=="beast_rescue" and r.stage==4 then
        local captive=r.captive and getSceneObject(r.captive)
        if not captive then return false end
        AiAgent(captive):setAiTemplate("escort");AiAgent(captive):setFollowObject(p)
        if not self:moveTrail(owner,r) then return false end
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluBeastContracts:requiredRole(r)
    if self.routeId=="beast_experiment" then return ({[2]=3,[3]=1,[4]=5})[r.stage] end
    if self.routeId=="beast_rescue" and r.stage==3 then return 5 end
    if self.routeId=="beast_trial" then return ({1,3,5})[r.stage] end
end
function VluBeastContracts:canUse(owner,r)
    local p=getSceneObject(owner)
    local pet=self:ready(p) and CreatureObject(p):getVluCompanion()
    if not pet or id(pet)~=r.companion or CreatureObject(pet):isInCombat() then
        self:message(p,"Bring the original living selected companion within command range and finish combat.");return false
    end
    local role=tonumber(readScreenPlayData(p,"VluBeastmaster",id(pet)..":role"))
    local required=self:requiredRole(r)
    if required and role~=required then
        self:message(p,"This step needs the "..roleNames[required].." role. Retrain the same companion outside combat through the Beast Journal.")
        return false
    end
    if r.captive then
        local animal=getSceneObject(r.captive);local marker=getSceneObject(r.console)
        if not animal or CreatureObject(animal):isDead() or not marker or
            not SceneObject(animal):isInRangeWithObject(marker,20) then
            self:message(p,"The living rescued creature must reach the objective.");return false
        end
    end
    return true
end
function VluBeastContracts:pulse(owner,r)
    local p=getSceneObject(owner)
    if r.captive then
        local captive=getSceneObject(r.captive)
        if not captive or CreatureObject(captive):isDead() then return false end
        if self.routeId=="beast_rescue" and r.stage==4 and self:ready(p) then
            AiAgent(captive):setFollowObject(p)
        end
    end
    if self.routeId=="beast_trial" and self:near(p,getSceneObject(r.console),100) and
        os.time()>=(r.hazardNext or 0) then
        r.hazardNext=os.time()+10
        local pet=CreatureObject(p):getVluCompanion()
        local role=pet and tonumber(readScreenPlayData(p,"VluBeastmaster",id(pet)..":role"))
        local health=CreatureObject(p):getHAM(0)
        if role~=self:requiredRole(r) and health>1 then
            CreatureObject(p):inflictDamage(p,0,math.min(health-1,math.max(1,math.floor(health*.04))),0)
            self:message(p,"Field exposure drains your Health. Train the role required for this stage; exposure cannot kill you.")
        end
    end
    return true
end
for route,name in pairs(handlers) do
    _G[name]=VluBeastContracts:new{screenplayName=name,routeId=route}
    registerScreenPlay(name,false)
end
function VluBeastContracts:showMenu(p)
    if not self:ready(p) then self:message(p,"Master Creature Handler and a living selected companion in command range are required.");return end
    local serial=readData("VluBeastContracts:menu:"..id(p))+1
    if serial>1000000 then return end
    writeData("VluBeastContracts:menu:"..id(p),serial)
    writeData("VluBeastContracts:expires:"..id(p),os.time()+60)
    local rows={}
    for i,row in ipairs({{"Track and contain an escaped experiment","beast_experiment"},
        {"Rescue a poached creature","beast_rescue"},{"Disperse a dangerous pack","beast_pack"},
        {"Complete a multi-role field trial","beast_trial"}}) do
        rows[i]={row[1],serial*10+i}
    end
    LuaSuiManager():sendListBox(p,p,"Companion Contracts",
        "Bring the same selected companion throughout. Role changes are allowed outside combat. "..
        "Contracts are available on Tatooine, Naboo, Endor, Dathomir, Chandrila, Mandalore and Hoth. "..
        "Follow the generated waypoint and use the marked objective. One adventure at a time; 30-minute route cooldown. "..
        "Earn expedition tokens and permanent collection progress. Claim rewards and recover interrupted contracts at an Expedition Bureau.",
        2,"Cancel","","Choose","VluBeastContracts","selection",32,rows)
end
function VluBeastContracts:selection(p,sui,event,index)
    if not self:ready(p) or not sui or tonumber(event)~=0 or LuaSuiBox(sui):getUsingObject()~=p then return end
    local n=tonumber(index);local box=LuaSuiListBox(sui)
    if not n or n~=math.floor(n) or n<0 or n>=box:getMenuSize() or
        readData("VluBeastContracts:expires:"..id(p))<os.time() then return end
    local value=box:getMenuObjectID(n);local serial=readData("VluBeastContracts:menu:"..id(p))
    if math.floor(value/10)~=serial then return end
    deleteData("VluBeastContracts:expires:"..id(p))
    local route=({"beast_experiment","beast_rescue","beast_pack","beast_trial"})[value%10]
    local handler=route and _G[handlers[route]]
    if handler then handler:queue("request",p) end
end
VluBeastContractMenu={}
VluBeastFieldKitMenu={}
function VluBeastFieldKitMenu:eligible(obj,p)
    if not obj or not p or not SceneObject(p):isPlayerCreature() then return false end
    local inventory=SceneObject(p):getSlottedObject("inventory")
    return inventory and SceneObject(obj):getParentID()==SceneObject(inventory):getObjectID()
        and SceneObject(obj):getTemplateObjectPath()=="object/tangible/loot/misc/vlu_beast_field_kit.iff"
end
function VluBeastFieldKitMenu:fillObjectMenuResponse(obj,response,p)
    if self:eligible(obj,p) then LuaObjectMenuResponse(response):addRadialMenuItem(20,3,"Companion contracts") end
end
function VluBeastFieldKitMenu:handleObjectMenuSelect(obj,p,selection)
    if selection==20 and self:eligible(obj,p) then VluBeastContracts:showMenu(p) end
    return 0
end
function VluBeastContractMenu:fillObjectMenuResponse(obj,response,p)
    if obj and p and TangibleObject(obj):getLuaStringData("vlu_excavation_owner")==id(p) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
        LuaObjectMenuResponse(response):addRadialMenuItem(21,3,"Abandon companion contract")
    end
end
function VluBeastContractMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return 0 end
    local name=TangibleObject(obj):getLuaStringData("vlu_adventure_controller")
    local handler
    for _,allowed in pairs(handlers) do if name==allowed then handler=_G[name] end end
    if not handler or not handler:near(p,obj,8) then return 0 end
    if selection==20 then handler:queue("use",p,obj)
    elseif selection==21 then handler:queue("cancel",p,obj) end
    return 0
end
