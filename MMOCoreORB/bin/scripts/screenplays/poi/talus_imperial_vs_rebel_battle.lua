TalusImperialVsRebelBattleScreenPlay = ScreenPlay:new {
	numberOfActs = 1,

}

registerScreenPlay("TalusImperialVsRebelBattleScreenPlay", true)

function TalusImperialVsRebelBattleScreenPlay:start()
	if (isZoneEnabled("talus")) then
		self:spawnMobiles()
	end
end

function TalusImperialVsRebelBattleScreenPlay:spawnMobiles()
	-- The two lines are deliberately close enough to acquire one another while
	-- leaving room for players to approach either flank. Regular troops return
	-- in five minutes; elite troops and commanders have longer recovery windows.
	local imperialLine = {
		{"vlu_talus_imperial_vanguard", 300, -2450, 38.0, 3741, 180},
		{"vlu_talus_imperial_vanguard", 300, -2438, 38.0, 3744, 180},
		{"vlu_talus_imperial_vanguard", 300, -2462, 38.0, 3744, 180},
		{"vlu_talus_imperial_vanguard", 300, -2428, 38.0, 3751, 180},
		{"vlu_talus_imperial_vanguard", 300, -2472, 38.0, 3751, 180},
		{"vlu_talus_imperial_shock_trooper", 600, -2442, 38.0, 3729, 180},
		{"vlu_talus_imperial_shock_trooper", 600, -2458, 38.0, 3729, 180},
		{"vlu_talus_imperial_commander", 600, -2450, 38.0, 3718, 180}
	}

	local rebelLine = {
		{"vlu_talus_rebel_vanguard", 300, -2450, 38.0, 3787, 0},
		{"vlu_talus_rebel_vanguard", 300, -2438, 38.0, 3784, 0},
		{"vlu_talus_rebel_vanguard", 300, -2462, 38.0, 3784, 0},
		{"vlu_talus_rebel_vanguard", 300, -2428, 38.0, 3777, 0},
		{"vlu_talus_rebel_vanguard", 300, -2472, 38.0, 3777, 0},
		{"vlu_talus_rebel_commando", 600, -2442, 38.0, 3799, 0},
		{"vlu_talus_rebel_commando", 600, -2458, 38.0, 3799, 0},
		{"vlu_talus_rebel_commander", 600, -2450, 38.0, 3810, 0}
	}

	local imperialForces = self:spawnBattleLine(imperialLine)
	local rebelForces = self:spawnBattleLine(rebelLine)

	-- Start the clash explicitly instead of depending on a player to pull one
	-- side into the other. Nearby reinforcements retain normal faction AI.
	local pairs = math.min(#imperialForces, #rebelForces)
	for i = 1, pairs do
		AiAgent(imperialForces[i]):setDefender(rebelForces[i])
		AiAgent(rebelForces[i]):setDefender(imperialForces[i])
		CreatureObject(imperialForces[i]):engageCombat(rebelForces[i])
		CreatureObject(rebelForces[i]):engageCombat(imperialForces[i])
	end
end

function TalusImperialVsRebelBattleScreenPlay:spawnBattleLine(battleLine)
	local spawnedForces = {}
	for i = 1, #battleLine do
		local unit = battleLine[i]
		local pMobile = spawnMobile("talus", unit[1], unit[2], unit[3], unit[4], unit[5], unit[6], 0)
		if (pMobile ~= nil) then
			AiAgent(pMobile):setHomeLocation(unit[3], unit[4], unit[5], 0)
			table.insert(spawnedForces, pMobile)
		end
	end
	return spawnedForces
end
