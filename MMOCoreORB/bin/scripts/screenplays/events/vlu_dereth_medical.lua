VluDerethMedical = ScreenPlay:new {
    planet = "tatooine",
    terminalTemplate = "object/tangible/terminal/vlu_medical_services.iff",
    sites = {
        -- Lower front wall, left of the ramp in the owner's reference.
        {name = "crafting_hall", buildingID = 562949974784478,
         template = "object/building/player/player_guildhall_tatooine_style_02.iff",
         offsetX = -18, offsetY = 16.59166, offsetZ = -1.7, headingOffset = -90},
        -- Lower hospital front wall, beside the ramp in the owner's reference.
        {name = "hospital", buildingID = 562949974784447,
         template = "object/building/player/city/hospital_tatooine.iff",
         offsetX = 6.5, offsetY = 11.52753, offsetZ = -1.7, headingOffset = -90},
    },
}
registerScreenPlay("VluDerethMedical", true)

function VluDerethMedical:start()
    if not isZoneEnabled(self.planet) then return end
    for i = 1, #self.sites do self:spawnTerminal(nil, tostring(i) .. ":0") end
end

function VluDerethMedical:spawnTerminal(pUnused, args)
    local index, attempt = string.match(args or "", "^(%d+):(%d+)$")
    local site = index ~= nil and self.sites[tonumber(index)] or nil
    if site == nil or site.buildingID == 0 then return 0 end
    local key = "VluDerethMedical:" .. site.name
    local currentID = readData(key)
    if currentID ~= 0 and getSceneObject(currentID) ~= nil then return 0 end
    local pHall = getSceneObject(site.buildingID)
    local zone = pHall ~= nil and SceneObject(pHall):getZoneName() or ""
    if pHall == nil or zone == nil or zone == "" then
        attempt = tonumber(attempt)
        if attempt < 20 then
            createEvent(15000, "VluDerethMedical", "spawnTerminal", nil, index .. ":" .. tostring(attempt + 1))
        else
            print("VluDerethMedical: ERROR building unavailable for " .. site.name)
        end
        return 0
    end
    local hall = SceneObject(pHall)
    if hall:getZoneName() ~= self.planet or hall:getTemplateObjectPath() ~= site.template
            or hall:getParentID() ~= 0 then
        print("VluDerethMedical: ERROR building identity check failed for " .. site.name)
        return 0
    end
    local heading = math.rad(hall:getDirectionAngle())
    local x = hall:getWorldPositionX() + site.offsetX * math.cos(heading) + site.offsetY * math.sin(heading)
    local y = hall:getWorldPositionY() - site.offsetX * math.sin(heading) + site.offsetY * math.cos(heading)
    -- Stock wall-terminal mesh floats 1.24778m above its origin. Its mount is
    -- native -X, not -Z. Match the measured lower wall and turn its face outward.
    local z = hall:getWorldPositionZ() + site.offsetZ
    local terminalHeading = heading + math.rad(site.headingOffset)
    local pTerminal = spawnSceneObject(self.planet, self.terminalTemplate, x, z, y, 0,
        math.cos(terminalHeading / 2), 0, math.sin(terminalHeading / 2), 0)
    if pTerminal == nil then
        print("VluDerethMedical: ERROR terminal spawn failed for " .. site.name)
        return 0
    end
    writeData(key, SceneObject(pTerminal):getObjectID())
    print("VluDerethMedical: terminal ready at " .. site.name .. " building " .. tostring(site.buildingID)
        .. " at " .. tostring(x) .. ", " .. tostring(z) .. ", " .. tostring(y))
    return 0
end
