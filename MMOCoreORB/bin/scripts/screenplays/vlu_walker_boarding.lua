-- Encounter-owned NPC walkers only. The disabled shell and disembarking crew
-- never grant a mount, deed, pet control device or access to player vehicles.
assert(VluExcavation,"Load expedition framework before walker boarding")
VluWalkerBoarding=VluExcavation:new{screenplayName="VluWalkerBoarding",routeId="walker_boarding",
    label="Walker Boarding",fieldMenu="VluAdventureInteriorMenu"}
registerScreenPlay("VluWalkerBoarding",false)
local function id(p) return string.format("%d",SceneObject(p):getObjectID()) end
function VluWalkerBoarding:admitPlanet(zone)
    return ({tatooine=true,lok=true,mandalore=true,chandrila=true})[zone]==true
end
function VluWalkerBoarding:enemyTemplate(r)
    return r.stage==1 and "vlu_dungeon_foundry_prototype" or "vlu_boarding_defender"
end
function VluWalkerBoarding:decorateEnemy(mob,r)
    if r.stage==1 then
        r.walker=id(mob)
        r.walkerX=string.format("%.3f",SceneObject(mob):getWorldPositionX())
        r.walkerY=string.format("%.3f",SceneObject(mob):getWorldPositionY())
        r.walkerZ=string.format("%.3f",SceneObject(mob):getPositionZ())
        SceneObject(mob):setCustomObjectName("Enemy Walker - Leg Drive")
    end
end
function VluWalkerBoarding:stageEntered(owner,r)
    local p=getSceneObject(owner)
    if r.stage==1 then
        self:message(p,"Disable the enemy walker's leg drive, then breach its cockpit. Its crew will disembark to defend it. This operation cannot award ownership of a walker.")
    elseif r.stage==2 then
        local x,y,z=tonumber(r.walkerX),tonumber(r.walkerY),tonumber(r.walkerZ)
        local console=getSceneObject(r.console)
        if not x or not y or not z or not console then return false end
        local old=r.walker and getSceneObject(r.walker)
        if old then
            if TangibleObject(old):getLuaStringData("vlu_excavation_generation")~=r.generation then return false end
            SceneObject(old):destroyObjectFromWorld()
            if SceneObject(old):getZoneName()~="" then return false end
        end
        local shell=spawnMobile(r.planet,"vlu_boarding_disabled_walker",-1,x,z,y,0,0)
        if not shell then return false end
        r.shell=id(shell);r.mobs[r.shell]=true
        TangibleObject(shell):setLuaStringData("vlu_excavation_generation",r.generation)
        AiAgent(shell):setAiTemplate("escort")
        -- Keep the existing console/waypoint near its vetted site; require the
        -- actor to approach the actual shell as well before breaching.
        self:message(p,"The walker is disabled. Approach the disabled walker and breach its cockpit.")
    elseif r.stage==3 then
        self:message(p,"Cockpit breached. The four crew defenders have disembarked; defeat every defender before recovering the orders.")
    end
    return VluExcavation.stageEntered(self,owner,r)
end
function VluWalkerBoarding:canUse(owner,r)
    if r.stage>=2 then
        local p=getSceneObject(owner);local shell=r.shell and getSceneObject(r.shell)
        return shell and not CreatureObject(shell):isDead() and self:near(p,shell,40)
    end
    return true
end
function VluWalkerBoarding:pulse(owner,r)
    local p=getSceneObject(owner)
    return self:ready(p) and self:near(p,getSceneObject(r.console),600) and
        (r.stage<2 or (r.shell and getSceneObject(r.shell) and not CreatureObject(getSceneObject(r.shell)):isDead()))
end
