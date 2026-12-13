-- Hunter-specific trail pressure. Never changes ambient populations, pets or
-- quest bosses; the journal commits pressure alongside successful hunt rewards.
local E={maximum=4,recoverySeconds=7200,species={"rancor","gurreck","dewback"}}
function E.pressure(record,now)
    if not record then return 0 end
    return math.max(0,record.pressure-math.floor(math.max(0,now-record.at)/E.recoverySeconds))
end
function E.completed(record,now)
    return {pressure=math.min(E.maximum,E.pressure(record,now)+2),at=now}
end
function E.profile(record,now)
    local pressure=E.pressure(record,now)
    return {pressure=pressure,species=E.species[1+((math.floor(now/86400)+pressure)%#E.species)],extra=pressure}
end
return E
