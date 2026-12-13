assert(VluGreatHunts,"Load wilderness navigation before recurring rivals")
local A=dofile("scripts/screenplays/vlu_adventure_adapter.lua")
local C=dofile("scripts/screenplays/vlu_adventure_catalogue.lua")
local Notoriety=dofile("scripts/screenplays/vlu_living_notoriety.lua")
local Underworld=dofile("scripts/screenplays/vlu_underworld_rules.lua")
VluAdventureNemesis=VluGreatHunts:new{screenplayName="VluAdventureNemesis",routeId="nemesis",
    label="Underworld Rival",fieldMenu="VluAdventureNemesisMenu"}
registerScreenPlay("VluAdventureNemesis",false)
function VluAdventureNemesis:admitPlanet(zone)
    return Underworld:planetAllowed(zone)
end
function VluAdventureNemesis:stageEntered(owner,r)
    if r.stage==1 then
        local p=getSceneObject(owner);local backend=p and A.native(p)
        local j=backend and A.load(backend,owner,C)
        if not j then return false end
        local profile=Notoriety.profile(j)
        r.rivalTier=profile.tier;r.rivalTactic=profile.tactic;r.rivalEscorts=profile.escorts
        r.rivalName=profile.name
        self:message(p,profile.name.." of the "..profile.faction.." is pursuing your trail. Their dossier records "..
            profile.raids.." completed raids and "..profile.encounters.." previous rival victories. Threat tier: "..
            r.rivalTier.." of 10. Intelligence reports "..r.rivalTactic:gsub('_',' ').." specialists and "..
            r.rivalEscorts.." command escorts. Intercept the courier, then follow the command trail.")
    elseif r.stage==2 or r.stage==3 then
        if not self:moveTrail(owner,r) then return false end
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluAdventureNemesis:decorateEnemy(mob,r,ordinal,owner)
    if r.stage==1 then
        local p=getSceneObject(owner)
        if self:ready(p) and SceneObject(p):getZoneName()==r.planet then
            CreatureObject(mob):engageCombat(p)
        end
    end
    if r.stage==4 and ordinal==1 and r.rivalName then
        SceneObject(mob):setCustomObjectName(r.rivalName.." - Recovery Commander")
    end
end
function VluAdventureNemesis:enemyCount(r)
    if r.stage==4 then return 1+(r.rivalEscorts or 0) end
    return VluExcavation.enemyCount(self,r)
end
function VluAdventureNemesis:canUse(owner,r)
    -- Killing only the commander cannot complete an escorted confrontation.
    return r.kills>=self:enemyCount(r)
end
function VluAdventureNemesis:enemyTemplate(r,ordinal)
    if r.stage==1 then return "vlu_nemesis_courier" end
    if r.stage==3 or (r.stage==4 and ordinal and ordinal>1) then
        return "vlu_nemesis_"..r.rivalTactic
    end
    return "vlu_nemesis_commander_"..tostring(r.rivalTier)
end
VluAdventureNemesisMenu={}
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluAdventureNemesisMenu:fillObjectMenuResponse(obj,response,p)
    if obj and p and TangibleObject(obj):getLuaStringData("vlu_excavation_owner")==id(p) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
        LuaObjectMenuResponse(response):addRadialMenuItem(21,3,"Abandon pursuit")
    end
end
function VluAdventureNemesisMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or not VluAdventureNemesis:near(p,obj,8) or
        TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return 0 end
    if selection==20 then VluAdventureNemesis:queue("use",p,obj)
    elseif selection==21 then VluAdventureNemesis:queue("cancel",p,obj) end
    return 0
end
-- Portable access makes pursuit available away from the five field offices.
-- This is not a teleport, a mission-completion shortcut or a consumable charge.
VluNemesisSignalMenu={}
function VluNemesisSignalMenu:ready(obj,p)
    if not obj or not VluAdventureNemesis:ready(p) or CreatureObject(p):isInCombat()
        or SceneObject(obj):getTemplateObjectPath()~="object/tangible/loot/misc/vlu_nemesis_signal_kit.iff"
        or not SceneObject(obj):isASubChildOf(p) then return false end
    local zone=SceneObject(p):getZoneName()
    if not Underworld:planetAllowed(zone) or not isZoneEnabled(zone) then return false end
    local backend=A.native(p);local j=backend and A.load(backend,id(p),C)
    return j~=nil and (j.completed.nemesis or 0)>0
end
function VluNemesisSignalMenu:fillObjectMenuResponse(obj,response,p)
    if self:ready(obj,p) then LuaObjectMenuResponse(response):addRadialMenuItem(20,3,"Intercept a rival signal") end
end
function VluNemesisSignalMenu:handleObjectMenuSelect(obj,p,n)
    if n~=20 or not self:ready(obj,p) then return 0 end
    if not VluAdventureNemesis:queue("request",p) then
        VluAdventureNemesis:message(p,"The pursuit network is unavailable. Your signal kit has not been consumed.")
    end
    return 0
end

-- Repeated login/raid notifications share one pending poll per character. World
-- requests still execute on the existing serialization anchor, which rejects a
-- second enrollment before spawning anything. Offline players are never restored
-- to a pending encounter; their durable record follows ordinary orphan recovery.
function VluAdventureNemesis:arm(p)
    if not p or not SceneObject(p):isPlayerCreature() then return end
    local ghost=CreatureObject(p):getPlayerObject()
    if not ghost or not PlayerObject(ghost):isOnline() then return end
    local backend=A.native(p);local j=backend and A.load(backend,id(p),C)
    if not j or Notoriety.profile(j).raids<2 then return end
    local key=self.screenplayName..":poll:"..id(p)
    if readData(key)>os.time() then return end
    local due=os.time()+60
    writeData(key,due)
    createEvent(60000,self.screenplayName,"pursuitPoll",p,tostring(due))
end
function VluAdventureNemesis:pursuitPoll(p,args)
    if not p then return end
    local key=self.screenplayName..":poll:"..id(p)
    if tonumber(args)~=readData(key) then return end
    writeData(key,0)
    if self:ready(p) and not CreatureObject(p):isInCombat() then
        local zone=SceneObject(p):getZoneName()
        local x,y=SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY()
        local backend=A.native(p);local j=backend and A.load(backend,id(p),C)
        if j and Notoriety.profile(j).raids>=2 and not j.active and not j.escape and
            (j.cooldowns.nemesis or 0)<=os.time() and self:admitPlanet(zone) and
            getCityRegionAt(zone,x,y)==nil and getPlayerCitySpawnStatus(zone,x,y)==0 then
            self:queue("request",p)
        end
    end
    self:arm(p)
end
function VluAdventureNemesis:pulse(owner,r)
    local p=getSceneObject(owner)
    if not self:ready(p) or not self:near(p,getSceneObject(r.console),600) then return false end
    local zone=SceneObject(p):getZoneName()
    local x,y=SceneObject(p):getWorldPositionX(),SceneObject(p):getWorldPositionY()
    return getCityRegionAt(zone,x,y)==nil and getPlayerCitySpawnStatus(zone,x,y)==0
end
