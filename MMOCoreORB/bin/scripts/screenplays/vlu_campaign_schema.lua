-- Fail closed on corrupt/incompatible durable state; never silently reset it.
local S={}
local function number(v) return type(v)=='number' and v>=0 and v==math.floor(v) end
local function side(v) return v=='imperial' or v=='rebel' end
local function identity(v) return type(v)=='string' and v:match('^%d+$')~=nil end
local function map(v,check,limit)
    if type(v)~='table' then return false end
    local n=0
    for k,item in pairs(v) do n=n+1;if n>(limit or 2000) or not check(item,k) then return false end end
    return true
end
local function pair(v) return type(v)=='table' and number(v.imperial) and number(v.rebel) end
local function actor(v)
    return type(v)=='table' and identity(v.id) and number(v.expires)
end
function S.valid(v,account)
    if type(v)~='table' or v.version~=1 then return false end
    if account~='0' then
        if v.account~=account or not side(v.faction) then return false end
        for _,key in ipairs({'joinedAt','total','finales','day','points','lastSequence'}) do
            if not number(v[key]) then return false end
        end
        return v.points<=2000 and v.total<=2000000000
    end
    for _,key in ipairs({'epoch','season','sequence','nextConvoy','nextTick'}) do
        if not number(v[key]) then return false end
    end
    if not pair(v.scores) or not pair(v.supplies) or v.supplies.imperial>3 or v.supplies.rebel>3 then return false end
    if not map(v.objectives,function(value,key)
        return (key=='camp' or key=='communications' or key=='shield' or key=='depot') and side(value)
    end,4) then return false end
    if not map(v.capture,number,8) or not map(v.defense,number) then return false end
    if not map(v.history,function(value,key)return identity(key) and pair(value) end,12) then return false end
    if not map(v.actors,function(value,key)
        return side(key) and actor(value) and map(value.escorts,function(n,k)return identity(k) and number(n) end)
    end,2) then return false end
    if v.boss~=nil and (not actor(v.boss) or not side(v.boss.side)) then return false end
    if v.finaleCompleted~=nil and not number(v.finaleCompleted) then return false end
    if not map(v.contracts,function(c,key)
        return identity(key) and type(c)=='table' and side(c.side) and number(c.started)
            and number(c.expires) and number(c.nextAllowed)
            and ({smuggle=true,intelligence=true,officer=true,sabotage=true,completed=true})[c.kind]==true
    end,1000) then return false end
    return map(v.outbox,function(entry,key)
        return identity(key) and tonumber(key)<=v.sequence and type(entry)=='table' and number(entry.at)
            and map(entry.recipients,function(r,a)
                return identity(a) and type(r)=='table' and identity(r.character) and side(r.faction)
                    and number(r.points) and r.points<=250
                    and ({capture=true,defend=true,ambush=true,escort=true,finale=true,support=true,
                        smuggle=true,intelligence=true,officer=true,sabotage=true})[r.kind]==true
            end)
    end,1000)
end
return S
