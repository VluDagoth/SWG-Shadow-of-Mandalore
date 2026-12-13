TatooineHolyShrubScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
}

registerScreenPlay("TatooineHolyShrubScreenPlay", true)

function TatooineHolyShrubScreenPlay:start()
	if isZoneEnabled("tatooine") then
		-- The oasis terrain is approximately 1.1 meters high. Keeping this object
		-- at 10 meters makes the shrub visibly and unmistakably airborne.
		spawnSceneObject("tatooine", "object/static/flora/flora_plant_tato_holy_shrub.iff", 6663.0, 10.0, 5455.0, 0, 0)
	end
end
