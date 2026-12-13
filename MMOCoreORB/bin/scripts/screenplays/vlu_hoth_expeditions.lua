-- Hoth convoy rescue, intentionally disabled pending paired-release validation.
-- Exposure applies only to the participating owner near this private encounter.
assert(VluGreatHunts,"Load wilderness navigation before Hoth expeditions")
VluHothExpeditions=VluGreatHunts:new{screenplayName="VluHothExpeditions",routeId="hoth",
    label="Whiteout Expedition",fieldMenu="VluHothExpeditionMenu"}
registerScreenPlay("VluHothExpeditions",false)
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluHothExpeditions:admitPlanet(zone) return zone=="hoth" end
function VluHothExpeditions:enemyTemplate() return "vlu_convoy_wampa" end
function VluHothExpeditions:stageEntered(owner,r)
    r.holdUntil=0
    if r.stage==2 then
        r.equipped=true
        self:message(getSceneObject(owner),"Survival equipment recovered. It reduces whiteout exposure; the beacon's heater provides complete shelter within twenty metres.")
        if not self:moveTrail(owner,r) then return false end
    elseif r.stage==4 then
        local p=getSceneObject(owner);local marker=getSceneObject(r.console)
        if not marker or not self:near(p,marker,8) then return false end
        local survivor=spawnMobile(r.planet,"vlu_convoy_survivor",-1,
            SceneObject(marker):getWorldPositionX(),SceneObject(marker):getPositionZ(),
            SceneObject(marker):getWorldPositionY(),0,0)
        if not survivor then return false end
        r.survivor=id(survivor);r.mobs[r.survivor]=true
        TangibleObject(survivor):setLuaStringData("vlu_excavation_generation",r.generation)
        AiAgent(survivor):setAiTemplate("escort")
        AiAgent(survivor):setFollowObject(p)
        if not self:moveTrail(owner,r) then return false end
        self:message(p,"A convoy survivor is following you. Bring them alive to the extraction beacon. Do not leave them behind.")
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluHothExpeditions:canUse(owner,r)
    local p=getSceneObject(owner)
    if r.stage==3 and (not r.holdUntil or r.holdUntil==0 or os.time()<r.holdUntil) then
        self:message(p,"Hold within fifty metres of the warming station for two uninterrupted minutes and defeat all six wampas.")
        return false
    elseif r.stage==4 then
        local survivor=r.survivor and getSceneObject(r.survivor)
        local marker=getSceneObject(r.console)
        if not survivor or CreatureObject(survivor):isDead() or not marker or
            not SceneObject(survivor):isInRangeWithObject(marker,20) then
            self:message(p,"Wait for the living convoy survivor to reach the extraction beacon.");return false
        end
    end
    return true
end
function VluHothExpeditions:channelSeconds(r)
    if r.stage==3 then return 0 end -- holding time is measured during combat
    return VluExcavation.channelSeconds(self,r)
end
function VluHothExpeditions:pulse(owner,r)
    local p=getSceneObject(owner);local marker=getSceneObject(r.console)
    if r.stage>=4 then
        local survivor=r.survivor and getSceneObject(r.survivor)
        if not survivor or CreatureObject(survivor):isDead() then
            self:message(p,"The survivor was lost. The rescue has failed; already-earned rewards are unchanged.")
            return false
        end
        if self:ready(p) and SceneObject(p):getZoneName()==r.planet then
            AiAgent(survivor):setFollowObject(p)
        end
    end
    if r.stage==3 then
        if self:near(p,marker,50) then
            if not r.holdUntil or r.holdUntil==0 then r.holdUntil=os.time()+120 end
        else r.holdUntil=0;r.channel=0 end
    end
    if not self:near(p,marker,600) or self:near(p,marker,20) or os.time()<(r.coldNext or 0) then return true end
    r.coldNext=os.time()+10
    local health=CreatureObject(p):getHAM(0)
    if health>1 then
        local fraction=r.equipped and 0.02 or 0.08
        local damage=math.min(health-1,math.max(1,math.floor(health*fraction)))
        CreatureObject(p):inflictDamage(p,0,damage,0)
        self:message(p,"Whiteout exposure drains your health. Return to the beacon's heater for shelter.")
    end
    return true
end
VluHothExpeditionMenu={}
function VluHothExpeditionMenu:fillObjectMenuResponse(obj,response,p)
    if obj and p and TangibleObject(obj):getLuaStringData("vlu_excavation_owner")==id(p) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
        LuaObjectMenuResponse(response):addRadialMenuItem(21,3,"Abandon convoy rescue")
    end
end
function VluHothExpeditionMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or not VluHothExpeditions:near(p,obj,8) or
        TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return 0 end
    if selection==20 then VluHothExpeditions:queue("use",p,obj)
    elseif selection==21 then VluHothExpeditions:queue("cancel",p,obj) end
    return 0
end
