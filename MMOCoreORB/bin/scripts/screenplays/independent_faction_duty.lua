-- Independent duty is separate from the GCW faction and from earned membership.
local M = VluFactionMembership
local record = "VluFactionMembership"
local labels = {death_watch = "Death Watch", black_sun = "Black Sun"}
M.serviceRanks = {1, 5, 10, 15} -- existing equipment and field-service thresholds

function M.rankAt(rows, merit)
    for i = #rows, 2, -1 do
        if merit >= rows[i][1] then return i end
    end
    return 1
end

local function value(p, key)
    return readScreenPlayData(p, record, key) or ""
end

local function say(p, text)
    CreatureObject(p):sendSystemMessage(text)
end

function M:dutyReport(p, faction)
    local rows, provider, points
    if faction == "death_watch" then
        rows, provider, points = VluDeathWatchData.ranks, VluDeathWatch, "honor"
    else
        rows, provider, points = VluBlackSunData.ranks, VluBlackSun, "merit"
    end
    local merit = provider:value(p, "merit")
    local rank = self.rankAt(rows, merit)
    local nextRank = rows[rank+1]
    local text = string.format("%s — %s, rank %d of %d. %d %s.", labels[faction], rows[rank][2], rank, #rows, merit, points)
    if nextRank then text = text .. string.format(" %s requires %d %s.", nextRank[2], nextRank[1], points) end
    local side = value(p, "declaredSide")
    text = text .. (side == faction and " Overt." or " Covert.")
    if labels[side] and side ~= faction then
        text = text .. " You are declared for "..labels[side]..". Stand down with their recruiter before switching sides."
    end
    local target, deadline = value(p, "pendingDuty"):match("^(%a[%a_]*):(%d+)$")
    if target then
        text = text .. string.format(" Pending duty: %s, %d seconds remaining.", labels[target] or "covert", math.max(0, tonumber(deadline)-os.time()))
    end
    return text
end

function M:canResignDuty(p, faction)
    local pending = value(p, "pendingDuty"):match("^([%a_]+):")
    return value(p, "declaredSide") ~= faction and pending ~= faction
end

function M:requestDuty(p, npc, faction, overt)
    if not self:canUse(p, npc, faction) or not self:isMember(p, faction) then return end
    if value(p, "pendingDuty") ~= "" then return say(p, "A change of duty is already in progress.") end
    local side = value(p, "declaredSide")
    if overt and side ~= "" then
        return say(p, side == faction and "You are already overt for this faction." or "Return to covert duty with your current faction first.")
    end
    if not overt and side ~= faction then return say(p, "You are already covert for this faction.") end
    local delay = overt and 30 or 300
    local target = overt and faction or "covert"
    local ticket = target .. ":" .. (os.time()+delay)
    writeScreenPlayData(p, record, "pendingDuty", ticket)
    createEvent(delay*1000, record, "completeDuty", p, ticket)
    say(p, string.format("%s duty begins in %d seconds, once you are out of combat.", overt and "Overt" or "Covert", delay))
end

function M:completeDuty(p, ticket)
    if not p or ticket == "" or value(p, "pendingDuty") ~= ticket then return end
    local target, deadline = ticket:match("^([%a_]+):(%d+)$")
    local side = value(p, "declaredSide")
    local declaring = labels[target] and side == "" and self:isMember(p, target)
    local standingDown = target == "covert" and labels[side]
    if not deadline or not (declaring or standingDown) then
        writeScreenPlayData(p, record, "pendingDuty", "")
        return
    end
    local remaining = tonumber(deadline)-os.time()
    if remaining > 0 then
        createEvent(remaining*1000, record, "completeDuty", p, ticket)
        return
    end
    if CreatureObject(p):isInCombat() or CreatureObject(p):isIncapacitated() or CreatureObject(p):isDead() then
        createEvent(10000, record, "completeDuty", p, ticket)
        return
    end
    writeScreenPlayData(p, record, "declaredSide", declaring and target or "")
    writeScreenPlayData(p, record, "pendingDuty", "")
    CreatureObject(p):refreshDeathWatchMembership()
    say(p, declaring and ("You are now overt for "..labels[target]..". Overt members of the rival faction can attack you.") or
        ("You are now covert for "..labels[side].."."))
end

function M:resumeDuty(p)
    local ticket = value(p, "pendingDuty")
    if ticket ~= "" then self:completeDuty(p, ticket) end
end

-- The player radial validates visibility, cell and distance at selection time.
function M:readInsignia(viewer, target)
    local faction = value(target, "declaredSide")
    if not labels[faction] or not self:isMember(target, faction) then return end
    local provider = faction == "death_watch" and VluDeathWatch or VluBlackSun
    local rows = faction == "death_watch" and VluDeathWatchData.ranks or VluBlackSunData.ranks
    local rank = provider:rank(target)
    say(viewer, string.format("%s insignia — %s, rank %d of %d. Overt.", labels[faction], rows[rank][2], rank, #rows))
end
