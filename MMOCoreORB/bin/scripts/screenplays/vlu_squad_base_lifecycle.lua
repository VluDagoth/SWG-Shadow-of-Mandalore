-- Deterministic field-base lifecycle. The world adapter serializes calls on one
-- controller object; this module never grants items, commits a kit or spawns.
local Lifecycle={maxBases=64, spacing=150, attackLock=120}
local function finite(n)
    return type(n)=="number" and n==n and math.abs(n)<math.huge
end
local function identity(s)
    return type(s)=="string" and #s<=20 and s:match("^[1-9]%d*$")~=nil
end
local function integer(n)
    return finite(n) and n>=0 and n==math.floor(n)
end
local function tierFor(id)
    for _,tier in ipairs(VluSquadCatalogue.bases) do if tier.id==id then return tier end end
end
function Lifecycle:newState()
    return {sequence=0,bases={}}
end
function Lifecycle:reserve(state, request, now)
    if type(state)~="table" or type(state.bases)~="table" or not integer(state.sequence)
        or state.sequence>=1000000000 or type(request)~="table" or not integer(now)
        or not identity(request.owner) or not identity(request.kit)
        or type(request.planet)~="string" or not request.planet:match("^[a-z0-9_]+$")
        or not finite(request.x) or not finite(request.y) then return nil,"invalid_request" end
    local tier=tierFor(request.tier)
    if not tier then return nil,"invalid_tier" end
    if tier.combat and (request.consent~=true or request.overt~=true
        or (request.faction~="imperial" and request.faction~="rebel")) then return nil,"combat_consent" end
    local count=0
    for _,base in pairs(state.bases) do
        count=count+1
        -- Expired records retain their slot until world cleanup acknowledges
        -- removal. Never reuse a still-visible footprint on a timer alone.
        if base.owner==request.owner or base.kit==request.kit then return nil,"already_reserved" end
        if base.planet==request.planet and (base.x-request.x)^2+(base.y-request.y)^2<self.spacing^2 then
            return nil,"too_close"
        end
    end
    if count>=self.maxBases then return nil,"capacity" end
    state.sequence=state.sequence+1
    local id=tostring(state.sequence)
    state.bases[id]={id=id,owner=request.owner,kit=request.kit,tier=tier.id,
        planet=request.planet,x=request.x,y=request.y,faction=tier.combat and request.faction or "neutral",
        phase="constructing",started=now,deadline=now+tier.construction+15,
        remaining=0,modules={},receipts={},sequence=0,lastAttack=0}
    return id
end
function Lifecycle:constructionReady(base, owner, kit, now)
    if type(base)~="table" or base.phase~="constructing" or not integer(now)
        or base.owner~=owner or base.kit~=kit then return false end
    local tier=tierFor(base.tier)
    return tier~=nil and now>=base.started+tier.construction and now<=base.deadline
end
function Lifecycle:activate(base, owner, kit, now, durableCommit)
    if durableCommit~=true or not self:constructionReady(base,owner,kit,now) then return false end
    local tier=tierFor(base.tier)
    base.phase="active";base.expires=now+tier.duration;base.remaining=tier.supplies
    return true
end
function Lifecycle:active(base,now)
    return type(base)=="table" and base.phase=="active" and integer(now) and now<base.expires
end
function Lifecycle:install(base,kind,owner,now)
    local tier=base and tierFor(base.tier)
    local module=VluSquadCatalogue.modules[kind]
    if not tier or not module or not self:active(base,now) or base.owner~=owner
        or base.modules[kind]~=nil or (module.combat and not tier.combat)
        or (base.lastAttack>0 and now<base.lastAttack+self.attackLock) then return false end
    local count=0;for _ in pairs(base.modules) do count=count+1 end
    if count>=tier.slots or base.remaining<module.install then return false end
    base.remaining=base.remaining-module.install
    base.modules[kind]="active"
    return true
end
function Lifecycle:damage(base,now)
    if not self:active(base,now) then return false end
    base.lastAttack=math.max(base.lastAttack,now)
    return true
end
function Lifecycle:destroyModule(base,kind)
    if type(base)~="table" or base.modules[kind]~="active" then return false end
    -- A destroyed module occupies its slot: no instant replacement or refund.
    base.modules[kind]="destroyed"
    return true
end
function Lifecycle:reserveService(base,kind,recipient,now)
    local module=VluSquadCatalogue.modules[kind]
    if not module or not integer(module.charge) or module.charge<1
        or not self:active(base,now) or not identity(recipient)
        or base.modules[kind]~="active" or base.remaining<module.charge
        or base.sequence>=10000 then return nil end
    -- At most one outstanding receipt per recipient on a given base.
    for _,receipt in pairs(base.receipts) do
        if receipt.recipient==recipient then return nil end
    end
    base.sequence=base.sequence+1
    local token=tostring(base.sequence)
    base.remaining=base.remaining-module.charge
    base.receipts[token]={recipient=recipient,kind=kind,cost=module.charge,expires=now+10}
    return token
end
function Lifecycle:settleService(base,token,recipient,now,delivered)
    local receipt=base and base.receipts[token]
    if not receipt or receipt.recipient~=recipient or not integer(now)
        or type(delivered)~="boolean" then return false end
    base.receipts[token]=nil -- acknowledgement/refund is idempotent
    if not delivered and self:active(base,now) then base.remaining=base.remaining+receipt.cost end
    return true
end
function Lifecycle:serviceReady(base,token,recipient,now)
    local receipt=base and base.receipts[token]
    return self:active(base,now) and receipt~=nil and receipt.recipient==recipient
        and now<receipt.expires and base.modules[receipt.kind]=="active"
end
function Lifecycle:close(base,reason,now,owner)
    if type(base)~="table" or base.phase=="closing" or not integer(now) then return false end
    if reason=="pack" then
        if base.owner~=owner or (base.lastAttack>0 and now<base.lastAttack+self.attackLock) then return false end
    elseif reason=="expired" then
        if base.phase=="active" and now<base.expires then return false end
        if base.phase=="constructing" and now<=base.deadline then return false end
    elseif reason~="destroyed" and reason~="interrupted" and reason~="failed" then return false end
    base.phase="closing";base.remaining=0;base.receipts={}
    return true
end
function Lifecycle:removed(state,id)
    local base=state.bases[id]
    if not base or base.phase~="closing" then return false end
    state.bases[id]=nil -- only after world objects are actually removed
    return true
end
return Lifecycle
