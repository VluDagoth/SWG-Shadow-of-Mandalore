-- Pure Hunter's Guild rules. Keep thresholds aligned with VluHunterPolicy.h.
local P={}
P.ranks={"Licensed Hunter","Veteran Hunter","Elite Hunter","Master Tracker","Apex Predator"}
P.thresholds={0,250,1000,2500,5000}
P.specializations={"Pursuer","Enforcer","Executioner"}
P.techniques={
    {name="Breach Shot",command="breachshot",rank=1},
    {name="Neural Disruptor",command="neuraldisruptor",rank=2},
    {name="Concussion Rocket",command="concussionrocket",rank=2},
    {name="Capture Cable",command="capturecable",rank=1},
    {name="Countermeasure Burst",command="countermeasureburst",rank=1},
    {name="Adaptive Shield",command="adaptiveshield",rank=3},
    {name="Execution Protocol",command="executionprotocol",rank=5},
}
function P.integer(n,lo,hi)
    return type(n)=="number" and n==math.floor(n) and n>=lo and n<=hi
end
function P.number(raw,default,maximum)
    if raw==nil or raw=="" then return default end
    if type(raw)~="string" or #raw>12 or not raw:match("^%d+$") then return nil end
    local n=tonumber(raw)
    if not P.integer(n,0,maximum or 999999999999) then return nil end
    return n
end
function P.rank(rep)
    if not P.integer(rep,0,10000) then return 0 end
    for i=5,1,-1 do if rep>=P.thresholds[i] then return i end end
end
function P.slots(rank)
    if not P.integer(rank,1,5) then return 0 end
    return rank>=4 and 4 or rank>=2 and 3 or 2
end
function P.loadout(rank,slots)
    if P.slots(rank)==0 or type(slots)~="table" then return false end
    local used={}
    for i=1,4 do
        local t=slots[i]
        if not P.integer(t,0,7) then return false end
        if t~=0 then
            if i>P.slots(rank) or used[t] or P.techniques[t].rank>rank then return false end
            used[t]=true
        end
    end
    return true
end
return P
