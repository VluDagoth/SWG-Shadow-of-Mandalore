local mobiles = {"vlu_hutta_chemilizard", "vlu_hutta_dragonsnake", "vlu_hutta_xuuva", "vlu_hutta_cartel_enforcer"}
for _, name in ipairs(mobiles) do
	addLairTemplate(name .. "_pack", Lair:new {
		mobiles = {{name, 1}}, spawnLimit = 4,
		buildingsVeryEasy = {}, buildingsEasy = {}, buildingsMedium = {},
		buildingsHard = {}, buildingsVeryHard = {}, buildingType = "none",
	})
end
