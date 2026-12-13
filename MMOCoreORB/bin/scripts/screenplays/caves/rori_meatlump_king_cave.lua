RoriMeatlumpKingCaveScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "RoriMeatlumpKingCaveScreenPlay"
}

registerScreenPlay("RoriMeatlumpKingCaveScreenPlay", true)

function RoriMeatlumpKingCaveScreenPlay:start()
	if (isZoneEnabled("rori")) then
		self:spawnCave()
	end
end

function RoriMeatlumpKingCaveScreenPlay:spawnCave()
	-- No waypoint or map marker is created: the entrance is concealed in Rori's
	-- remote northeastern ruins.
	local pCave = spawnSceneObject("rori", "object/building/general/cave_03_damprock.iff", 6684, 79.44, 6882, 0, math.rad(-72))

	if (pCave == nil) then
		printLuaError("RoriMeatlumpKingCaveScreenPlay: unable to spawn the cave building")
		return
	end

	-- The cave uses runtime cell IDs so it remains stable across databases and
	-- clean installs. Ordinary mobs and Protectors respawn within ten minutes;
	-- the world boss respawns in thirty minutes.
	-- Portal cell0 is exterior; use the actual interior cell IDs (r2 through r29).
	self:spawnInCell(pCave, 2, "rori_meatlump_initiate", 600, -22.5, -29.5, -33.0, 10)
	self:spawnInCell(pCave, 2, "rori_meatlump_initiate", 600, -12.1, -29.3, -38.3, 163)
	self:spawnInCell(pCave, 2, "rori_meatlump_outcast", 600, -17.3, -30.1, -40.2, 178)

	self:spawnInCell(pCave, 3, "rori_meatlump_initiate", 600, -56.0, -30.2, -38.4, -92)
	self:spawnInCell(pCave, 3, "rori_meatlump_outcast", 600, -44.1, -29.5, -40.7, -171)

	self:spawnInCell(pCave, 5, "rori_meatlump_initiate", 600, -73.4, -31.7, -60.2, -171)
	self:spawnInCell(pCave, 5, "rori_meatlump_outcast", 600, -80.3, -30.9, -43.5, 94)

	self:spawnInCell(pCave, 6, "rori_meatlump_initiate", 600, -108.4, -51.8, -62.6, 47)
	self:spawnInCell(pCave, 6, "rori_meatlump_outcast", 600, -118.9, -49.3, -59.4, 92)

	self:spawnInCell(pCave, 8, "rori_meatlump_initiate", 600, -151.7, -50.9, -40.3, -143)
	self:spawnInCell(pCave, 8, "rori_meatlump_outcast", 600, -154.7, -51.1, -41.8, 83)

	self:spawnInCell(pCave, 10, "rori_meatlump_initiate", 600, -175.6, -49.8, -66.4, 4)
	self:spawnInCell(pCave, 10, "rori_meatlump_outcast", 600, -160.7, -49.8, -72.9, 168)
	self:spawnInCell(pCave, 10, "rori_meatlump_outcast", 600, -163.0, -49.5, -83.0, 30)

	self:spawnInCell(pCave, 12, "rori_meatlump_initiate", 600, -159.4, -56.0, -119.0, 269)
	self:spawnInCell(pCave, 13, "rori_meatlump_outcast", 600, -129.5, -33.6, -69.0, 2)
	self:spawnInCell(pCave, 14, "rori_meatlump_initiate", 600, -84.7, -57.4, -42.7, 116)
	self:spawnInCell(pCave, 15, "rori_meatlump_outcast", 600, -101.5, -37.5, -48.8, 1)
	self:spawnInCell(pCave, 17, "rori_meatlump_initiate", 600, -107.2, -43.0, -13.7, 67)

	self:spawnInCell(pCave, 20, "rori_meatlump_initiate", 600, 14.5, -35.4, -77.6, 0)
	self:spawnInCell(pCave, 20, "rori_meatlump_outcast", 600, -12.7, -34.8, -65.0, 66)
	self:spawnInCell(pCave, 22, "rori_meatlump_outcast", 600, -18.8, -44.3, -103.0, 60)
	self:spawnInCell(pCave, 22, "rori_meatlump_initiate", 600, -62.5, -52.3, -115.3, 71)

	self:spawnInCell(pCave, 26, "rori_meatlump_initiate", 600, 5.6, -72.0, -113.8, 64)
	self:spawnInCell(pCave, 27, "rori_meatlump_outcast", 600, 40.5, -66.8, -63.1, 71)
	self:spawnInCell(pCave, 27, "rori_meatlump_initiate", 600, 35.3, -69.1, -104.5, 8)

	self:spawnInCell(pCave, 28, "rori_meatlump_protector", 600, -61.6, -65.7, -147.2, 2)
	self:spawnInCell(pCave, 28, "rori_meatlump_protector", 600, -65.3, -66.1, -164.8, 86)
	self:spawnInCell(pCave, 28, "rori_meatlump_outcast", 600, -51.9, -65.9, -198.9, 19)

	self:spawnInCell(pCave, 29, "rori_meatlump_protector", 600, -56.8, -65.4, -224.6, 17)
	self:spawnInCell(pCave, 29, "rori_meatlump_protector", 600, -65.1, -65.4, -225.9, 81)
	self:spawnInCell(pCave, 29, "rori_meatlump_king_world_boss", 1800, -52.4, -65.3, -229.2, 27)
end

function RoriMeatlumpKingCaveScreenPlay:spawnInCell(pCave, cellNumber, mobileTemplate, respawnTime, x, z, y, heading)
	local pCell = BuildingObject(pCave):getCell(cellNumber)

	if (pCell == nil) then
		printLuaError("RoriMeatlumpKingCaveScreenPlay: missing cave cell " .. cellNumber .. " for " .. mobileTemplate)
		return
	end

	spawnMobile("rori", mobileTemplate, respawnTime, x, z, y, heading, SceneObject(pCell):getObjectID())
end
