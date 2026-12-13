-- Derived exclusively from validated durable completion counts. No second ledger,
-- client-reported reputation, extra bounty or implicit PvP permission is created.
local N={}
local factions={
    {name="Shipment Recovery Directorate",hunter="Captain Veyra",routes={"boarding","prison_ship"}},
    {name="Vault Reclamation Office",hunter="Tarek Sorn",routes={"heist","treasury_vault"}},
    {name="Forge Retaliation Cell",hunter="Rusk Varr",routes={"finale","siege_foundry"}},
}
function N.isRaid(route)
    for _,f in ipairs(factions) do
        for _,key in ipairs(f.routes) do if key==route then return true end end
    end
    return false
end
function N.profile(j)
    local completed=j.completed or {}
    local raids,highest,dominant=0,0,nil
    for _,f in ipairs(factions) do
        local score=0
        for _,route in ipairs(f.routes) do score=score+(completed[route] or 0) end
        raids=raids+score
        if score>highest then highest=score;dominant=f end
    end
    local encounters=math.max(j.nemesis or 0,completed.nemesis or 0)
    local experience=math.max(encounters,math.min(9,math.floor(raids/2)))
    local tactics={"suppression","close_assault","reinforcement","disruption"}
    return {raids=raids,encounters=encounters,tier=math.min(10,experience+1),
        escorts=math.min(6,2+math.floor(experience/2)),tactic=tactics[1+(encounters+raids)%#tactics],
        name=dominant and dominant.hunter or "The Quiet Pursuer",
        faction=dominant and dominant.name or "Independent Recovery Network"}
end
return N
