-- Native difficulty tier zero starts spawnLimit/3 - 1 creatures.
for _, row in ipairs({
	{"vlu_hoth_wampa_pack", "vlu_hoth_wampa", 2},
	{"vlu_hoth_tauntaun_herd", "vlu_hoth_tauntaun", 4},
	{"vlu_hoth_smuggler_party", "vlu_hoth_smuggler", 3},
}) do
	addLairTemplate(row[1], Lair:new {
		mobiles = {{row[2], 1}}, spawnLimit = (row[3] + 1) * 3,
		buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {},
		buildingsHard = {}, buildingsVeryHard = {},
		mobType = "npc", buildingType = "none",
	})
end
