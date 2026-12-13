-- Data-only decisions shared with regression tests. Never executes saved code.
local P={}
function P.heat(value,last,now)
    return math.max(0,math.min(100,value)-math.max(0,math.floor((now-last)/600))*5)
end
function P.canAccept(s,row,now,day)
    if s.pending~="" then return false,"A previous transaction needs reconciliation; nothing further was charged." end
    if s.phase~="idle" then return false,"Finish or cancel your active contract first." end
    if s.ready>now then return false,"Your contacts need ten minutes between attempts." end
    if s.day==day and s.count>=4 then return false,"Your four attempts for this UTC day are used." end
    if s.reputation<row.reputation then return false,"This route requires "..row.reputation.." reputation." end
    return true
end
function P.valid(s)
    if type(s)~="table" or s.version~=1 or type(s.pending)~="string" or type(s.crew)~="table" or type(s.mobs)~="table" then return false end
    local phases={idle=true,transit=true,fight=true,delivery=true}
    if not phases[s.phase] then return false end
    for _,key in ipairs({"reputation","marks","heat","heatAt","ready","day","count","generation","contract","source","destination","started","expires","wave","inspection","contestedUntil","slice","bonus"}) do
        local n=s[key]
        if type(n)~="number" or n~=math.floor(n) or n<0 or n>9007199254740000 then return false end
    end
    for _,map in ipairs({s.crew,s.mobs}) do
        local count=0
        for k,v in pairs(map) do
            count=count+1
            if type(k)~="string" or not k:match("^[1-9]%d*$") or #k>20 or v~=true or count>16 then return false end
        end
    end
    if s.phase~="idle" then
        local x,y=tonumber(s.x),tonumber(s.y)
        if not x or not y or x~=x or y~=y or math.abs(x)>8000 or math.abs(y)>8000 or s.contract<1 or s.source<1 or s.destination<1 then return false end
    end
    return s.inspection<=3 and s.heat<=100 and s.count<=4 and s.wave<=2 and s.contract<=6 and s.source<=4 and s.destination<=4 and s.slice<=3 and s.bonus<=1
end
function P.new(now)
    return {version=1,pending="",phase="idle",reputation=0,marks=0,heat=0,heatAt=now,
        ready=0,day=0,count=0,generation=0,contract=0,source=0,destination=0,started=0,
        expires=0,wave=0,inspection=0,contestedUntil=0,slice=0,bonus=0,crew={},mobs={}}
end
-- Called with server-observed profession and a server-generated roll. The saved
-- inspection state seals either success (2) or hostile inspection (3) for this run.
function P.inspection(s,choice,master,roll)
    if not P.valid(s) or s.pending~="" or s.phase~="transit" or s.wave~=0 or s.inspection~=1 or
        (choice~="bluff" and choice~="conceal" and choice~="fight") or
        type(master)~="boolean" or type(roll)~="number" or roll~=math.floor(roll) or roll<1 or roll>100 then return nil end
    local chance=choice=="bluff" and (50+(master and 20 or 0)+math.min(10,math.floor(s.reputation/100))-math.floor(s.heat*.4)) or
        (65+(master and 15 or 0)-math.floor(s.heat*.3))
    chance=math.max(20,math.min(85,chance))
    local passed=choice~="fight" and roll<=chance
    return {inspection=passed and 2 or 3,heat=passed and s.heat or math.min(100,s.heat+10),passed=passed}
end
return P
