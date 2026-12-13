-- Explicitly opt-in military PvP expedition. Never sets faction/overt flags,
-- duel lists, hostility, player loot or permissions on uninvolved players.
assert(VluExcavation,"Load wilderness encounter base before contested salvage")
VluContestedSalvage=VluExcavation:new{screenplayName="VluContestedSalvage",routeId="salvage",
    label="Contested Salvage",fieldMenu="VluContestedSalvageMenu"}
registerScreenPlay("VluContestedSalvage",false)
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluContestedSalvage:faction(p)
    if not self:ready(p) or not TangibleObject(p):isOvert() then return nil end
    if TangibleObject(p):isImperial() then return "imperial" end
    if TangibleObject(p):isRebel() then return "rebel" end
    return nil
end
function VluContestedSalvage:admitPlanet(zone)
    return ({tatooine=true,lok=true,mandalore=true,chandrila=true})[zone]==true
end
function VluContestedSalvage:accept(p)
    -- Called only after the broker consumes its one-use confirmation menu.
    local anchor=getSceneObject(readData(self:worldKey("controller")))
    if not anchor or not self:faction(p) then
        self:message(p,"You must already be an overt Imperial or Rebel to accept this PvP expedition.")
        return false
    end
    createEvent(1,self.screenplayName,"request",anchor,id(p)..":consent")
    return true
end
function VluContestedSalvage:request(anchor,args)
    local owner=args:match("^(%d+):consent$")
    local p=owner and getSceneObject(owner)
    if not p or not self:faction(p) then return end
    VluExcavation.request(self,anchor,owner..":0")
end
function VluContestedSalvage:startContext(p,generation,journal)
    if not self:faction(p) then return nil end
    local context=VluExcavation.startContext(self,p,generation,journal)
    context.pvpConsent=true
    return context
end
function VluContestedSalvage:enemyTemplate(r,ordinal)
    if r.stage==2 and ordinal==1 then return "vlu_dungeon_foundry_prototype" end
    return "vlu_salvage_scavenger"
end
function VluContestedSalvage:enemyCount(r)
    if r.stage==3 then return r.spawningWave and 4 or 12 end
    return VluExcavation.enemyCount(self,r)
end
function VluContestedSalvage:spawnRaiders(owner,r)
    r.spawningWave=r.stage==3 or nil
    local spawned=VluExcavation.spawnRaiders(self,owner,r)
    r.spawningWave=nil
    if spawned and r.stage==3 then
        r.waves=(r.waves or 0)+1;r.nextWave=os.time()+30
        local engineer=r.engineer and getSceneObject(r.engineer)
        if not engineer or CreatureObject(engineer):isDead() then return false end
        for mob,credited in pairs(r.mobs) do
            local enemy=not credited and getSceneObject(mob)
            if enemy and not CreatureObject(enemy):isDead() then CreatureObject(enemy):engageCombat(engineer) end
        end
        self:message(getSceneObject(owner),"Scavenger reinforcements: wave "..r.waves.." of 3. Protect the salvage engineer!")
    end
    return spawned
end
function VluContestedSalvage:stageEntered(owner,r)
    if r.stage==1 then
        r.faction=self:faction(getSceneObject(owner))
        if not r.faction then return false end
        self:message(getSceneObject(owner),"Enemy overt players can interrupt your recovery under normal faction combat rules. No player property is at stake. Remaining overt and alive is required.")
    end
    r.holdUntil=0
    if r.stage==2 then
        self:message(getSceneObject(owner),"An enemy prototype walker guards the salvage site. Destroy it and defeat its escorts to expose the recoverable technology.")
    elseif r.stage==3 then
        local console=getSceneObject(r.console)
        if not console then return false end
        local engineer=spawnMobile(r.planet,"vlu_dungeon_captive",-1,SceneObject(console):getWorldPositionX(),
            SceneObject(console):getPositionZ(),SceneObject(console):getWorldPositionY(),0,0)
        if not engineer then return false end
        r.engineer=id(engineer);r.mobs[r.engineer]=true;r.waves=0
        TangibleObject(engineer):setLuaStringData("vlu_excavation_generation",r.generation)
        SceneObject(engineer):setCustomObjectName("Battlefield Salvage Engineer")
        AiAgent(engineer):setAiTemplate("escort")
        self:message(getSceneObject(owner),"The engineer is extracting the destroyed walker's systems. Hold the site for ninety uninterrupted seconds, keep the engineer alive, and repel three reinforcement waves.")
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluContestedSalvage:pulse(owner,r)
    local p=getSceneObject(owner)
    if not r.faction or self:faction(p)~=r.faction then
        self:message(p,"Recovery ended: you must remain alive, online and overt for the faction that accepted the contract.")
        return false
    end
    if r.stage>=3 then
        local engineer=r.engineer and getSceneObject(r.engineer)
        if not engineer or CreatureObject(engineer):isDead() then
            self:message(p,"The salvage engineer was lost. Recovery failed; previously earned rewards are retained.")
            return false
        end
    end
    if r.stage==3 then
        if r.waves<3 and os.time()>=r.nextWave then
            if not self:spawnRaiders(owner,r) then return false end
        end
        if self:near(p,getSceneObject(r.console),40) then
            if r.holdUntil==0 then r.holdUntil=os.time()+90 end
        else r.holdUntil=0;r.channel=0 end
    end
    return true
end
function VluContestedSalvage:canUse(owner,r)
    if self:faction(getSceneObject(owner))~=r.faction then return false end
    if r.stage>=3 then
        local engineer=r.engineer and getSceneObject(r.engineer)
        if not engineer or CreatureObject(engineer):isDead() then return false end
    end
    if r.stage==3 and (r.waves~=3 or r.holdUntil==0 or os.time()<r.holdUntil) then
        self:message(getSceneObject(owner),"Protect the engineer within forty metres for ninety uninterrupted seconds and defeat all three reinforcement waves.")
        return false
    end
    return true
end
function VluContestedSalvage:channelSeconds(r)
    if r.stage==3 then return 0 end
    return VluExcavation.channelSeconds(self,r)
end
VluContestedSalvageMenu={}
function VluContestedSalvageMenu:fillObjectMenuResponse(obj,response,p)
    if obj and p and TangibleObject(obj):getLuaStringData("vlu_excavation_owner")==id(p) then
        LuaObjectMenuResponse(response):addRadialMenuItem(20,3,TangibleObject(obj):getLuaStringData("vlu_field_action"))
        LuaObjectMenuResponse(response):addRadialMenuItem(21,3,"Abandon contested recovery")
    end
end
function VluContestedSalvageMenu:handleObjectMenuSelect(obj,p,selection)
    if not obj or not p or not VluContestedSalvage:near(p,obj,8) or
        TangibleObject(obj):getLuaStringData("vlu_excavation_owner")~=id(p) then return 0 end
    if selection==20 then VluContestedSalvage:queue("use",p,obj)
    elseif selection==21 then VluContestedSalvage:queue("cancel",p,obj) end
    return 0
end
