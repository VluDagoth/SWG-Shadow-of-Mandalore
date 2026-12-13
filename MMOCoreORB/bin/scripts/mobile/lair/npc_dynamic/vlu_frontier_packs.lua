for _, row in ipairs(VluFrontierEncounters) do
	local choices = {}
	for _, name in ipairs(row[6]) do table.insert(choices, {name, 1}) end
	local pack = Lair:new {
		mobiles = choices, spawnLimit = (row[4] + 1) * 3,
		buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {},
		buildingsHard = {}, buildingsVeryHard = {},
		mobType = "npc", buildingType = "none",
	}
	addLairTemplate("vlu_frontier_" .. row[1], pack)
end
print("Vlu frontier: eighteen encounter packs registered.")
