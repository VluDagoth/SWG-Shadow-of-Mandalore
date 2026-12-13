-- Timed ceremonial visits, using the existing city landing pads and actors.
VluCityVisits = ScreenPlay:new {
    interval = 2 * 60 * 60,
    duration = 10 * 60,
    locations = {
        {planet="corellia", x=-148, z=28, y=-4715, angle=179, delay=20*60,
         shuttle="object/creature/npc/theme_park/player_shuttle2.iff",
         closed=PRONE, opened=UPRIGHT,
         actors={"leia_organa_city_control", "luke_skywalker_city_control"},
         greetings={"The Rebellion stands with those who seek freedom. Thank you, Coronet.",
                    "May the Force be with you. Stay strong, and look after one another."}},
        {planet="tatooine", x=-1282, z=12, y=-3584, angle=180, delay=30*60,
         shuttle="object/creature/npc/theme_park/lambda_shuttle.iff",
         closed=UPRIGHT, opened=PRONE,
         actors={"darth_vader_city_control"},
         greetings={"Citizens of Bestine. The Empire expects your loyalty."}},
    },
}
registerScreenPlay("VluCityVisits", true)

function VluCityVisits:key(i, suffix)
    return "VluCityVisits:" .. i .. ":" .. suffix
end

function VluCityVisits:start()
    if readData("VluCityVisits:started") == 1 then return end
    writeData("VluCityVisits:started", 1)
    for i, loc in ipairs(self.locations) do
        writeData(self:key(i, "next"), os.time() + loc.delay)
    end
    createEvent(60000, "VluCityVisits", "tick", nil, "")
    print("Vlu city visits: Coronet and Bestine schedules ready.")
end

function VluCityVisits:removeOwned(i, slot)
    local key = self:key(i, slot)
    local object = getSceneObject(readData(key))
    if object ~= nil then SceneObject(object):destroyObjectFromWorld() end
    deleteData(key)
end

function VluCityVisits:finish(i)
    for n=1,#self.locations[i].actors do self:removeOwned(i, "actor"..n) end
    self:removeOwned(i, "shuttle")
    writeData(self:key(i, "phase"), 0)
    writeData(self:key(i, "next"), os.time() + self.interval)
end

function VluCityVisits:arrive(i)
    local loc = self.locations[i]
    local ship = spawnSceneObject(loc.planet, loc.shuttle, loc.x, loc.z, loc.y, 0, math.rad(loc.angle))
    if ship == nil then self:finish(i); return end
    writeData(self:key(i, "shuttle"), SceneObject(ship):getObjectID())
    CreatureObject(ship):setPosture(loc.closed)
    writeData(self:key(i, "phase"), 1)
    writeData(self:key(i, "next"), os.time() + 60)
end

function VluCityVisits:disembark(i, ship)
    local loc = self.locations[i]
    CreatureObject(ship):setPosture(loc.opened)
    for n, template in ipairs(loc.actors) do
        local actor = spawnMobile(loc.planet, template, 0, loc.x+(n-1)*3, loc.z, loc.y-18, loc.angle, 0)
        if actor == nil then self:finish(i); return end
        writeData(self:key(i, "actor"..n), SceneObject(actor):getObjectID())
        AiAgent(actor):setAiTemplate("idlewait")
        CreatureObject(actor):setPvpStatusBitmask(0)
    end
    -- Announce only after all requested actors have spawned successfully.
    for n, greeting in ipairs(loc.greetings) do
        local actor = getSceneObject(readData(self:key(i, "actor"..n)))
        if actor ~= nil then spatialChat(actor, greeting) end
    end
    writeData(self:key(i, "phase"), 2)
    writeData(self:key(i, "next"), os.time() + self.duration)
end

function VluCityVisits:tick()
    for i, loc in ipairs(self.locations) do
        if os.time() >= readData(self:key(i, "next")) then
            local phase = readData(self:key(i, "phase"))
            local ship = getSceneObject(readData(self:key(i, "shuttle")))
            if not isZoneEnabled(loc.planet) then
                self:finish(i)
            elseif phase == 0 then
                self:arrive(i)
            elseif ship == nil then
                self:finish(i)
            elseif phase == 1 then
                self:disembark(i, ship)
            elseif phase == 2 then
                for n=1,#loc.actors do self:removeOwned(i, "actor"..n) end
                CreatureObject(ship):setPosture(loc.closed)
                writeData(self:key(i, "phase"), 3)
                writeData(self:key(i, "next"), os.time()+60)
            else
                self:finish(i)
            end
        end
    end
    createEvent(60000, "VluCityVisits", "tick", nil, "")
end
