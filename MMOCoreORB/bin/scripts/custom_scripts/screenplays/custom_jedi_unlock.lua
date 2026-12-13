CustomJediUnlock = ScreenPlay:new {
	className = "CustomJediUnlock",
	screenplayName = "CustomJediUnlock",
	state = CustomJediUnlockConfig.dataNamespace,
	worldObjects = {},
}

local function asNumber(value, default)
	local number = tonumber(value)
	if number == nil then return default or 0 end
	return number
end

local function startsWith(value, prefix)
	return string.sub(value, 1, string.len(prefix)) == prefix
end

function CustomJediUnlock:read(pPlayer, key, default)
	return asNumber(readScreenPlayData(pPlayer, self.state, key), default)
end

function CustomJediUnlock:write(pPlayer, key, value)
	writeScreenPlayData(pPlayer, self.state, key, tostring(value))
end

function CustomJediUnlock:getStage(pPlayer)
	return self:read(pPlayer, "stage", 0)
end

function CustomJediUnlock:setStage(pPlayer, stage)
	local current = self:getStage(pPlayer)
	if stage > current then
		self:write(pPlayer, "stage", stage)
	end
end

function CustomJediUnlock:isExistingJedi(pPlayer)
	return CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02") or
		CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_03") or
		CreatureObject(pPlayer):hasSkill("jedi_padawan_novice")
end

function CustomJediUnlock:migrateCharacter(pPlayer)
	if self:read(pPlayer, "version", 0) >= CustomJediUnlockConfig.version then return end

	if self:isExistingJedi(pPlayer) then
		self:write(pPlayer, "stage", CustomJediUnlockConfig.stages.PADAWAN)
		self:write(pPlayer, "breakthroughComplete", 1)
	elseif CreatureObject(pPlayer):hasSkill("force_title_jedi_novice") or
		CreatureObject(pPlayer):hasSkill("force_sensitive_combat_prowess_novice") or
		CreatureObject(pPlayer):hasSkill("force_sensitive_crafting_mastery_novice") or
		CreatureObject(pPlayer):hasSkill("force_sensitive_enhanced_reflexes_novice") or
		CreatureObject(pPlayer):hasSkill("force_sensitive_heightened_senses_novice") or
		VillageJediManagerCommon.hasJediProgressionScreenPlayState(pPlayer, VILLAGE_JEDI_PROGRESSION_GLOWING) then
		-- Preserve every legacy pre-Padawan character and every FS box already earned.
		self:write(pPlayer, "stage", CustomJediUnlockConfig.stages.FS_TRAINING)
		self:write(pPlayer, "breakthroughComplete", 1)
		self:ensureFsTrainingAccess(pPlayer)
	end

	self:write(pPlayer, "version", CustomJediUnlockConfig.version)
end

function CustomJediUnlock:isManagedPrePadawan(pPlayer)
	local stage = self:getStage(pPlayer)
	return stage >= CustomJediUnlockConfig.stages.GLOWY and stage < CustomJediUnlockConfig.stages.PADAWAN
end

function CustomJediUnlock:getAttunement(pPlayer)
	return math.min(CustomJediUnlockConfig.threshold, self:read(pPlayer, "attunement", 0))
end

function CustomJediUnlock:getCategory(pPlayer, category)
	return self:read(pPlayer, "category_" .. category, 0)
end

function CustomJediUnlock:checkAttunementThreshold(pPlayer, previous, total)
	if previous >= CustomJediUnlockConfig.threshold or total < CustomJediUnlockConfig.threshold or
		self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.GLOWY then return end
	-- Persist the one-time transition before queuing any presentation/combat work.
	self:write(pPlayer, "breakthroughComplete", 1)
	self:write(pPlayer, "stage", CustomJediUnlockConfig.stages.GLOWY)
	VillageJediManagerCommon.setJediProgressionScreenPlayState(pPlayer, VILLAGE_JEDI_PROGRESSION_GLOWING)
	createEvent(1, self.className, "executeBreakthrough", pPlayer, "")
end

function CustomJediUnlock:addAttunement(pPlayer, category, amount)
	if pPlayer == nil or amount == nil or amount <= 0 then return 0 end
	if self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.GLOWY or self:isExistingJedi(pPlayer) then return 0 end

	local cap = CustomJediUnlockConfig.categoryCaps[category]
	if cap == nil then return 0 end

	local categoryTotal = self:getCategory(pPlayer, category)
	local applied = math.min(amount, cap - categoryTotal)
	if applied <= 0 then return 0 end

	local previous = self:getAttunement(pPlayer)
	local total = math.min(CustomJediUnlockConfig.threshold, previous + applied)
	self:write(pPlayer, "category_" .. category, categoryTotal + applied)
	self:write(pPlayer, "attunement", total)

	self:checkAttunementThreshold(pPlayer, previous, total)

	return applied
end

function CustomJediUnlock:addOldManWaypoint(pPlayer)
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return end

	local location = CustomJediUnlockConfig.world.oldMan
	local pWaypoint = PlayerObject(pGhost):getWaypointAt(location.x, location.y, location.zone)
	if pWaypoint ~= nil then
		local waypoint = LuaWaypointObject(pWaypoint)
		if not waypoint:isActive() then
			waypoint:setActive(1)
			PlayerObject(pGhost):updateWaypoint(SceneObject(pWaypoint):getObjectID())
		end
		return
	end

	PlayerObject(pGhost):addWaypoint(location.zone, "A Mysterious Presence", "Search the creeks southwest of Narmle", location.x, location.y, WAYPOINTORANGE, true, true, 0)
end

function CustomJediUnlock:executeBreakthrough(pPlayer)
	if pPlayer == nil or self:read(pPlayer, "breakthroughPresented", 0) == 1 then return end
	self:write(pPlayer, "breakthroughPresented", 1)
	self:addOldManWaypoint(pPlayer)

	local sui = SuiMessageBox.new(self.className, "noopSuiCallback")
	sui.setTitle("YOU FEEL AN INNER GLOW")
	sui.setPrompt("YOU FEEL AN INNER GLOW\n\nYOUR LINK WITH THE FORCE HAS COMPLETED!\n\nSearch the creeks southwest of Narmle on Rori. A mysterious presence waits there, and an orange waypoint has been added to your datapad.")
	sui.setOkButtonText("The Force awakens")
	sui.sendTo(pPlayer)

	CreatureObject(pPlayer):sendSystemMessage("YOU FEEL AN INNER GLOW")
	CreatureObject(pPlayer):sendSystemMessage("YOUR LINK WITH THE FORCE HAS COMPLETED!")
	CreatureObject(pPlayer):playEffect("clienteffect/pl_force_generic.cef", "")
	CreatureObject(pPlayer):playMusicMessage("sound/music_become_jedi.snd")
	CreatureObject(pPlayer):performCustomJediBreakthrough()
	CreatureObject(pPlayer):sendSystemMessage("Search the creeks southwest of Narmle on Rori. A mysterious presence waits there.")
end

function CustomJediUnlock:noopSuiCallback(pPlayer, pSui, eventIndex, args) end

function CustomJediUnlock:showProgressionPopup(pPlayer, title, prompt, okText)
	if pPlayer == nil then return end
	local sui = SuiMessageBox.new(self.className, "noopSuiCallback")
	sui.setTitle(title)
	sui.setPrompt(prompt)
	sui.setOkButtonText(okText or "Continue")
	sui.sendTo(pPlayer)
end

function CustomJediUnlock:getProgressionGuidance(pPlayer)
	local stage = self:getStage(pPlayer)
	local stages = CustomJediUnlockConfig.stages

	if stage == stages.GLOWY then
		self:addOldManWaypoint(pPlayer)
		return "Search the creeks southwest of Narmle on Rori. Your orange waypoint leads to the mysterious presence."
	elseif stage == stages.FS_TRAINING then
		return "Earn FS Combat XP through legitimate PvE combat, FS Crafting XP by completing items or practice crafts, and FS Support XP through meaningful support of other players. Train with the Old Man and master any two disciplines; the others remain optional."
	elseif stage == stages.TWO_TREES then
		self:addOldManWaypoint(pPlayer)
		return "You have mastered two Force-sensitive disciplines. Return to the Old Man on Rori to continue."
	elseif stage == stages.FALON_SENT then
		return "Search the ruins of the Jedi Temple on Dantooine for Falon Grey's broken lightsaber."
	elseif stage == stages.FALON_RECOVERED then
		self:addOldManWaypoint(pPlayer)
		return "Return Falon Grey's broken lightsaber to the Old Man on Rori."
	elseif stage == stages.JAREK_SENT then
		return "Seek retired Commander Jarek Voss at his secluded Talus homestead near 3519, 4894."
	elseif stage == stages.YELLOW_CRYSTAL then
		self:addOldManWaypoint(pPlayer)
		return "You recovered the yellow crystal. Return to the Old Man on Rori."
	elseif stage == stages.SURVIVAL_SENT then
		return "Find the ancient Jedi training device on Tatooine near -2370, -6580 and begin the survival trial."
	elseif stage == stages.SURVIVAL_COMPLETE then
		self:addOldManWaypoint(pPlayer)
		return "You endured the survival trial. Return to the Old Man on Rori."
	elseif stage == stages.VILLAGE_SENT then
		return "Travel to the hidden Village on Dathomir and disrupt Mellichae's corrupted Force-focusing device."
	elseif stage == stages.MELLICHAE_COMPLETE or stage == stages.LENS_OBTAINED or stage == stages.SABER_READY then
		return "Use Falon Grey's broken lightsaber and select Repair Lightsaber to restore the weapon."
	elseif stage == stages.SABER_REPAIRED then
		return "Ignite Falon Grey's restored yellow training lightsaber to complete your path to Padawan."
	end

	return "You feel the Force flowing through you."
end

function CustomJediUnlock:checkForceStatusCommand(pPlayer)
	if pPlayer == nil then return end

	if self:isExistingJedi(pPlayer) or self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.PADAWAN then
		CreatureObject(pPlayer):sendSystemMessage("You feel the Force flowing through you.")
		return
	elseif self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.GLOWY then
		CreatureObject(pPlayer):sendSystemMessage(self:getProgressionGuidance(pPlayer))
		return
	end

	local points = math.floor(self:getAttunement(pPlayer) / 100)
	if points < 20 then
		CreatureObject(pPlayer):sendSystemMessage("What is the Force?")
	elseif points < 40 then
		CreatureObject(pPlayer):sendSystemMessage("I feel... something.")
	elseif points < 60 then
		CreatureObject(pPlayer):sendSystemMessage("The Force is taking notice.")
	elseif points < 80 then
		CreatureObject(pPlayer):sendSystemMessage("Your link with the Force is strong.")
	else
		CreatureObject(pPlayer):sendSystemMessage("You sense your link with the Force is about to breakthrough!")
	end
end

function CustomJediUnlock:isEligibleSkill(skillName)
	if skillName == nil or skillName == "" then return false end
	if string.find(skillName, "force_sensitive", 1, true) or string.find(skillName, "jedi", 1, true) then return false end
	if startsWith(skillName, "admin_") or startsWith(skillName, "force_title_") or startsWith(skillName, "species_") then return false end
	if string.find(skillName, "god", 1, true) or string.find(skillName, "hidden", 1, true) then return false end
	return string.find(skillName, "_novice", 1, true) ~= nil or string.find(skillName, "_master", 1, true) ~= nil or string.match(skillName, "_0[1-4]$") ~= nil
end

function CustomJediUnlock:isEliteSkill(skillName)
	for i = 1, #CustomJediUnlockConfig.eliteSkillPrefixes do
		if startsWith(skillName, CustomJediUnlockConfig.eliteSkillPrefixes[i]) then return true end
	end
	return false
end

function CustomJediUnlock:onSkillLearned(pPlayer, skillName)
	if pPlayer == nil then return end
	if startsWith(skillName, "force_sensitive_") then
		-- FS boxes never award Attunement, but a legitimately trained master box is
		-- the authoritative two-of-four progression event.
		if string.find(skillName, "_master", 1, true) then self:checkTwoTreeProgress(pPlayer) end
		return
	end
	if not self:isEligibleSkill(skillName) then return end
	local generation = self:read(pPlayer, "creditGeneration", 0)
	local creditKey = "skill_g" .. generation .. "_" .. skillName
	if self:read(pPlayer, creditKey, 0) == 1 then return end

	local values = CustomJediUnlockConfig.skillValues
	local amount
	if string.find(skillName, "_master", 1, true) then
		amount = values.master
	elseif string.find(skillName, "_novice", 1, true) then
		amount = self:isEliteSkill(skillName) and values.eliteNovice or values.basicNovice
	else
		amount = self:isEliteSkill(skillName) and values.eliteBranch or values.basicBranch
	end

	self:write(pPlayer, creditKey, 1)
	self:addAttunement(pPlayer, "skills", amount)
end

function CustomJediUnlock:participatedInKill(pPlayer, pVictim)
	if SceneObject(pPlayer):getZoneName() ~= SceneObject(pVictim):getZoneName() or not CreatureObject(pPlayer):isInRangeWithObject(pVictim, 128) then return false end
	local dealers = CreatureObject(pVictim):getDamageDealerList()
	local playerID = SceneObject(pPlayer):getObjectID()
	for i = 1, #dealers do
		local pDealer = dealers[i]
		if pDealer ~= nil then
			if SceneObject(pDealer):getObjectID() == playerID then return true end
			local pOwner = CreatureObject(pDealer):getOwner()
			if pOwner ~= nil and SceneObject(pOwner):getObjectID() == playerID then return true end
		end
	end
	return false
end

function CustomJediUnlock:getCombatValue(playerLevel, targetLevel)
	local delta = targetLevel - playerLevel
	for i = 1, #CustomJediUnlockConfig.combatBands do
		local band = CustomJediUnlockConfig.combatBands[i]
		if delta >= band.minDelta then return band.value end
	end
	return 0
end

function CustomJediUnlock:getFsCombatXp(playerLevel, targetLevel)
	local delta = targetLevel - playerLevel
	for i = 1, #CustomJediUnlockConfig.fsXp.combatBands do
		local band = CustomJediUnlockConfig.fsXp.combatBands[i]
		if delta >= band.minDelta then return band.value end
	end
	return 0
end

function CustomJediUnlock:notifyKilledCreature(pPlayer, pVictim)
	if pPlayer == nil or pVictim == nil or not SceneObject(pVictim):isCreatureObject() then return 0 end
	if not CreatureObject(pVictim):isAiAgent() or not self:participatedInKill(pPlayer, pVictim) then return 0 end

	local customRole = TangibleObject(pVictim):getLuaStringData("customJediRole")
	local targetName = AiAgent(pVictim):getCreatureTemplateName()
	if customRole == "trial_droid" then
		self:onTrialDroidKilled(pPlayer, pVictim)
		return 0
	elseif customRole == "jarek" then
		self:onJarekKilled(pPlayer, pVictim)
		return 0
	elseif customRole == "mellichae" then
		self:onMellichaeKilled(pPlayer, pVictim)
		return 0
	end

	local combatValue = self:getCombatValue(CreatureObject(pPlayer):getLevel(), CreatureObject(pVictim):getLevel())
	self:addAttunement(pPlayer, "combat", combatValue)

	local significantValue = CustomJediUnlockConfig.significantTargets[targetName]
	local victoryKey = "victory_g" .. self:read(pPlayer, "creditGeneration", 0) .. "_" .. targetName
	if significantValue ~= nil and self:read(pPlayer, victoryKey, 0) == 0 then
		self:write(pPlayer, victoryKey, 1)
		self:addAttunement(pPlayer, "significant", significantValue)
	end

	if self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.FS_TRAINING and self:getMasteredFsTreeCount(pPlayer) < 4 then
		local fsCombatXp = self:getFsCombatXp(CreatureObject(pPlayer):getLevel(), CreatureObject(pVictim):getLevel())
		if fsCombatXp > 0 then
			self:awardExperience(pPlayer, "fs_combat", fsCombatXp)
			self:awardExperience(pPlayer, "fs_reflex", fsCombatXp)
		end
	end
	return 0
end

function CustomJediUnlock:classifyCraft(templatePath)
	for i = 1, #CustomJediUnlockConfig.craftingEndgamePatterns do
		if string.find(templatePath, CustomJediUnlockConfig.craftingEndgamePatterns[i], 1, true) then return "endgame" end
	end
	for i = 1, #CustomJediUnlockConfig.craftingHighEndPatterns do
		if string.find(templatePath, CustomJediUnlockConfig.craftingHighEndPatterns[i], 1, true) then return "highEnd" end
	end
	for i = 1, #CustomJediUnlockConfig.craftingAdvancedPatterns do
		if string.find(templatePath, CustomJediUnlockConfig.craftingAdvancedPatterns[i], 1, true) then return "advanced" end
	end
	if string.find(templatePath, "component/", 1, true) then return "intermediate" end
	return "basic"
end

function CustomJediUnlock:notifyPrototypeCreated(pPlayer, pItem)
	if pPlayer == nil or pItem == nil then return 0 end
	local tier = self:classifyCraft(SceneObject(pItem):getTemplateObjectPath())
	self:addAttunement(pPlayer, "crafting", CustomJediUnlockConfig.craftingValues[tier])
	return 0
end

-- Called once by native crafting completion for BOTH real items and practice.
-- Keep physical-item observers separate so delivery never awards FS XP twice
-- and practice cannot complete quests which require an actual crafted item.
function CustomJediUnlock:onCraftCompleted(pPlayer)
	if pPlayer == nil then return end
	if self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.FS_TRAINING and self:getMasteredFsTreeCount(pPlayer) < 4 then
		self:awardExperience(pPlayer, "fs_crafting", CustomJediUnlockConfig.fsXp.craftingPerItem)
	end
end

function CustomJediUnlock:awardExperience(pPlayer, xpType, amount)
	if pPlayer == nil or amount <= 0 then return end
	CreatureObject(pPlayer):awardExperience(xpType, amount, true)
end

function CustomJediUnlock:onPerformanceExperience(pPlayer, xpType, amount)
	if pPlayer == nil or (xpType ~= "dance" and xpType ~= "music") or amount == nil or amount <= 0 then return end
	if self:getStage(pPlayer) < CustomJediUnlockConfig.stages.FS_TRAINING or self:getMasteredFsTreeCount(pPlayer) >= 4 then return end
	local divisor = CustomJediUnlockConfig.fsXp.performanceXpDivisor
	-- Retain small-tick fractions across dancing/music and relog; no pre-unlock credit.
	local remainder = math.max(0, math.min(divisor - 1, self:read(pPlayer, "performanceFsRemainder", 0)))
	local earned = remainder + math.floor(amount)
	self:write(pPlayer, "performanceFsRemainder", earned % divisor)
	self:awardExperience(pPlayer, "fs_senses", math.floor(earned / divisor))
end

function CustomJediUnlock:onSupportAction(pPlayer, pTarget, supportType, amount)
	if pPlayer == nil or pTarget == nil or pPlayer == pTarget or amount <= 0 then return end
	if not SceneObject(pTarget):isPlayerCreature() then return end

	local value = 0
	if supportType == "damage" then value = math.max(1, math.floor(amount / CustomJediUnlockConfig.support.damageDivisor))
	elseif supportType == "wound" or supportType == "entertainer" then value = math.max(1, math.floor(amount / CustomJediUnlockConfig.support.woundDivisor))
	elseif supportType == "state" then value = CustomJediUnlockConfig.support.stateValue
	elseif supportType == "revive" then value = CustomJediUnlockConfig.support.reviveValue
	elseif supportType == "buff" then value = CustomJediUnlockConfig.support.buffValue end
	if value <= 0 then return end

	local playerID = SceneObject(pPlayer):getObjectID()
	local targetID = SceneObject(pTarget):getObjectID()
	local cooldownKey = playerID .. ":CustomJediUnlock:support:" .. targetID
	local onCooldown = readData(cooldownKey) > os.time()
	if not onCooldown then
		writeData(cooldownKey, os.time() + CustomJediUnlockConfig.support.perTargetCooldownSeconds)
		self:addAttunement(pPlayer, "support", value)
	end

	-- Actual damage/wound healing earns FS XP each time, independently of the
	-- pre-unlock attunement throttle. Buff/state/revive throttling is unchanged.
	-- Native callers supply the amount actually restored and reject self/alt healing.
	local healing = supportType == "damage" or supportType == "wound" or supportType == "entertainer"
	if (healing or not onCooldown) and self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.FS_TRAINING and self:getMasteredFsTreeCount(pPlayer) < 4 then
		self:awardExperience(pPlayer, "fs_senses", value * CustomJediUnlockConfig.fsXp.supportPerPoint)
	end
end

function CustomJediUnlock:notifySurvey(pPlayer, pSpawn, density)
	if pPlayer == nil or asNumber(density, 0) <= 0 then return 0 end
	local key = SceneObject(pPlayer):getObjectID() .. ":CustomJediUnlock:survey"
	if readData(key) <= os.time() then
		writeData(key, os.time() + CustomJediUnlockConfig.scouting.surveyCooldownSeconds)
		self:addAttunement(pPlayer, "scouting", CustomJediUnlockConfig.scouting.surveyValue)
	end
	return 0
end

function CustomJediUnlock:notifySample(pPlayer, pSpawn, density)
	if pPlayer == nil or asNumber(density, 0) <= 0 then return 0 end
	local key = SceneObject(pPlayer):getObjectID() .. ":CustomJediUnlock:sample"
	if readData(key) <= os.time() then
		writeData(key, os.time() + CustomJediUnlockConfig.scouting.sampleCooldownSeconds)
		self:addAttunement(pPlayer, "scouting", CustomJediUnlockConfig.scouting.sampleValue)
	end
	return 0
end

function CustomJediUnlock:onScoutAction(pPlayer, actionType, amount)
	if pPlayer == nil or amount == nil or amount <= 0 then return end
	local value = 0
	local cooldown = 0
	if actionType == "harvest" then
		value = CustomJediUnlockConfig.scouting.harvestValue
	elseif actionType == "camp" and amount >= CustomJediUnlockConfig.scouting.campMinimumXp then
		value = CustomJediUnlockConfig.scouting.campValue
		cooldown = CustomJediUnlockConfig.scouting.campCooldownSeconds
	end
	if value <= 0 then return end
	if cooldown > 0 then
		local key = SceneObject(pPlayer):getObjectID() .. ":CustomJediUnlock:" .. actionType
		if readData(key) > os.time() then return end
		writeData(key, os.time() + cooldown)
	end
	self:addAttunement(pPlayer, "scouting", value)
end

function CustomJediUnlock:onMissionCompleted(pPlayer, difficulty)
	for i = 1, #CustomJediUnlockConfig.missionValues do
		local tier = CustomJediUnlockConfig.missionValues[i]
		if difficulty >= tier.minDifficulty then
			self:addAttunement(pPlayer, "missions", tier.value)
			return
		end
	end
end

function CustomJediUnlock:onGcwBattleReward(pPlayer, won)
	self:addAttunement(pPlayer, "gcw", CustomJediUnlockConfig.gcw.participation)
	if won then self:addAttunement(pPlayer, "gcw", CustomJediUnlockConfig.gcw.victory) end
end

function CustomJediUnlock:registerPlayerObservers(pPlayer)
	dropObserver(KILLEDCREATURE, self.className, "notifyKilledCreature", pPlayer)
	dropObserver(PROTOTYPECREATED, self.className, "notifyPrototypeCreated", pPlayer)
	dropObserver(SURVEY, self.className, "notifySurvey", pPlayer)
	dropObserver(SAMPLE, self.className, "notifySample", pPlayer)
	createObserver(KILLEDCREATURE, self.className, "notifyKilledCreature", pPlayer)
	createObserver(PROTOTYPECREATED, self.className, "notifyPrototypeCreated", pPlayer)
	createObserver(SURVEY, self.className, "notifySurvey", pPlayer)
	createObserver(SAMPLE, self.className, "notifySample", pPlayer)
end

function CustomJediUnlock:onPlayerLoggedIn(pPlayer)
	if pPlayer == nil then return end
	self:migrateCharacter(pPlayer)
	local stage = self:getStage(pPlayer)
	if stage == CustomJediUnlockConfig.stages.GLOWY then
		local pGhost = CreatureObject(pPlayer):getPlayerObject()
		local interruptedUnlock = pGhost ~= nil and
			(PlayerObject(pGhost):getJediState() >= 1 or CreatureObject(pPlayer):hasSkill("force_title_jedi_novice"))
		if interruptedUnlock and self:ensureFsTrainingAccess(pPlayer) then
			self:setStage(pPlayer, CustomJediUnlockConfig.stages.FS_TRAINING)
			CreatureObject(pPlayer):sendSystemMessage("Your interrupted Force-sensitive training unlock has been repaired. All four disciplines are now available.")
		end
	elseif stage >= CustomJediUnlockConfig.stages.FS_TRAINING and stage < CustomJediUnlockConfig.stages.PADAWAN then
		self:ensureFsTrainingAccess(pPlayer)
	end
	self:registerPlayerObservers(pPlayer)
	if self:read(pPlayer, "trialActive", 0) == 1 then self:failSurvival(pPlayer, "Your interrupted survival trial has been reset.") end
	if self:read(pPlayer, "mellichaeActive", 0) == 1 then self:resetMellichae(pPlayer) end
	self:resetJarek(pPlayer)
	self:recoverMissingProgressionItems(pPlayer)
	if self:getStage(pPlayer) == CustomJediUnlockConfig.stages.SABER_REPAIRED then self:repairLightsaber(pPlayer) end
	self:checkTwoTreeProgress(pPlayer)
end

function CustomJediUnlock:onPlayerLoggedOut(pPlayer)
	if pPlayer == nil then return end
	if self:read(pPlayer, "trialActive", 0) == 1 then self:failSurvival(pPlayer, nil) end
	if self:read(pPlayer, "mellichaeActive", 0) == 1 then self:resetMellichae(pPlayer) end
	self:resetJarek(pPlayer)
end

function CustomJediUnlock:unlockAllFsBranches(pPlayer)
	local branches = {
		"force_sensitive_combat_prowess_ranged_accuracy", "force_sensitive_combat_prowess_ranged_speed",
		"force_sensitive_combat_prowess_melee_accuracy", "force_sensitive_combat_prowess_melee_speed",
		"force_sensitive_crafting_mastery_experimentation", "force_sensitive_crafting_mastery_assembly",
		"force_sensitive_crafting_mastery_repair", "force_sensitive_crafting_mastery_technique",
		"force_sensitive_enhanced_reflexes_ranged_defense", "force_sensitive_enhanced_reflexes_melee_defense",
		"force_sensitive_enhanced_reflexes_vehicle_control", "force_sensitive_enhanced_reflexes_survival",
		"force_sensitive_heightened_senses_healing", "force_sensitive_heightened_senses_surveying",
		"force_sensitive_heightened_senses_persuasion", "force_sensitive_heightened_senses_luck",
	}
	for i = 1, #branches do
		if not VillageJediManagerCommon.hasUnlockedBranch(pPlayer, branches[i]) then
			VillageJediManagerCommon.unlockBranch(pPlayer, branches[i])
		end
	end
	for i = 1, #branches do
		if not VillageJediManagerCommon.hasUnlockedBranch(pPlayer, branches[i]) then
			return false
		end
	end
	return true
end

function CustomJediUnlock:ensureFsTrainingAccess(pPlayer)
	if pPlayer == nil then return false end

	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return false end

	-- The stock Village introduction sets Jedi state 1 before granting the
	-- Force-sensitive title. That state is what makes the four FS professions
	-- visible in the client's skill window. Preserve any later Jedi state.
	local ghost = PlayerObject(pGhost)
	if ghost:getJediState() < 1 then
		PlayerObject(pGhost):setJediState(1)
	end

	if not CreatureObject(pPlayer):hasSkill("force_title_jedi_novice") then
		awardSkill(pPlayer, "force_title_jedi_novice")
	end

	-- isJedi() intentionally starts at Jedi state 2. Force-sensitive training
	-- uses state 1, so verify the raw state and do not short-circuit the branch
	-- unlock behind the higher Jedi threshold.
	local branchesUnlocked = self:unlockAllFsBranches(pPlayer)
	return ghost:getJediState() >= 1 and
		CreatureObject(pPlayer):hasSkill("force_title_jedi_novice") and
		branchesUnlocked
end

function CustomJediUnlock:getMasteredFsTreeCount(pPlayer)
	local masters = {
		"force_sensitive_combat_prowess_master", "force_sensitive_crafting_mastery_master",
		"force_sensitive_enhanced_reflexes_master", "force_sensitive_heightened_senses_master",
	}
	local count = 0
	for i = 1, #masters do if CreatureObject(pPlayer):hasSkill(masters[i]) then count = count + 1 end end
	return count
end

function CustomJediUnlock:checkTwoTreeProgress(pPlayer)
	if self:getStage(pPlayer) == CustomJediUnlockConfig.stages.FS_TRAINING and self:getMasteredFsTreeCount(pPlayer) >= 2 then
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.TWO_TREES)
		CreatureObject(pPlayer):sendSystemMessage("Your connection has developed enough to continue. Return to the Old Man. Further Force-sensitive training remains optional.")
	end
end

function CustomJediUnlock:onFSTreeCompleted(pPlayer, branch)
	self:checkTwoTreeProgress(pPlayer)
end

function CustomJediUnlock:canLearnForceSensitiveSkill(pPlayer)
	local stage = self:getStage(pPlayer)
	return stage >= CustomJediUnlockConfig.stages.FS_TRAINING
end

-- GM-only callers use these helpers through the already restricted Village GM
-- panel.  Ordinary award paths never call them.  A generation bump makes the
-- permanent first-time flags resettable for testing without needing to scan or
-- delete thousands of per-skill/per-target screenplay keys.
function CustomJediUnlock:adminResetCredits(pPlayer)
	self:write(pPlayer, "creditGeneration", self:read(pPlayer, "creditGeneration", 0) + 1)
end

function CustomJediUnlock:adminResetAttunement(pPlayer)
	self:write(pPlayer, "attunement", 0)
	for category, unused in pairs(CustomJediUnlockConfig.categoryCaps) do
		self:write(pPlayer, "category_" .. category, 0)
	end
	self:adminResetCredits(pPlayer)
end

function CustomJediUnlock:adminSetAttunement(pPlayer, amount)
	local previous = self:getAttunement(pPlayer)
	local total = math.max(0, math.min(CustomJediUnlockConfig.threshold, math.floor(amount)))
	self:write(pPlayer, "attunement", total)
	self:checkAttunementThreshold(pPlayer, previous, total)
end

function CustomJediUnlock:adminResetUnlock(pPlayer)
	self:cleanupTrialMobs(pPlayer)
	self:resetMellichae(pPlayer)
	self:resetJarek(pPlayer)
	self:deleteProgressionItems(pPlayer)
	local keys = {
		"attunement", "stage", "breakthroughComplete", "breakthroughPresented", "trialActive",
		"trialWave", "trialKills", "trialMobSlots", "mellichaeActive", "mellichaeID", "jarek",
	}
	for i = 1, #keys do self:write(pPlayer, keys[i], 0) end
	for category, unused in pairs(CustomJediUnlockConfig.categoryCaps) do
		self:write(pPlayer, "category_" .. category, 0)
	end
	self:adminResetCredits(pPlayer)
	CreatureObject(pPlayer):removeScreenPlayState(VILLAGE_JEDI_PROGRESSION_GLOWING, VILLAGE_JEDI_PROGRESSION_SCREEN_PLAY_STATE_STRING)
	CreatureObject(pPlayer):removeScreenPlayState(VILLAGE_JEDI_PROGRESSION_HAS_VILLAGE_ACCESS, VILLAGE_JEDI_PROGRESSION_SCREEN_PLAY_STATE_STRING)
end

registerScreenPlay("CustomJediUnlock", true)

return CustomJediUnlock
