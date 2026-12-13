VluRareBossHunts = ScreenPlay:new {screenplayName="VluRareBossHunts"}
registerScreenPlay("VluRareBossHunts", true)

-- Planet, encounter, respawn seconds, x, height, y, heading, parent cell.
local sites = {
    {"yavin4", "luke", 1800, -5575.59, 87.861, 4903.66, -179, 0},
    {"yavin4", "vader", 1800, 5080.18, 79.4253, 306.668, 90, 0},
    {"yavin4", "grievous", 1800, -0.302274, 55, -13.3869, 0, 3465362},
    {"yavin4", "poggle", 3600, -53.1814, -34.3656, -345.459, 242, 1627819},
    {"dantooine", "revan", 1800, 94.1433, -76.1857, -75.7411, 267, 8535486},
    {"corellia", "revan_clone", 3600, 6741.61, 330.279, -5916.32, 267, 0},
    {"lok", "revan_decoy", 3600, -1959, 12, -3075.66, 0, 0},
    {"lok", "boba", 1800, 0.3, 0.12, -3, 275, 568759},
    {"endor", "chewbacca", 1800, 1425.07, 1, -3270.31, 356, 0},
    {"endor", "leia", 3600, 4517, 0, -2398, 160, 0},
    {"naboo", "emperor", 1800, -11.2435, 21, -236.361, 0, 1688884},
    {"corellia", "emperor_projection", 3600, -22.9587, 1.6, -15.4342, 358, 1935828},
    {"lok", "necrosis", 1800, -3.0, -23, 283, 170, 9686015},
    {"tatooine", "ig88", 1800, -3286.7, 0.0, -4765.7, 169, 0},
    {"tatooine", "tusken_king", 1800, -3950, 0, 6190, 90, 0},
    {"talus", "durge", 3600, 4965.16, 450, -5982, -21, 0},
    {"dantooine", "cinderclaw", 2700, 193.557, -66.871, -101.828, -105.995, 8535546},
    {"dantooine", "dark_overlord", 2700, 93.7596, -46.3076, -146.447, 354, 8535548},
    {"talus", "sheldon", 3600, -4743.67, 4.16993, -4613.93, 41, 0},
    {"lok", "sher_kar", 3600, 2963.31, 290, -4696.46, 286.282, 0},
    {"dantooine", "janta_chieftain", 1800, -90.7565, -100.897, -99.4075, -178, 529333},
    {"yavin4", "elder_acklay", 1800, 120.2, -33.9, -330.6, -33, 1627823},
    {"yavin4", "fire_spider", 1800, -135.9, -20.981, -111.787, 79, 1627793},
    {"corellia", "han", 3600, -5130, 0, -2470, 185, 0},
    {"lok", "cww8", 7200, 3450, 0, 2350, 90, 0},
    {"lok", "hk47", 3600, 3100, 0, -4510, 200, 0},
    {"lok", "hk77", 3600, 2810, 0, -4550, 0, 0},
    {"dathomir", "snoke", 3600, 5100, 0, 750, 0, 0},
    {"dathomir", "master_kah", 3600, 4900, 0, 630, 90, 0},
    {"naboo", "royal_guard", 1800, -11.3873, 27, -202.743, 178, 1688883},
    {"naboo", "royal_guard", 1800, -5.57623, 27, -202.818, 166, 1688883},
    {"lok", "clan_guard", 1800, 3645.13, 1, 2198.08, -174, 0},
    {"lok", "clan_guard", 1800, 3633.67, 1, 2201.54, -171, 0},
    {"endor", "gondula_shaman", 1200, 1418.2, 1, -3164, -6, 0},
    {"endor", "gondula_shaman", 1200, 1486.1, 1, -3266.6, 87, 0},
    {"endor", "gondula_shaman", 1200, 1486.1, 1, -3273.3, 81, 0},
    {"endor", "gondula_shaman", 1801, 1413.7, 1, -3278.9, 62, 0},
    {"endor", "gondula_shaman", 1800, 1435.13, 1, -3261.81, 264, 0},
    {"endor", "gondula_matriarch", 1805, 1426.42, 1, -3270.41, 357, 0},
    {"endor", "gondula_matriarch", 1799, 1429.74, 1.99609, -3277.29, 320, 0},
}

function VluRareBossHunts:start()
    for _, site in ipairs(sites) do
        local planet, id, seconds = site[1], site[2], site[3]
        local x, z, y, heading, cell = site[4], site[5], site[6], site[7], site[8]
        if isZoneEnabled(planet) then
            local ready = true
            if cell == 0 then
                local point = getSpawnPoint(planet, x, y, 0, 2, true)
                ready = point ~= nil
                if ready then x, z, y = point[1], point[2], point[3] end
            else
                ready = getSceneObject(cell) ~= nil
            end
            local mob = ready and spawnMobile(planet, "vlu_rare_hunt_" .. id, seconds, x, z, y, heading, cell)
            if mob then
                local actor = CreatureObject(mob)
                print("Vlu rare hunt ready " .. id .. " on " .. planet .. " level " .. actor:getLevel() .. " health " .. actor:getMaxHAM(0))
            else
                printLuaError("Unable to place boss hunt " .. id .. " on " .. planet)
            end
        end
    end
end
