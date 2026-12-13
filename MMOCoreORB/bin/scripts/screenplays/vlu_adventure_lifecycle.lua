-- Shared encounter lifecycle, driven on one serialization anchor. Never keep
-- this state in a Lua global: the server has several independent Lua contexts.
local L={maxRuns=16,maxCrew=8,maxObjects=40,spacing=250,absenceGrace=90}
local function int(n,max)
    return type(n)=="number" and n>=0 and n==math.floor(n) and n<=(max or 1000000000)
end
local function id(s) return type(s)=="string" and #s<=20 and s:match("^[1-9]%d*$")~=nil end
local function finite(n) return type(n)=="number" and n==n and math.abs(n)<math.huge end
function L:new(boot)
    if not id(boot) then return nil end
    return {boot=boot,sequence=0,runs={}}
end
function L:reserve(state,request,catalogue,now)
    if type(state)~="table" or not id(state.boot) or not int(state.sequence)
        or state.sequence>=1000000000 or type(state.runs)~="table" or type(request)~="table"
        or not catalogue.routes[request.route] or not id(request.owner) or not int(now,9007199254740000)
        or type(request.planet)~="string" or not request.planet:match("^[a-z0-9_]+$")
        or not finite(request.x) or not finite(request.y) or math.abs(request.x)>8000
        or math.abs(request.y)>8000 then return nil,"invalid" end
    local count=0
    for _,r in pairs(state.runs) do
        count=count+1
        if r.members[request.owner] then return nil,"already_enrolled" end
        if r.planet==request.planet and (r.x-request.x)^2+(r.y-request.y)^2<self.spacing^2 then
            return nil,"spacing"
        end
    end
    if count>=self.maxRuns then return nil,"capacity" end
    state.sequence=state.sequence+1
    local key=state.boot..":"..state.sequence
    state.runs[key]={id=key,route=request.route,owner=request.owner,planet=request.planet,
        x=request.x,y=request.y,phase="gather",deadline=now+180,stage=0,
        members={[request.owner]={journal=0,ready=false,absent=0}},objects={},kills={},
        target=0,started=now,revision=0,choice="",completed={}}
    return state.runs[key]
end
function L:enroll(state,run,actor,now)
    if not run or run.phase~="gather" or not id(actor) or not int(now,9007199254740000)
        or now>=run.deadline then return false end
    local count=0;for _ in pairs(run.members) do count=count+1 end
    if run.members[actor] or count>=self.maxCrew then return false end
    for _,other in pairs(state.runs) do if other.members[actor] then return false end end
    run.members[actor]={journal=0,ready=false,absent=0};return true
end
function L:begin(run,actor,catalogue,now)
    if not run or run.phase~="gather" or run.owner~=actor or now>=run.deadline then return false end
    -- Freeze roster before the first per-player durable write. Join requests
    -- cannot race into a half-started group, and no world enemies exist yet.
    run.phase="preparing";run.started=now
    run.deadline=now+catalogue.routes[run.route].duration
    return true
end
function L:prepared(run,actor,journal)
    if not run or run.phase~="preparing" or not run.members[actor] or not int(journal)
        or journal==0 then return false end
    local member=run.members[actor]
    if member.ready then return member.journal==journal end
    member.ready=true;member.journal=journal
    return true
end
function L:activate(run,now)
    if not run or run.phase~="preparing" or now>=run.deadline then return false end
    for _,member in pairs(run.members) do if not member.ready then return false end end
    run.phase="active";run.stage=1;run.revision=1;run.started=now
    return true
end
function L:track(run,objectId,kind,stage)
    if not run or (run.phase~="active" and run.phase~="preparing") or not id(objectId)
        or not ({enemy=true,objective=true,prop=true,building=true,exit=true})[kind]
        or not int(stage,100) or run.objects[objectId] then return false end
    local count=0;for _ in pairs(run.objects) do count=count+1 end
    if count>=self.maxObjects then return false end
    run.objects[objectId]={kind=kind,stage=stage,dead=false}
    return true
end
function L:kill(run,objectId,actor,stage,now)
    if not run or run.phase~="active" or not run.members[actor] or run.stage~=stage
        or now>=run.deadline then return false end
    local obj=run.objects[objectId]
    if not obj or obj.kind~="enemy" or obj.stage~=stage or obj.dead then return false end
    obj.dead=true;run.kills[objectId]=actor
    return true
end
function L:killCount(run)
    local count=0
    for objectId in pairs(run.kills) do
        local obj=run.objects[objectId]
        if obj and obj.stage==run.stage and obj.dead then count=count+1 end
    end
    return count
end
function L:queueAdvance(run,catalogue,now)
    if not run or run.phase~="active" or now>=run.deadline then return false end
    local stage=catalogue.routes[run.route].stages[run.stage]
    if now<run.started+stage.seconds or (stage.kills and self:killCount(run)<stage.kills) then return false end
    run.phase="committing";run.completed={}
    return true
end
function L:acknowledge(run,actor,stage)
    if not run or run.phase~="committing" or stage~=run.stage or not run.members[actor] then return false end
    run.completed[actor]=true;return true
end
function L:advance(run,catalogue,now)
    if not run or run.phase~="committing" then return false end
    for member in pairs(run.members) do if not run.completed[member] then return false end end
    -- Expiry never undoes a durable award. Finish a partially committed stage,
    -- then close without spawning the next stage if the deadline was crossed.
    if run.stage==#catalogue.routes[run.route].stages then run.phase="closing";run.reason="completed"
    elseif now>=run.deadline then run.phase="closing";run.reason="expired"
    else
        run.stage=run.stage+1;run.revision=run.revision+1;run.phase="active";run.started=now
        run.kills={};run.completed={}
    end
    return true
end
function L:close(run,reason)
    if not run or run.phase=="closing" or run.phase=="committing"
        or not ({cancelled=true,expired=true,failed=true,abandoned=true})[reason] then return false end
    run.phase="closing";run.reason=reason;return true
end
function L:removed(run,objectId)
    if not run or run.phase~="closing" or not run.objects[objectId] then return false end
    run.objects[objectId]=nil;run.kills[objectId]=nil;return true
end
function L:release(state,key,playersEvacuated)
    local run=state.runs[key]
    if not run or run.phase~="closing" or next(run.objects)~=nil or playersEvacuated~=true then return false end
    state.runs[key]=nil;return true
end
return L
