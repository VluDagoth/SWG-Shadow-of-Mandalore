-- Read-only projections of validated adventure records. This module never
-- starts an activity, changes a reward, or treats displayed eligibility as consent.
local Notoriety=dofile("scripts/screenplays/vlu_living_notoriety.lua")
local Fields=dofile("scripts/screenplays/vlu_journal_field_objects.lua")
local M={pageSize=10}
function M.entries(catalogue,journal,query,page)
    if type(catalogue)~="table" or type(catalogue.routes)~="table" or type(journal)~="table" then
        return nil,"unavailable"
    end
    query=type(query)=="string" and query:sub(1,80):lower() or ""
    page=tonumber(page) or 1
    if page~=page or page~=math.floor(page) or page<1 or page>1000 then return nil,"page" end
    local rows={}
    for key,route in pairs(catalogue.routes) do
        if route.name:lower():find(query,1,true) then
            rows[#rows+1]={id=key,name=route.name,completed=(journal.completed or {})[key] or 0,
                active=journal.active and journal.active.route==key or false,pvp=route.pvp==true}
        end
    end
    table.sort(rows,function(a,b) if a.name==b.name then return a.id<b.id end return a.name<b.name end)
    local pages=math.max(1,math.ceil(#rows/M.pageSize))
    page=math.min(page,pages)
    local visible={}
    for i=(page-1)*M.pageSize+1,math.min(page*M.pageSize,#rows) do visible[#visible+1]=rows[i] end
    return {rows=visible,page=page,pages=pages,total=#rows,query=query}
end
function M.detail(catalogue,journal,key,now)
    local route=catalogue.routes[key]
    if not route or type(journal)~="table" or type(now)~="number" or now~=now then return nil end
    local lines={route.name,"Completion count: "..((journal.completed or {})[key] or 0),
        route.convoy and "Completion reward: up to eight expedition tokens, based on cargo" or
        "Completion reward: "..route.tokens.." expedition tokens",
        "Time limit: "..math.floor(route.duration/60).." minutes",
        "Repeat cooldown: "..math.floor(route.cooldown/60).." minutes",
        route.pvp and "PvP: explicit acceptance and overt faction status required" or "PvP: not required by this activity"}
    if key=="nemesis" then
        local profile=Notoriety.profile(journal)
        lines[#lines+1]="Rival: "..profile.name.." ("..profile.faction..")"
        lines[#lines+1]="Recorded raids: "..profile.raids.." | Rival victories: "..profile.encounters
        lines[#lines+1]="Threat tier: "..profile.tier.."/10 | Command escorts: "..profile.escorts
        lines[#lines+1]="After two raids, pursuit can begin automatically in eligible wilderness when no other expedition is active. Rival attempts have at least a one-hour repeat cooldown."
        lines[#lines+1]="Raid history strengthens the response; notoriety does not grant player attack rights."
    end
    if route.convoy then
        lines[#lines+1]="Reward: two tokens per surviving delivered cargo unit (escort) or seized unit (ambush), up to eight. No reward for destroyed cargo."
        lines[#lines+1]="Imperial, Rebel, Black Sun and Death Watch manifests rotate daily. Follow the actual moving transport; attacks do not alter player PvP permissions."
    end
    if route.complications then lines[#lines+1]="An unexpected complication may award four additional tokens on successful extraction." end
    if route.membership then lines[#lines+1]="Membership: "..(route.membership=="death_watch" and "Death Watch" or "Black Sun") end
    if route.guild then lines[#lines+1]="Requires a player guild and an eligible expedition crew" end
    for _,dependency in ipairs(route.requires or {}) do
        lines[#lines+1]="Required completion: "..catalogue.routes[dependency].name
    end
    if route.requiresAny then
        local names={};for _,dependency in ipairs(route.requiresAny) do names[#names+1]=catalogue.routes[dependency].name end
        lines[#lines+1]="Complete at least one: "..table.concat(names,"; ")
    end
    local remaining=math.max(0,((journal.cooldowns or {})[key] or 0)-now)
    if remaining>0 then lines[#lines+1]="Cooldown remaining: "..math.ceil(remaining/60).." minutes" end
    if route.collection then
        lines[#lines+1]="Collection: "..(((journal.collections or {})[route.collection]==1) and "earned" or "not yet earned")
    end
    local active=journal.active
    if active and active.route==key then
        local labels={blackout="Power failure",captives="Escaped captive",rivals="Rival treasure hunters",evacuation="Timed evacuation"}
        if active.complication then lines[#lines+1]="Complication: "..(labels[active.complication] or "Unknown") end
        local stage=route.stages[active.stage]
        if not stage then return nil end
        lines[#lines+1]="Current objective ("..active.stage.."/"..#route.stages.."): "..stage.name
        lines[#lines+1]="Look for "..Fields[key][active.stage].name.."."
        if stage.kills then lines[#lines+1]="Defeated: "..math.min(active.kills or 0,stage.kills).."/"..stage.kills end
        lines[#lines+1]=active.deadline<=now and "Time limit expired; check expedition recovery" or
            "Time remaining: "..math.ceil((active.deadline-now)/60).." minutes"
    else
        lines[#lines+1]="Objectives:"
        for n,stage in ipairs(route.stages) do lines[#lines+1]=n..". "..stage.name.." ("..Fields[key][n].name..")" end
    end
    lines[#lines+1]="Admission requirements are checked again when you begin."
    return table.concat(lines,"\n")
end
return M
