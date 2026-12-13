-- Civilian life at the archived settlements. Existing wilderness encounters
-- retain their current combat balance and population rules.
VluMandaloreSettlements = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "VluMandaloreSettlements",
	settlements = {
		{-5689, 0, -5034}, {1568, 4, -6415}, {6275, 1, -6211},
		{-6648, 30, 5583}, {4713, 2, 7154}, {1068, 1, 2733},
	},
}
registerScreenPlay("VluMandaloreSettlements", true)

function VluMandaloreSettlements:start()
	if not VluMandaloreWorld:isReady() then return end
	for _, point in ipairs(self.settlements) do
		local pFirst = spawnMobile("mandalore", "commoner", 300,
			point[1] - 7, point[2], point[3] - 6, 45, 0)
		local pSecond = spawnMobile("mandalore", "artisan", 300,
			point[1] - 6, point[2], point[3] - 5, 225, 0)
		self:setMoodString(pFirst, "conversation")
		self:setMoodString(pSecond, "conversation")
	end
end
