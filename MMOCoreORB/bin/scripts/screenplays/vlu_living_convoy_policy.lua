-- Pure convoy accounting. Controllers supply server-observed movement and
-- destruction, not client coordinates. Reward intents require durable settlement.
local P={maxCargo=8,maxCrew=8,maxDuration=1800,stallSeconds=120}
local function int(n,max) return type(n)=='number' and n==math.floor(n) and n>=0 and n<=(max or 9007199254740000) end
local function id(s) return type(s)=='string' and #s<=20 and s:match('^[1-9]%d*$')~=nil end
local function copy(t) if type(t)~='table' then return t end;local n={};for k,v in pairs(t) do n[k]=copy(v) end;return n end
function P:new(token,faction,cargo,waypoints,now)
 if type(token)~='string' or #token<1 or #token>80 or not token:match('^[%w:_%-]+$') or
  not ({imperial=true,rebel=true,black_sun=true,death_watch=true})[faction] or
  not int(cargo,self.maxCargo) or cargo<1 or not int(waypoints,32) or waypoints<2 or not int(now) then return nil end
 local s={token=token,faction=faction,phase='forming',started=now,deadline=now+self.maxDuration,
  moved=now,waypoint=1,waypoints=waypoints,cargo={},crew={},result=false}
 for i=1,cargo do s.cargo[tostring(i)]='aboard' end
 return s
end
function P:join(s,actor,side,eligible,now)
 if not s or s.phase~='forming' or not id(actor) or not ({escort=true,raid=true})[side] or
  eligible~=true or not int(now) or now>=s.deadline or s.crew[actor] then return nil end
 local count=0;for _ in pairs(s.crew) do count=count+1 end;if count>=self.maxCrew then return nil end
 local n=copy(s);n.crew[actor]={side=side,contribution=0};return n
end
function P:depart(s,now)
 if not s or s.phase~='forming' or next(s.crew)==nil or not int(now) or now>=s.deadline then return nil end
 local n=copy(s);n.phase='moving';n.moved=now;return n
end
function P:arrive(s,index,observed,now)
 if not s or s.phase~='moving' or observed~=true or not int(now) or now<s.moved or
  now>=s.deadline or index~=s.waypoint+1 or index>s.waypoints then return nil end
 local n=copy(s);n.waypoint=index;n.moved=now
 if index==s.waypoints then
  for k,v in pairs(n.cargo) do if v=='aboard' then n.cargo[k]='delivered' end end
  n.phase='finished';n.result='arrived'
 end
 return n
end
function P:contribute(s,actor,verified,now)
 if not s or s.phase~='moving' or not s.crew[actor] or verified~=true or
  not int(now) or now>=s.deadline then return nil end
 local n=copy(s);n.crew[actor].contribution=math.min(100,n.crew[actor].contribution+1);return n
end
function P:cargoOutcome(s,key,outcome,actor,verified,now)
 if not s or s.phase~='moving' or s.cargo[key]~='aboard' or verified~=true or
  not int(now) or now>=s.deadline or not ({stolen=true,destroyed=true})[outcome] then return nil end
 if outcome=='stolen' and (not s.crew[actor] or s.crew[actor].side~='raid') then return nil end
 local n=copy(s);n.cargo[key]=outcome
 if outcome=='stolen' then n.crew[actor].contribution=math.min(100,n.crew[actor].contribution+1) end
 local aboard=false;for _,v in pairs(n.cargo) do if v=='aboard' then aboard=true end end
 if not aboard then n.phase='finished';n.result='cargo_lost' end
 return n
end
function P:tick(s,now)
 if not s or not int(now) or now<s.started then return nil end
 local n=copy(s)
 if n.phase~='finished' and (now>=n.deadline or (n.phase=='moving' and now-n.moved>=self.stallSeconds)) then
  n.phase='finished';n.result=now>=n.deadline and 'expired' or 'stalled'
  for k,v in pairs(n.cargo) do if v=='aboard' then n.cargo[k]='lost' end end
 end
 return n
end
function P:rewards(s)
 if not s or s.phase~='finished' then return nil end
 local counts={delivered=0,stolen=0}
 for _,v in pairs(s.cargo) do if counts[v] then counts[v]=counts[v]+1 end end
 local out={}
 for actor,c in pairs(s.crew) do
  local amount=c.side=='escort' and counts.delivered or counts.stolen
  if c.contribution>0 and amount>0 then
   out[actor]={receipt=s.token..':'..actor,tokens=2*amount,side=c.side}
  end
 end
 return out
end
return P
