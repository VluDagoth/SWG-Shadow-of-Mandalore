MaximumVisibilityHunterEncounter = ScreenPlay:new {
	screenplayName = "MaximumVisibilityHunterEncounter",
	checkInterval = 15 * 60 * 1000,
	encounterCooldown = 24 * 60 * 60,
	triggerChance = 10,
	maxVisibility = 8000,
	hunters = {
		"maximum_visibility_boba_fett",
		"maximum_visibility_darth_vader",
		"maximum_visibility_mara_jade"
	}
}

registerScreenPlay("MaximumVisibilityHunterEncounter", true)

function MaximumVisibilityHunterEncounter:onPlayerLoggedIn(pPlayer)
	if pPlayer ~= nil then
		createEvent(60 * 1000, self.screenplayName, "checkPlayer", pPlayer, "")
	end
end

function MaximumVisibilityHunterEncounter:checkPlayer(pPlayer)
	if pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then
		return
	end

	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then
		return
	end

	local activeHunterID = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "activeHunter")) or 0
	if activeHunterID ~= 0 then
		local pHunter = getSceneObject(activeHunterID)
		if pHunter ~= nil and not CreatureObject(pHunter):isDead() then
			createEvent(self.checkInterval, self.screenplayName, "checkPlayer", pPlayer, "")
			return
		end
		writeScreenPlayData(pPlayer, self.screenplayName, "activeHunter", "0")
	end

	local lastEncounter = tonumber(readScreenPlayData(pPlayer, self.screenplayName, "lastEncounter")) or 0
	local eligible = PlayerObject(pGhost):getVisibility() >= self.maxVisibility
		and CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02")
		and SceneObject(pPlayer):getParentID() == 0
		and (os.time() - lastEncounter) >= self.encounterCooldown

	if eligible and getRandomNumber(100) <= self.triggerChance then
		self:spawnHunter(pPlayer)
	end

	createEvent(self.checkInterval, self.screenplayName, "checkPlayer", pPlayer, "")
end

function MaximumVisibilityHunterEncounter:spawnHunter(pPlayer)
	local hunterTemplate = self.hunters[getRandomNumber(1, #self.hunters)]
	local x = SceneObject(pPlayer):getPositionX() + getRandomNumber(12, 20)
	local y = SceneObject(pPlayer):getPositionY() + getRandomNumber(12, 20)
	local z = SceneObject(pPlayer):getPositionZ()
	local pHunter = spawnMobile(SceneObject(pPlayer):getZoneName(), hunterTemplate, 0, x, z, y, getRandomNumber(360), 0)

	if pHunter == nil then
		return
	end

	writeScreenPlayData(pPlayer, self.screenplayName, "activeHunter", tostring(SceneObject(pHunter):getObjectID()))
	writeScreenPlayData(pPlayer, self.screenplayName, "lastEncounter", tostring(os.time()))
	CreatureObject(pPlayer):sendSystemMessage("Your unmatched visibility has drawn one of the galaxy's deadliest hunters. Prepare yourself!")
	AiAgent(pHunter):setDefender(pPlayer)
	CreatureObject(pHunter):engageCombat(pPlayer)
end
