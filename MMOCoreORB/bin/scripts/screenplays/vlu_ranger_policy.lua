local P={}
function P.new()
    return {version=1,reputation=0,marks=0,day=0,attempts=0,fieldMarks=0,
        route=0,stage=0,specimens=0,started=0,expires=0,ready=0,waypoint=0,pending=""}
end
function P.valid(s)
    if type(s)~="table" or s.version~=1 or type(s.pending)~="string" or #s.pending>80 then return false end
    for _,k in ipairs({"reputation","marks","day","attempts","fieldMarks","route","stage","specimens","started","expires","ready","waypoint"}) do
        local n=s[k]
        if type(n)~="number" or n~=math.floor(n) or n<0 or n>9007199254740000 then return false end
    end
    return s.route<=3 and s.stage<=3 and s.specimens<=3 and s.attempts<=4 and s.fieldMarks<=20
end
function P.day(s,now)
    local day=math.floor(now/86400)
    if day~=s.day then s.day=day;s.attempts=0;s.fieldMarks=0 end
end
function P.accept(s,row,now)
    if s.pending~="" then return false,"A transaction needs staff reconciliation." end
    if s.route~=0 then return false,"Complete or abandon your current expedition first." end
    if s.attempts>=4 then return false,"Four expedition attempts per UTC day are allowed." end
    if now<s.ready then return false,"Wait ten minutes between expedition attempts." end
    if s.reputation<row.reputation then return false,"More expedition reputation is required." end
    return true
end
function P.complete(s,row,now)
    return s.pending=="" and s.route>0 and s.stage==3 and s.specimens>=row.specimens
        and now>=s.started+180 and now<s.expires
end
return P
