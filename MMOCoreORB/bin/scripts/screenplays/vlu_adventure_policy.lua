-- Pure, bounded journal transitions. World callbacks provide verified evidence;
-- neither a menu row nor a client-supplied object ID is completion evidence.
-- Persist each returned journal with native CAS before performing side effects.
local Codec = dofile("scripts/screenplays/vlu_campaign_codec.lua")
local Underworld = dofile("scripts/screenplays/vlu_underworld_rules.lua")
local Ecology=dofile("scripts/screenplays/vlu_living_ecology.lua")
local P = {version=1, maxTokens=1000000, maxSequence=1000000000,
    maxJournalBytes=16384, maxRoster=8}
local function integer(n, maximum)
    return type(n)=="number" and n==math.floor(n) and n>=0 and n<=(maximum or P.maxSequence)
end
local function identity(s)
    return type(s)=="string" and #s<=20 and s:match("^[1-9]%d*$")~=nil
end
local function exactKeys(t,allowed)
    if type(t)~="table" then return false end
    for k in pairs(t) do if not allowed[k] then return false end end
    return true
end
local journalKeys={version=true,owner=true,sequence=true,tokens=true,completed=true,
    collections=true,active=true,pending=true,cooldowns=true,nemesis=true,escape=true,finished=true,underworld=true,claimed=true,ecology=true,rumor=true,rumorReady=true}
local activeKeys={id=true,route=true,stage=true,started=true,deadline=true,ready=true,
    generation=true,roster=true,guild=true,choice=true,kills=true,objective=true,complication=true,rumorKind=true}
local complications={blackout=true,captives=true,rivals=true,evacuation=true}
local function clone(t)
    if type(t)~="table" then return t end
    local result={};for k,v in pairs(t) do result[k]=clone(v) end;return result
end
function P:new(owner)
    if not identity(owner) then return nil end
    return {version=self.version,owner=owner,sequence=0,tokens=0,
        completed={},collections={},cooldowns={},nemesis=0}
end
function P:valid(j,catalogue)
    if not exactKeys(j,journalKeys) or j.version~=self.version or not identity(j.owner)
        or not integer(j.sequence) or not integer(j.tokens,self.maxTokens)
        or not integer(j.nemesis,10) then return false end
    if j.rumorReady~=nil and not integer(j.rumorReady,9007199254740000) then return false end
    if j.rumor~=nil and (not exactKeys(j.rumor,{kind=true,expires=true}) or
        not integer(j.rumor.kind,3) or j.rumor.kind<1 or not integer(j.rumor.expires,9007199254740000)) then return false end
    if j.ecology~=nil and (not exactKeys(j.ecology,{pressure=true,at=true}) or
        not integer(j.ecology.pressure,Ecology.maximum) or not integer(j.ecology.at,9007199254740000)) then return false end
    if j.underworld~=nil and (not Underworld:validProgress(j.underworld) or j.underworld.owner~=j.owner
        or (j.pending and j.underworld.pending~=false)) then return false end
    if j.claimed~=nil then
        if type(j.claimed)~="table" then return false end
        for reward,count in pairs(j.claimed) do
            if not catalogue.rewards[reward] or catalogue.rewards[reward].once~=true or count~=1 then return false end
        end
    end
    for _,field in ipairs({"completed","collections","cooldowns"}) do
        if type(j[field])~="table" then return false end
        for key,value in pairs(j[field]) do
            if type(key)~="string" or not integer(value,9007199254740000) then return false end
            if field=="collections" then
                if not catalogue.collections[key] or value>1 then return false end
            elseif not catalogue.routes[key] then return false end
        end
    end
    if j.active then
        local a=j.active
        if not exactKeys(a,activeKeys) or not catalogue.routes[a.route] or not integer(a.id)
            or a.id==0 or a.id>j.sequence or not integer(a.stage,100) or a.stage<1
            or a.stage>#catalogue.routes[a.route].stages or not integer(a.kills,100)
            or type(a.generation)~="string" or #a.generation>80 or #a.generation<1
            or not a.generation:match("^[%w:_%-]+$") or type(a.roster)~="table"
            or type(a.guild)~="string" or #a.guild>20 or (a.guild~="" and not identity(a.guild))
            or type(a.choice)~="string" or #a.choice>32 or type(a.objective)~="boolean" then return false end
        if a.rumorKind~=nil and (a.route~="cantina_hunt" or not integer(a.rumorKind,3) or a.rumorKind<1) then return false end
        if a.complication~=nil and (not catalogue.routes[a.route].complications or not complications[a.complication]) then return false end
        for _,field in ipairs({"started","deadline","ready"}) do
            if not integer(a[field],9007199254740000) then return false end
        end
        if a.deadline<=a.started or a.ready<a.started or a.ready>a.deadline then return false end
        local count=0
        for owner,member in pairs(a.roster) do
            count=count+1
            if not identity(owner) or member~=true or count>self.maxRoster then return false end
        end
        if a.roster[j.owner]~=true then return false end
    end
    if j.pending then
        local p=j.pending
        if not exactKeys(p,{id=true,reward=true,created=true}) or not integer(p.id)
            or p.id==0 or p.id>j.sequence or not catalogue.rewards[p.reward]
            or not integer(p.created,9007199254740000) then return false end
        if catalogue.rewards[p.reward].once and j.claimed and j.claimed[p.reward] then return false end
    end
    if j.escape then
        local e=j.escape
        if not exactKeys(e,{run=true,planet=true,x=true,y=true,z=true}) or not integer(e.run) or
            e.run==0 or e.run>j.sequence or type(e.planet)~="string" or #e.planet>32 or
            not e.planet:match("^[a-z][a-z0-9_]+$") then return false end
        for _,axis in ipairs({"x","y","z"}) do
            local value=e[axis]
            if type(value)~="string" or #value>16 or not value:match("^%-?%d+%.%d%d%d$") or
                not tonumber(value) or math.abs(tonumber(value))>8192 then return false end
        end
    end
    if j.finished then
        local f=j.finished
        if not exactKeys(f,{id=true,route=true,generation=true}) or not integer(f.id) or
            f.id==0 or f.id>j.sequence or not catalogue.routes[f.route] or
            type(f.generation)~="string" or #f.generation<1 or #f.generation>80 or
            not f.generation:match("^[%w:_%-]+$") then return false end
    end
    return true
end
function P:encode(j,catalogue)
    if not self:valid(j,catalogue) then return nil end
    local value=Codec.encode(j)
    if not value or #value>self.maxJournalBytes then return nil end
    return value
end
function P:decode(value,owner,catalogue)
    if value=="" then return self:new(owner) end
    if type(value)~="string" or #value>self.maxJournalBytes then return nil end
    local j=Codec.decode(value)
    if not self:valid(j,catalogue) or j.owner~=owner then return nil end
    return j
end
local function advance(j)
    if j.sequence>=P.maxSequence then return nil,"sequence_limit" end
    local nextJournal=clone(j);nextJournal.sequence=nextJournal.sequence+1
    return nextJournal
end
function P:start(j,catalogue,routeId,context)
    if not self:valid(j,catalogue) or type(context)~="table" then return nil,"invalid" end
    local route=catalogue.routes[routeId]
    if not route or j.active or j.escape or not integer(context.now,9007199254740000)
        or (j.cooldowns[routeId] or 0)>context.now then return nil,"unavailable" end
    if routeId=="cantina_hunt" and (not j.rumor or context.now>=j.rumor.expires) then return nil,"rumor" end
    if route.membership and context.membership~=route.membership then return nil,"membership" end
    if route.guild and (not identity(context.guild) or not context.guildVerified) then return nil,"guild" end
    if route.pvp and context.pvpConsent~=true then return nil,"consent" end
    if route.requires then
        for _,key in ipairs(route.requires) do
            if (j.completed[key] or 0)==0 then return nil,"prerequisite" end
        end
    end
    if route.requiresAny then
        local met=false
        for _,key in ipairs(route.requiresAny) do if (j.completed[key] or 0)>0 then met=true end end
        if not met then return nil,"prerequisite" end
    end
    local n,why=advance(j);if not n then return nil,why end
    n.active={id=n.sequence,route=routeId,stage=1,started=context.now,
        deadline=context.now+route.duration,ready=context.now+route.stages[1].seconds,
        generation=context.generation,roster=clone(context.roster),guild=context.guild or "",
        choice="",kills=0,objective=false}
    if routeId=="cantina_hunt" then n.active.rumorKind=j.rumor.kind;n.rumor=nil end
    if context.complication~=nil then n.active.complication=context.complication end
    if not self:encode(n,catalogue) then return nil,"invalid_context" end
    return n
end
function P:earnRumor(j,catalogue,evidence)
    if not self:valid(j,catalogue) or type(evidence)~="table" or evidence.verified~=true or
        not integer(evidence.now,9007199254740000) or not integer(evidence.started,9007199254740000) or
        evidence.now-evidence.started<180 or evidence.now-evidence.started>240 or
        (j.rumorReady or 0)>evidence.now or (j.rumor and j.rumor.expires>evidence.now) then return nil,"unavailable" end
    local n,why=advance(j);if not n then return nil,why end
    n.rumor={kind=1+(math.floor(evidence.now/86400)%3),expires=evidence.now+3600}
    n.rumorReady=evidence.now+3600
    return n
end
-- Evidence is built ONLY by the serialized world controller after checking
-- object ownership, stage generation, actor proximity and current eligibility.
function P:progress(j,catalogue,evidence)
    if not self:valid(j,catalogue) or type(evidence)~="table" then return nil,"invalid" end
    local a=j.active
    if not a or evidence.run~=a.id or evidence.generation~=a.generation
        or evidence.stage~=a.stage or not a.roster[evidence.actor]
        or evidence.verified~=true or not integer(evidence.now,9007199254740000)
        or evidence.now<a.ready or evidence.now>=a.deadline then return nil,"stale" end
    local route=catalogue.routes[a.route];local stage=route.stages[a.stage]
    if evidence.kind~=stage.kind then return nil,"objective" end
    if stage.kills and (not integer(evidence.kills,100) or evidence.kills<stage.kills) then return nil,"enemies" end
    if stage.choices and not stage.choices[evidence.choice] then return nil,"choice" end
    local choiceCost=stage.choiceCosts and stage.choiceCosts[evidence.choice] or 0
    if not integer(choiceCost,self.maxTokens) or j.tokens<choiceCost then return nil,"cost" end
    local n,why=advance(j);if not n then return nil,why end
    n.tokens=n.tokens-choiceCost
    if stage.choices then n.active.choice=evidence.choice end
    if a.stage<#route.stages then
        n.active.stage=a.stage+1;n.active.kills=0;n.active.objective=false
        n.active.ready=evidence.now+route.stages[n.active.stage].seconds
        if n.active.ready>=a.deadline then return nil,"expired" end
    else
        local bonus=0
        if route.convoy then
            if not integer(evidence.cargo,4) or evidence.cargo<1 or evidence.convoySide~=route.convoy then return nil,"cargo" end
            bonus=2*evidence.cargo
        end
        if a.complication then
            if evidence.complication~=a.complication or evidence.complicationComplete~=true then return nil,"complication" end
            bonus=4
        end
        if n.tokens>self.maxTokens-route.tokens-bonus then return nil,"token_limit" end
        n.tokens=n.tokens+route.tokens+bonus
        if a.route=="hunt" then n.ecology=Ecology.completed(j.ecology,evidence.now) end
        n.completed[a.route]=math.min(1000000,(j.completed[a.route] or 0)+1)
        n.cooldowns[a.route]=evidence.now+route.cooldown
        if route.collection then n.collections[route.collection]=1 end
        if route.nemesis then n.nemesis=math.min(10,j.nemesis+1) end
        n.finished={id=a.id,route=a.route,generation=a.generation}
        n.active=nil
    end
    if not self:encode(n,catalogue) then return nil,"invalid_result" end
    return n
end
function P:abandon(j,catalogue,run,now)
    if not self:valid(j,catalogue) or not j.active or j.active.id~=run
        or not integer(now,9007199254740000) then return nil,"stale" end
    local n,why=advance(j);if not n then return nil,why end
    -- No charges and no forfeiture of already-earned rewards. A short attempt
    -- cooldown prevents spawn farming; rivals retain a full hour between attempts.
    -- Death/timeout does not grant completion.
    n.cooldowns[j.active.route]=math.max(j.cooldowns[j.active.route] or 0,now+(j.active.route=="nemesis" and 3600 or 120))
    n.active=nil;return n
end
function P:rememberExit(j,catalogue,run,location)
    if not self:valid(j,catalogue) or not j.active or j.active.id~=run or j.escape or
        type(location)~="table" then return nil,"unavailable" end
    local n,why=advance(j);if not n then return nil,why end
    n.escape={run=run,planet=location.planet,x=location.x,y=location.y,z=location.z}
    if not self:encode(n,catalogue) then return nil,"invalid_location" end
    return n
end
function P:clearExit(j,catalogue,run)
    if not self:valid(j,catalogue) or not j.escape or j.escape.run~=run then return nil,"stale" end
    local n,why=advance(j);if not n then return nil,why end
    n.escape=nil;return n
end
function P:reserveReward(j,catalogue,rewardId,now)
    if not self:valid(j,catalogue) or j.pending or (j.underworld and j.underworld.pending~=false)
        or not integer(now,9007199254740000) then return nil,"pending" end
    local reward=catalogue.rewards[rewardId]
    if not reward or j.tokens<reward.cost then return nil,"cost" end
    if reward.once and j.claimed and j.claimed[rewardId] then return nil,"already_claimed" end
    for route,count in pairs(reward.minimumCompletions or {}) do
        if not catalogue.routes[route] or not integer(count,1000000) or count<1 then return nil,"invalid_recipe" end
        if (j.completed[route] or 0)<count then return nil,"victories" end
    end
    for _,collection in ipairs(reward.collections or {}) do
        if j.collections[collection]~=1 then return nil,"collection" end
    end
    local n,why=advance(j);if not n then return nil,why end
    n.tokens=n.tokens-reward.cost
    n.pending={id=n.sequence,reward=rewardId,created=now}
    return n
end
function P:delivered(j,catalogue,receipt)
    if not self:valid(j,catalogue) or not j.pending or j.pending.id~=receipt then return nil,"stale" end
    local n,why=advance(j);if not n then return nil,why end
    if catalogue.rewards[j.pending.reward].once then
        n.claimed=n.claimed or {};n.claimed[j.pending.reward]=1
    end
    n.pending=nil
    -- Commit this state in the SAME native transaction as the inventory item.
    return n
end
-- Backward-compatible optional field in the existing durable adventure ledger.
-- Reconciliation uses only verified completion counters, never UI-supplied totals.
function P:reconcileUnderworld(j,catalogue)
    if not self:valid(j,catalogue) then return nil,"invalid" end
    local progress=j.underworld or Underworld:newProgress(j.owner)
    local changed=j.underworld==nil
    for _,source in ipairs({"hunt","boarding","heist","nemesis"}) do
        local count=j.completed[source] or 0
        if count>(progress.receipts[source] or 0) then
            local nextProgress,why=Underworld:earn(progress,source,count)
            if not nextProgress then return nil,why end
            progress=nextProgress;changed=true
        end
    end
    if not changed then return nil,"up_to_date" end
    local n,why=advance(j);if not n then return nil,why end
    n.underworld=progress
    if not self:encode(n,catalogue) then return nil,"invalid_result" end
    return n
end
function P:reserveForge(j,catalogue,recipe,membership)
    if not self:valid(j,catalogue) or j.pending or not j.underworld then return nil,"unavailable" end
    if membership~="death_watch" then return nil,"membership" end
    local progress,why=Underworld:reserveForge(j.underworld,recipe)
    if not progress then return nil,why end
    local n,error=advance(j);if not n then return nil,error end
    n.underworld=progress
    if not self:encode(n,catalogue) then return nil,"invalid_result" end
    return n
end
function P:forgeDelivered(j,catalogue,receipt)
    if not self:valid(j,catalogue) or not j.underworld then return nil,"invalid" end
    local progress,why=Underworld:forgeDelivered(j.underworld,receipt)
    if not progress then return nil,why end
    local n,error=advance(j);if not n then return nil,error end
    n.underworld=progress
    if not self:encode(n,catalogue) then return nil,"invalid_result" end
    return n
end
return P
