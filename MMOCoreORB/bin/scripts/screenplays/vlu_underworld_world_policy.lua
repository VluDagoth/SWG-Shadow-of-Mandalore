-- Dedicated stronghold world record. Completion and participant earnings are
-- consumed together by the native world+player transaction; never grant first.
local Codec=dofile('scripts/screenplays/vlu_campaign_codec.lua')
local R=dofile('scripts/screenplays/vlu_underworld_rules.lua')
local P=dofile('scripts/screenplays/vlu_adventure_policy.lua')
local W={maxEvents=16,maxClaims=512}
local function integer(n,max) return type(n)=='number' and n>=0 and n<=max and n==math.floor(n) end
local function identity(s) return type(s)=='string' and #s<=20 and s:match('^[1-9]%d*$')~=nil end
local function keys(t,allowed)
    if type(t)~='table' then return false end
    for k in pairs(t) do if not allowed[k] then return false end end
    return true
end
local function copy(t)
    if type(t)~='table' then return t end
    local n={};for k,v in pairs(t) do n[k]=copy(v) end;return n
end
local function count(t) local n=0;for _ in pairs(t) do n=n+1 end;return n end
function W:new() return {version=1,boot=1,sequence=0,events={},claims={}} end
function W:valid(w)
    if not keys(w,{version=true,boot=true,sequence=true,events=true,claims=true}) or w.version~=1
        or not integer(w.boot,1000000000) or w.boot<1 or not integer(w.sequence,1000000000)
        or type(w.events)~='table' or type(w.claims)~='table'
        or count(w.events)>self.maxEvents or count(w.claims)>self.maxClaims then return false end
    local enrolled={}
    for anchor,e in pairs(w.events) do
        if not identity(anchor) or not keys(e,{state=true,ordinal=true}) or not R:validStronghold(e.state)
            or not integer(e.ordinal,w.sequence) or e.ordinal<1
            or e.state.generation~=string.format('%d:%d:%s',w.boot,e.ordinal,anchor)
            or (e.state.phase~='enrolling' and e.state.phase~='active') then return false end
        for owner in pairs(e.state.members) do
            if enrolled[owner] or w.claims[owner] then return false end
            enrolled[owner]=true
        end
    end
    for owner,c in pairs(w.claims) do
        if not identity(owner) or not keys(c,{generation=true,side=true})
            or type(c.generation)~='string' or #c.generation>80
            or not c.generation:match('^%d+:%d+:%d+$')
            or not ({black_sun=true,death_watch=true})[c.side] then return false end
    end
    return true
end
function W:encode(w) if self:valid(w) then return Codec.encode(w) end end
function W:decode(raw)
    if raw=='' then return self:new() end
    local w=Codec.decode(raw);if self:valid(w) then return w end
end
function W:restart(w)
    if not self:valid(w) or w.boot>=1000000000 or w.sequence>=1000000000 then return nil,'invalid' end
    local n=copy(w);n.boot=n.boot+1;n.sequence=n.sequence+1;n.events={};return n
end
function W:register(w,anchor,planet,now)
    if not self:valid(w) or not identity(anchor) or w.events[anchor]
        or count(w.events)>=self.maxEvents or w.sequence>=1000000000 then return nil,'unavailable' end
    -- Reserve worst-case claim capacity at admission, never drop earned claims.
    if count(w.claims)+(count(w.events)+1)*16>self.maxClaims then return nil,'claims_pending' end
    local n=copy(w);n.sequence=n.sequence+1
    local state=R:newStronghold(string.format('%d:%d:%s',n.boot,n.sequence,anchor),planet,now)
    if not state then return nil,'invalid' end
    n.events[anchor]={state=state,ordinal=n.sequence};return n,state.generation
end
function W:step(w,anchor,generation,action,...)
    if not self:valid(w) or not w.events[anchor] or w.events[anchor].state.generation~=generation
        or not ({enlist=true,activate=true,tickStronghold=true,interruptPresence=true})[action]
        or w.sequence>=1000000000 then return nil,'stale' end
    local args={...}
    if action=='enlist' then
        local owner=args[1]
        if w.claims[owner] then return nil,'claim_pending' end
        for _,e in pairs(w.events) do if e.state.members[owner] then return nil,'already_enrolled' end end
    end
    local state,why=R[action](R,w.events[anchor].state,...)
    if not state then return nil,why end
    local n=copy(w);n.sequence=n.sequence+1
    if state.phase=='complete' then
        for owner,m in pairs(state.members) do
            if R:rewardEligible(state,owner) then
                if n.claims[owner] then return nil,'claim_pending' end
                n.claims[owner]={generation=generation,side=m.side}
            end
        end
        n.events[anchor]=nil
    elseif state.phase=='expired' then n.events[anchor]=nil
    else n.events[anchor].state=state end
    if not self:valid(n) then return nil,'invalid_result' end
    return n,state
end
function W:abort(w,anchor,generation)
    if not self:valid(w) or w.sequence>=1000000000 or not w.events[anchor]
        or w.events[anchor].state.generation~=generation then return nil,'stale' end
    local n=copy(w);n.sequence=n.sequence+1;n.events[anchor]=nil;return n
end
function W:claim(w,j,catalogue,owner)
    if not self:valid(w) or not P:valid(j,catalogue) or j.owner~=owner or not w.claims[owner]
        or w.sequence>=1000000000 or j.sequence>=P.maxSequence then return nil,nil,'unavailable' end
    local progress=j.underworld or R:newProgress(owner)
    local earned,why=R:earn(progress,'stronghold',(progress.receipts.stronghold or 0)+1)
    if not earned then return nil,nil,why end
    local n=copy(w);local p=copy(j)
    n.sequence=n.sequence+1;n.claims[owner]=nil;p.sequence=p.sequence+1;p.underworld=earned
    if not self:valid(n) or not P:valid(p,catalogue) then return nil,nil,'invalid_result' end
    return n,p
end
return W
