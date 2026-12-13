require("screenplays.screenplay")

-- Retain registered callback names for old SUI references, never convert XP.
ExperienceConverter = ScreenPlay:new {}

function ExperienceConverter:getBranchLearnList(pPlayer)
	if pPlayer == nil then return end
	local branchList = "\nNothing"
	local hasBranch = false
	for i = 1, #VillageJediManagerCommon.forceSensitiveBranches do
		local branchName = VillageJediManagerCommon.forceSensitiveBranches[i]
		if VillageJediManagerCommon.hasUnlockedBranch(pPlayer, branchName) then
			local localizedBranch = getStringId("@quest/force_sensitive/utils:" .. branchName)
			if hasBranch then
				branchList = branchList .. "\n" .. localizedBranch
			else
				hasBranch = true
				branchList = "\n" .. localizedBranch
			end
		end
	end
	return branchList
end

function ExperienceConverter:conversionDisabled(pPlayer)
	if pPlayer == nil then return end
	local playerID = SceneObject(pPlayer):getObjectID()
	deleteStringSharedMemory(playerID .. ":paemosConversionType")
	deleteStringSharedMemory(playerID .. ":paemosChosenXp")
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost ~= nil then
		PlayerObject(pGhost):closeSuiWindowType(SuiWindowType.FS_EXP_CONVERT)
	end
	CreatureObject(pPlayer):sendSystemMessage("Village XP conversion is no longer available. After unlocking Force sensitivity, earn FS XP directly through combat, completed items or practice crafts, and meaningful healing or support of other players. Your existing XP is unchanged.")
end

function ExperienceConverter:sendConversionSUI(pPlayer, pNpc, experienceType)
	self:conversionDisabled(pPlayer)
end

function ExperienceConverter:convertXpTypeCallback(pPlayer, pSui, eventIndex, args)
	self:conversionDisabled(pPlayer)
end

function ExperienceConverter:convertXpTransferCallback(pPlayer, pSui, eventIndex, transferInputFromValue, transferInputToValue)
	-- Never inspect stale SUI data or amounts, including replayed callbacks.
	self:conversionDisabled(pPlayer)
end

return ExperienceConverter
