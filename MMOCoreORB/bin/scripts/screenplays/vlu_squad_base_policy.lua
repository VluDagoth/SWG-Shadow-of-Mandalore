-- Pure admission policy. World probes and durable reservations remain the
-- controller's responsibility; passing this function alone never spends a kit.
VluSquadBasePolicy = {}

local function finite(value)
    return type(value)=="number" and value==value and math.abs(value)<math.huge
end

function VluSquadBasePolicy:canDeploy(tier, state)
    if type(tier)~="table" or type(state)~="table" then return false,"Invalid deployment." end
    for _,key in ipairs({"player","online","trained","alive","conscious","mounted",
        "inCombat","trading","crafting","ownedKit","unspentKit","outdoors",
        "inCity","footprintClear","buildAllowed","activeBase","deploymentCooldown","nearbyCapacity"}) do
        if type(state[key])~="boolean" then return false,"Deployment checks are incomplete." end
    end
    if type(tier.combat)~="boolean" then return false,"Invalid base tier." end
    if not state.player or not state.online or not state.trained then
        return false,"The required Squad Leader training is needed."
    end
    if not state.alive or not state.conscious or state.mounted or state.inCombat
        or state.trading or state.crafting then
        return false,"Stand unmounted, out of combat, trading and crafting to construct a base."
    end
    if not state.ownedKit or not state.unspentKit then return false,"An unused kit in your main inventory is required." end
    if type(state.planet)~="string" or state.planet=="" or not state.outdoors
        or state.inCity or not state.footprintClear or not state.buildAllowed then
        return false,"Choose a clear, legal outdoor site outside cities and restricted areas."
    end
    if not finite(state.x) or not finite(state.y) then return false,"Invalid site coordinates." end
    if state.activeBase or state.deploymentCooldown or not state.nearbyCapacity then
        return false,"An existing base, deployment cooldown or nearby base limit prevents construction."
    end
    if tier.combat and (not state.pvpConsent or not state.overt
        or (state.faction~="imperial" and state.faction~="rebel")) then
        return false,"Combat bases require explicit participation and overt Imperial or Rebel status."
    end
    return true
end

function VluSquadBasePolicy:constructionValid(tier, state, lease)
    -- World adapter must exclude this reservation (not other active bases)
    -- from its activeBase/nearbyCapacity probes when revalidating completion.
    local allowed,reason=self:canDeploy(tier,state)
    if not allowed then return false,reason end
    if type(lease)~="table" or type(lease.owner)~="string" or not lease.owner:match("^[1-9]%d*$")
        or type(lease.kit)~="string" or not lease.kit:match("^[1-9]%d*$") or lease.planet~=state.planet
        or lease.owner~=state.owner or lease.kit~=state.kit
        or not finite(lease.x) or not finite(lease.y)
        or not finite(lease.started) or not finite(state.now)
        or not finite(tier.construction) or tier.construction<=0 then
        return false,"Construction reservation no longer matches."
    end
    if (state.x-lease.x)^2+(state.y-lease.y)^2>144 then
        return false,"Construction interrupted: you left the site."
    end
    if state.now<lease.started+tier.construction then return false,"Construction is not finished." end
    return true
end
