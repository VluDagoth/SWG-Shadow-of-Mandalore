VluLandmarkDefenders=ScreenPlay:new {screenplayName="VluLandmarkDefenders"}
registerScreenPlay("VluLandmarkDefenders",true)

-- Coordinates are outside landmark props. Urban pads and the wreck field use
-- their surveyed elevations. In open wilderness sample the local terrain.
local sites={
    mandalore={{"bone_stalker",1720,-1181},{"bone_stalker",1779,-1196},{"bone_matriarch",1731,-1201}},
    hutta={{"market_collector",-792,1462,80},{"market_collector",-790,1495,80},{"market_boss",-769,1470,80}},
    taanab={{"stone_poacher",235,-6198},{"stone_poacher",286,-6201},{"stone_huntmaster",267,-6215}},
    chandrila={{"garden_slicer",687,-2899,6},{"garden_slicer",701,-2879,6},{"garden_droid",683,-2867,6}},
    hoth={{"wreck_wampa",-128,-2070,0},{"wreck_wampa",-111,-2076,0},{"wreck_wampa_alpha",-83,-2077,0}}
}

function VluLandmarkDefenders:start()
    for planet, positions in pairs(sites) do
        if isZoneEnabled(planet) then
            for i, row in ipairs(positions) do
                local x,y,z=row[2],row[3],row[4]
                if z==nil then
                    local point=getSpawnPoint(planet,x,y,0,2,true)
                    if point then x,z,y=point[1],point[2],point[3] end
                end
                local mob
                if z~=nil then
                    mob=spawnMobile(planet,"vlu_landmark_"..row[1],i==3 and 1200 or 600,x,z,y,120*i,0)
                end
                if not mob then
                    printLuaError("Vlu landmark defender failed on "..planet.." at position "..i)
                    break
                end
                if i==3 then print("Vlu landmark defenders ready on "..planet) end
            end
        end
    end
end
