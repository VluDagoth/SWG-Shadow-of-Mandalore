TatooineCavePoiMarkersScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
}

registerScreenPlay("TatooineCavePoiMarkersScreenPlay", true)

function TatooineCavePoiMarkersScreenPlay:start()
	if not isZoneEnabled("tatooine") then
		return
	end

	-- The invisible active areas register the existing cave entrances with the
	-- planetary map without spawning replacement cave geometry.
	spawnActiveArea("tatooine", "object/tatooine_squill_cave_poi_marker.iff", 38.6493, 155.936, -113.431, 1, 0)
	spawnActiveArea("tatooine", "object/tatooine_sennex_cave_poi_marker.iff", 6543.77, 115.412, -1293.96, 1, 0)
end
