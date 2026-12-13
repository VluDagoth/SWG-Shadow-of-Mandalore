-- Detached campaign rules. The runtime must supply trusted activity, account,
-- allegiance, population and ownership data and persist accepted transitions.
-- Never accept a client-selected completion, point amount or population count.
local P = {}
P.duration = 28 * 86400
P.finaleDuration = 2 * 3600
P.defectionLock = 86400
P.dailyCap = 2000
local factions = {imperial=true, rebel=true}
local activities = {
    escort=100, ambush=100, capture=100, defend=50, heal=25,
    sabotage=100, smuggle=100, intelligence=75, officer=100, finale=250,
}
local function integer(n, max)
    return type(n)=='number' and n==n and n>=0 and n<=max and n==math.floor(n)
end
local function opposite(f) return f=='imperial' and 'rebel' or 'imperial' end
local function copy(t)
    local r={};for k,v in pairs(t) do r[k]=type(v)=='table' and copy(v) or v end;return r
end
local function identity(id)
    return type(id)=='string' and #id<=20 and id:match('^[1-9]%d*$')~=nil
end
function P.season(now, epoch)
    if not integer(now,9007199254740000) or not integer(epoch,9007199254740000) or now<epoch then return nil end
    local index=math.floor((now-epoch)/P.duration)
    local start=epoch+index*P.duration
    return {id=index+1,start=start,finish=start+P.duration,
        finale=now>=start+P.duration-P.finaleDuration}
end
function P.new(now, epoch)
    local season=P.season(now,epoch);if not season then return nil end
    return {version=1,season=season.id,scores={imperial=0,rebel=0},
        objectives={},supplies={imperial=0,rebel=0},convoys={}}
end
-- This state deliberately contains no permanent character/guild progression.
-- The adapter archives standings before swapping seasons; it must not erase
-- purchase ledgers, earned cosmetics, equipment tiers or lifetime ranks.
function P.rollover(state, now, epoch)
    local season=P.season(now,epoch)
    if type(state)~='table' or state.version~=1 or not season or season.id<state.season then return nil end
    if season.id==state.season then return copy(state),nil end
    return P.new(now,epoch),{season=state.season,scores=copy(state.scores)}
end
function P.comeback(scores, faction)
    if not factions[faction] or type(scores)~='table' then return nil end
    local own,enemy=scores[faction],scores[opposite(faction)]
    if not integer(own,2000000000) or not integer(enemy,2000000000) then return nil end
    -- No bonus on a tied or empty battlefield; no winning-side penalty.
    return enemy>=1000 and enemy-own>=500 and own<=enemy*0.75
end
function P.roleAllowed(role, membership, allegiance, beneficiary)
    if not factions[beneficiary] or (allegiance~=nil and not factions[allegiance]) then return false end
    -- Independent membership never authorizes attacking one's GCW faction.
    if allegiance and allegiance~=beneficiary then return false end
    if role=='smuggle' or role=='intelligence' then return membership=='black_sun' end
    if role=='officer' or role=='sabotage' then return membership=='death_watch' end
    return false
end
function P.captureSeconds(friendly, enemy)
    if not integer(friendly,1000) or not integer(enemy,1000) or friendly==0 or enemy>0 then return nil end
    -- Solo participation is possible; zergs cannot reduce a capture below 60s.
    return math.max(60,180-30*(math.min(friendly,5)-1))
end
function P.assaultOpen(state, faction, now, epoch)
    local season=P.season(now,epoch)
    if not factions[faction] or not season or season.id~=state.season or not season.finale then return false end
    for _,id in ipairs({'communications','shield','depot'}) do
        if state.objectives[id]~=faction then return false end
    end
    return true
end
function P.objective(state, id, faction)
    if not factions[faction] or not ({communications=true,shield=true,depot=true,camp=true})[id] then return nil end
    local next=copy(state);next.objectives[id]=faction;return next
end
function P.dispatch(state, faction, id, now)
    if not factions[faction] or not identity(id) or not integer(now,9007199254740000) then return nil end
    if state.convoys[faction] then return nil end -- bounded: one convoy per side
    local next=copy(state)
    next.convoys[faction]={id=id,expires=now+1200}
    return next
end
function P.resolveConvoy(state, faction, id, outcome, now)
    local convoy=state.convoys[faction]
    if not factions[faction] or not convoy or convoy.id~=id
        or not integer(now,9007199254740000)
        or not ({delivered=true,destroyed=true,expired=true})[outcome] then return nil end
    if outcome=='expired' and now<convoy.expires then return nil end
    local next=copy(state);next.convoys[faction]=nil
    local delivered=outcome=='delivered' and now<convoy.expires
    if delivered then next.supplies[faction]=math.min(3,next.supplies[faction]+1) end
    -- Failed convoys never deduct existing supplies or lock travel/services.
    return next,delivered
end
-- Character-local rank is not used to defeat account-level anti-farming.
-- Caller loads this ledger by account, locks it and atomically persists the
-- returned points/replay entry together. Activity ID is server-generated.
function P.reward(ledger, event, scores, now)
    if type(ledger)~='table' or type(event)~='table' or not integer(now,9007199254740000)
        or not identity(event.account) or not factions[event.faction]
        or not activities[event.kind] or type(event.id)~='string' or #event.id>80
        or not event.id:match('^[%w:_%-]+$') or event.id==''
        or event.verified~=true or event.active~=true or event.eligible~=true
        or not integer(event.occurredAt,now) or now-event.occurredAt>1200
        or not integer(event.joinedAt,now) or now-event.joinedAt<P.defectionLock then return nil,'ineligible' end
    if ledger.account~=event.account then return nil,'account' end
    local day=math.floor(now/86400)
    if not integer(ledger.day,day) or type(ledger.receipts)~='table'
        or not integer(ledger.points,P.dailyCap) then return nil,'ledger' end
    local next=copy(ledger)
    if next.day~=day then next.day=day;next.points=0 end
    -- Keep recent receipts over midnight. Resetting the daily cap must not
    -- allow yesterday's still-valid completion to be redeemed again.
    for id,occurredAt in pairs(next.receipts) do
        if not integer(occurredAt,now) then return nil,'ledger' end
        if now-occurredAt>1200 then next.receipts[id]=nil end
    end
    -- One reward per encounter per account, including different support roles.
    if next.receipts[event.id] then return nil,'duplicate' end
    local bonus=P.comeback(scores,event.faction)
    if bonus==nil then return nil,'scores' end
    local amount=activities[event.kind]
    if bonus and (event.kind=='sabotage' or event.kind=='ambush' or event.kind=='defend') then
        amount=math.floor(amount*1.5)
    end
    if next.points+amount>P.dailyCap then return nil,'daily_cap' end
    next.points=next.points+amount;next.receipts[event.id]=event.occurredAt
    return next,amount
end
return P
