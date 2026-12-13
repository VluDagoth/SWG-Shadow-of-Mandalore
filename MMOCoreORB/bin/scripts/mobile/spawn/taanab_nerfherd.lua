taanab_nerfherd = {

	lairSpawns = {
		
		{
			lairTemplateName = "taanab_great_nerf_herd",
			spawnLimit = -1,
			minDifficulty = 24,
			maxDifficulty = 30,
			numberToSpawn = 0,
			weighting = 95,
			size = 95
		},
		
	}
}

-- Taanab is a high-level adventure planet; other planet groups are unchanged.
for _, encounter in ipairs(taanab_nerfherd.lairSpawns) do
	encounter.minDifficulty = 150
	encounter.maxDifficulty = 200
	if string.find(encounter.lairTemplateName, "norulac", 1, true) then
		encounter.minDifficulty = 200
		encounter.maxDifficulty = 250
	end
end

addSpawnGroup("taanab_nerfherd", taanab_nerfherd);
