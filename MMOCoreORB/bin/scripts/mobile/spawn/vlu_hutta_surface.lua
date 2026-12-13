local group = {lairSpawns = {}}
for _, entry in ipairs({
	{"vlu_hutta_chemilizard_pack", 300, 25},
	{"vlu_hutta_dragonsnake_pack", 325, 15},
	{"vlu_hutta_xuuva_pack", 300, 25},
	{"vlu_hutta_cartel_enforcer_pack", 350, 20},
}) do
	table.insert(group.lairSpawns, {
		lairTemplateName = entry[1], spawnLimit = -1,
		minDifficulty = entry[2], maxDifficulty = entry[2],
		numberToSpawn = 0, weighting = entry[3], size = 25,
	})
end
addSpawnGroup("vlu_hutta_surface", group)
