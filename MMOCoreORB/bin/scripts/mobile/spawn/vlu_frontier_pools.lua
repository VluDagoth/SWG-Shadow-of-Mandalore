local pools = {}
for _, row in ipairs(VluFrontierEncounters) do
	local name = "vlu_" .. row[2] .. "_" .. row[3]
	if pools[name] == nil then pools[name] = {lairSpawns = {}} end
	table.insert(pools[name].lairSpawns, {
		lairTemplateName = "vlu_frontier_" .. row[1],
		spawnLimit = -1, -- bounded by each dedicated area's total cap
		minDifficulty = 1, maxDifficulty = 1, -- preserves template level
		numberToSpawn = 0, weighting = row[5], size = 20,
	})
end
for name, pool in pairs(pools) do addSpawnGroup(name, pool) end
print("Vlu frontier: six encounter pools registered.")
