-- Only run after the paired world snapshot has loaded its native travel services.
VluFrontierSettlements = ScreenPlay:new {screenplayName="VluFrontierSettlements"}
registerScreenPlay("VluFrontierSettlements", true)
local residents = {
    ordmantell={"breaker","rat","brigand","hound"},
}
local planets = dofile("scripts/managers/planet_frontier_worlds.lua")

function VluFrontierSettlements:start()
    for name, species in pairs(residents) do
        if isZoneEnabled(name) then
            local world = planets[name]
            local landing = world.planetTravelPoints[1]
            local count = self:place(name, species[1], landing.x+18, landing.z, landing.y+15, 170)
            for index, site in ipairs(world.badgeAreas) do
                count = count + self:place(name, species[index+1], site[2]-18, landing.z+24, site[3]-12, 80)
            end
            print("Vlu frontier settlement " .. name .. " residents ready " .. count .. "/4")
        end
    end
end

function VluFrontierSettlements:place(planet,id,x,z,y,heading)
    if not spawnMobile(planet,"vlu_frontier_" .. id,600,x,z,y,heading,0) then
        printLuaError("Unable to place frontier resident " .. id .. " on " .. planet)
        return 0
    end
    return 1
end
