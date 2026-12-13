-- Pure custody transitions. Native callers must supply verified mission/actor
-- evidence under locks. No client/menu payload is trusted as this evidence.
-- This module does not grant attack permission, move players or award credits.
local P={limit=180,escapeDelay=15,escapeChannel=8,retryDelay=15,recaptureDelay=300}
local function integer(v) return type(v)=='number' and v==math.floor(v) and v>=0 and v<=9007199254740000 end
local function identity(v) return type(v)=='string' and #v<=20 and v:match('^[1-9]%d*$')~=nil end
local function copy(v)
    if type(v)~='table' then return v end
    local r={};for k,x in pairs(v) do r[k]=copy(x) end;return r
end
function P:new(boot)
    if not identity(boot) then return nil end
    return {boot=boot,sequence=0,captives={},hunters={},cooldowns={}}
end
function P:admit(s,e,now)
    if type(s)~='table' or type(e)~='table' or not integer(now) or
        not identity(e.hunter) or not identity(e.target) or not identity(e.mission) or
        e.hunter==e.target or not e.eligible or e.eligible~=true or
        e.activeMission~=true or e.incapacitated~=true or e.online~=true or
        e.hunterOnline~=true or e.sameAccount~=false or e.sameZone~=true or
        e.outdoors~=true or e.inRange~=true or e.lineOfSight~=true or
        e.hunterReady~=true or e.targetDead~=false then return nil,'ineligible' end
    if s.captives[e.target] or s.hunters[e.target] or s.hunters[e.hunter] or s.captives[e.hunter] then
        return nil,'already_engaged'
    end
    if (s.cooldowns[e.target] or 0)>now then return nil,'protected' end
    if s.sequence>=1000000000 then return nil,'sequence_exhausted' end
    local n=copy(s);n.sequence=n.sequence+1
    local token=s.boot..':'..n.sequence
    n.captives[e.target]={token=token,hunter=e.hunter,target=e.target,mission=e.mission,
        started=now,deadline=now+self.limit,escapeAt=now+self.escapeDelay,channel=0}
    n.hunters[e.hunter]=e.target
    return n,token
end
function P:release(s,target,token,now,reason)
    local r=s and s.captives[target]
    if not r or r.token~=token or not integer(now) or not
        ({expired=true,escaped=true,disconnected=true,invalidated=true,delivered=true})[reason] then return nil end
    local n=copy(s);n.captives[target]=nil;n.hunters[r.hunter]=nil
    n.cooldowns[target]=now+self.recaptureDelay
    return n,reason
end
function P:refresh(s,target,token,e,now)
    local r=s and s.captives[target]
    if not r or r.token~=token or not integer(now) or type(e)~='table' then return nil,'stale' end
    -- Fail closed on missing evidence; no offline custody or cross-zone dragging.
    if e.targetOnline~=true or e.hunterOnline~=true then return self:release(s,target,token,now,'disconnected') end
    if now>=r.deadline then return self:release(s,target,token,now,'expired') end
    if e.sameZone~=true or e.missionValid~=true or e.targetAlive~=true or
        e.hunterReady~=true or e.escortInRange~=true then return self:release(s,target,token,now,'invalidated') end
    return copy(s),'active'
end
function P:escape(s,target,token,now)
    local r=s and s.captives[target]
    if not r or r.token~=token or not integer(now) or now>=r.deadline then return nil,'stale' end
    if now<r.escapeAt then return nil,'cooldown' end
    if r.channel~=0 then return nil,'already_attempting' end
    local n=copy(s);n.captives[target].channel=now+self.escapeChannel
    return n,'channeling'
end
function P:finishEscape(s,target,token,now,uninterrupted)
    local r=s and s.captives[target]
    if not r or r.token~=token or not integer(now) or r.channel==0 or now<r.channel then return nil,'not_ready' end
    if now>=r.deadline then return self:release(s,target,token,now,'expired') end
    if uninterrupted==true then return self:release(s,target,token,now,'escaped') end
    local n=copy(s);n.captives[target].channel=0;n.captives[target].escapeAt=now+self.retryDelay
    return n,'interrupted'
end
function P:delivery(s,target,token,e,now)
    local n,status=self:refresh(s,target,token,e,now)
    if not n or status~='active' then return n,status end
    local r=n.captives[target]
    if e.transportValid~=true or e.transportInRange~=true or e.hunter~=r.hunter or e.mission~=r.mission then
        return nil,'invalid_transport'
    end
    -- This is a settlement intent, never a reward or release. Native settlement
    -- must atomically consume the real bounty before acknowledging delivery.
    return n,{token=token,hunter=r.hunter,target=target,mission=r.mission}
end
function P:prune(s,now)
    if not integer(now) then return nil end
    local n=copy(s)
    for target,deadline in pairs(n.cooldowns) do if now>=deadline then n.cooldowns[target]=nil end end
    for target,r in pairs(n.captives) do
        if now>=r.deadline then n=self:release(n,target,r.token,now,'expired') end
    end
    return n
end
return P
