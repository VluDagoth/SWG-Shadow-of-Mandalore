-- Durable group receipts. Physical encounters remain ephemeral, but a verified
-- stage is checkpointed for the WHOLE frozen crew before anyone is rewarded.
-- Each claim is then consumed atomically with that participant's journal.
local Codec=dofile("scripts/screenplays/vlu_campaign_codec.lua")
local Player=dofile("scripts/screenplays/vlu_adventure_policy.lua")
local W={maxRuns=16,maxClaims=128,maxGuilds=1024,maxSequence=1000000000}
local function integer(n,max) return type(n)=="number" and n==math.floor(n) and n>=0 and n<=(max or 1000000000) end
local function id(s) return type(s)=="string" and #s<=20 and s:match("^[1-9]%d*$")~=nil end
local function clone(t)
    if type(t)~="table" then return t end
    local n={};for k,v in pairs(t) do n[k]=clone(v) end;return n
end
local function keys(t,allowed)
    if type(t)~="table" then return false end
    for k in pairs(t) do if not allowed[k] then return false end end
    return true
end
local function size(t) local n=0;for _ in pairs(t) do n=n+1 end;return n end
function W:new(boot)
    if not id(boot) then return nil end
    return {version=1,boot=boot,sequence=0,runs={},claims={},guilds={}}
end
function W:valid(w,C)
    if not keys(w,{version=true,boot=true,sequence=true,runs=true,claims=true,guilds=true}) or
        w.version~=1 or not id(w.boot) or not integer(w.sequence) or type(w.runs)~="table" or
        type(w.claims)~="table" or type(w.guilds)~="table" or size(w.runs)>self.maxRuns or
        size(w.claims)>self.maxClaims or size(w.guilds)>self.maxGuilds then return false end
    local participants={}
    for key,r in pairs(w.runs) do
        if type(key)~="string" or not key:match("^[1-9]%d*:[1-9]%d*$") or #key>42 or
            not keys(r,{route=true,stage=true,ready=true,deadline=true,members=true,guild=true}) or
            not C.routes[r.route] or not integer(r.stage,#C.routes[r.route].stages) or r.stage<1 or
            not integer(r.ready,9007199254740000) or not integer(r.deadline,9007199254740000) or
            r.ready>=r.deadline or type(r.members)~="table" or size(r.members)<1 or size(r.members)>8 or
            (r.guild~="" and not id(r.guild)) then return false end
        for owner,run in pairs(r.members) do
            if not id(owner) or not integer(run) or run==0 or participants[owner] then return false end
            participants[owner]=true
        end
    end
    for owner,c in pairs(w.claims) do
        if not id(owner) or not keys(c,{route=true,run=true,generation=true,stage=true,now=true,kind=true,kills=true,choice=true}) or
            not C.routes[c.route] or not integer(c.run) or c.run==0 or type(c.generation)~="string" or
            not c.generation:match("^[1-9]%d*:[1-9]%d*$") or #c.generation>42 or
            not integer(c.stage,#C.routes[c.route].stages) or c.stage<1 or
            not integer(c.now,9007199254740000) or not integer(c.kills,100) or type(c.choice)~="string" or #c.choice>32 then return false end
        local stage=C.routes[c.route].stages[c.stage]
        if c.kind~=stage.kind or (stage.kills and c.kills<stage.kills) or (stage.choices and not stage.choices[c.choice]) then return false end
    end
    for guild,g in pairs(w.guilds) do
        if not id(guild) or not keys(g,{campaigns=true,week=true,weekly=true}) or
            not integer(g.campaigns,1000000) or not integer(g.week,10000000) or not integer(g.weekly,1000000) then return false end
    end
    return true
end
function W:encode(w,C)
    if not self:valid(w,C) then return nil end
    local raw=Codec.encode(w)
    if raw and #raw<=1024*1024 then return raw end
end
function W:decode(raw,C)
    local w=Codec.decode(raw)
    if self:valid(w,C) then return w end
end
local function advance(w)
    if w.sequence>=W.maxSequence then return nil,"sequence_limit" end
    local n=clone(w);n.sequence=n.sequence+1;return n
end
function W:boot(w,C,boot)
    if not self:valid(w,C) or not id(boot) then return nil,"invalid" end
    if w.boot==boot then return nil,"same_boot" end
    local n,why=advance(w);if not n then return nil,why end
    n.boot=boot;n.runs={}
    -- Never erase unapplied receipts, including those belonging to offline
    -- players. Capacity pressure rejects new work rather than dropping claims.
    return n
end
function W:register(w,C,route,members,context)
    if not self:valid(w,C) or not C.routes[route] or type(members)~="table" or
        type(context)~="table" or not integer(context.now,9007199254740000) or
        size(w.runs)>=self.maxRuns then return nil,"invalid" end
    local count=size(members)
    if count<1 or count>8 or size(w.claims)+count>self.maxClaims then return nil,"capacity" end
    for owner,run in pairs(members) do
        if not id(owner) or not integer(run) or run==0 or w.claims[owner] then return nil,"pending" end
        for _,r in pairs(w.runs) do if r.members[owner] then return nil,"enrolled" end end
    end
    local guild=context.guild or ""
    if C.routes[route].guild and (not id(guild) or context.guildVerified~=true) then return nil,"guild" end
    if guild~="" and (not id(guild) or (not w.guilds[guild] and size(w.guilds)>=self.maxGuilds)) then return nil,"guild_capacity" end
    local n,why=advance(w);if not n then return nil,why end
    local key=w.boot..":"..n.sequence
    n.runs[key]={route=route,stage=1,ready=context.now+C.routes[route].stages[1].seconds,
        deadline=context.now+C.routes[route].duration,members=clone(members),guild=guild}
    if not self:encode(n,C) then return nil,"invalid_result" end
    return n,key
end
function W:prove(w,C,key,e)
    if not self:valid(w,C) or type(e)~="table" then return nil,"invalid" end
    local r=w.runs[key]
    if not r or e.verified~=true or e.stage~=r.stage or not integer(e.now,9007199254740000) or
        e.now<r.ready or e.now>=r.deadline then return nil,"stale" end
    local stage=C.routes[r.route].stages[r.stage]
    if e.kind~=stage.kind or not integer(e.kills,100) or (stage.kills and e.kills<stage.kills) or
        (stage.choices and not stage.choices[e.choice]) then return nil,"evidence" end
    if size(w.claims)+size(r.members)>self.maxClaims then return nil,"capacity" end
    for owner in pairs(r.members) do if w.claims[owner] then return nil,"pending" end end
    local n,why=advance(w);if not n then return nil,why end
    for owner,run in pairs(r.members) do
        n.claims[owner]={route=r.route,run=run,generation=key,stage=r.stage,now=e.now,
            kind=e.kind,kills=e.kills,choice=e.choice or ""}
    end
    if r.stage==#C.routes[r.route].stages then
        n.runs[key]=nil
        if C.routes[r.route].guild then
            local week=math.floor(e.now/604800)
            local g=n.guilds[r.guild] or {campaigns=0,week=week,weekly=0}
            if g.week~=week then g.week=week;g.weekly=0 end
            g.campaigns=math.min(1000000,g.campaigns+1);g.weekly=math.min(1000000,g.weekly+1)
            n.guilds[r.guild]=g
        end
    else
        n.runs[key].stage=r.stage+1
        n.runs[key].ready=e.now+C.routes[r.route].stages[r.stage+1].seconds
        if n.runs[key].ready>=r.deadline then return nil,"expired" end
    end
    if not self:encode(n,C) then return nil,"invalid_result" end
    return n
end
function W:claim(w,j,C,owner)
    if not self:valid(w,C) or not Player:valid(j,C) or j.owner~=owner then return nil,nil,"invalid" end
    local c=w.claims[owner]
    if not c or not j.active or j.active.route~=c.route then return nil,nil,"missing" end
    local evidence=clone(c);evidence.actor=owner;evidence.verified=true
    local nextPlayer,why=Player:progress(j,C,evidence)
    if not nextPlayer then return nil,nil,why end
    local n,error=advance(w);if not n then return nil,nil,error end
    n.claims[owner]=nil
    return n,nextPlayer
end
function W:close(w,C,key)
    if not self:valid(w,C) or not w.runs[key] then return nil,"missing" end
    local n,why=advance(w);if not n then return nil,why end
    n.runs[key]=nil -- claims remain payable after cancellation or world cleanup
    return n
end
return W
