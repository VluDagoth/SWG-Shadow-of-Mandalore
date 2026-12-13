local ObjectManager = require("managers.object.object_manager")
local QuestManager = require("managers.quest.quest_manager")
require("utils.helpers")

GoToDathomir = GoToLocation:new {
	-- Task properties
	taskName = "GoToDathomir",
	-- GoToLocation properties
	waypointDescription = "@quest/force_sensitive/intro:goto_dath_sum",
	spawnPoint = { x = 5306, y = -4145 },
	spawnPlanet = "dathomir",
	spawnRadius = 128,
	onFailedSpawn = nil,
	onSuccessfulSpawn = nil,
	onEnteredActiveArea = nil
}

-- Event handler for the enter active area event.
-- The event will complete the task.
-- @param pPlayer pointer to the creature object of the player.
function GoToDathomir:onEnteredActiveArea(pPlayer)
	if (pPlayer == nil) then
		return
	end

	QuestManager.completeQuest(pPlayer, QuestManager.quests.FS_VILLAGE_ELDER)
	self:finish(pPlayer)
end

-- Event handler for the onSuccessfulSpawn.
-- The event will activate the quest.
-- @param pPlayer pointer to the creature object of the player.
function GoToDathomir:onSuccessfulSpawn(pPlayer)
	if (pPlayer == nil) then
		return
	end

	-- The stock Village arrival path is retired by the custom Jedi unlock. It
	-- previously granted Force-sensitive status and all four FS master boxes.
	-- Clean up any legacy task that reaches this callback without granting or
	-- changing progression; the custom Old Man now owns FS training access.
	if (CustomJediUnlock ~= nil) then
		self:finish(pPlayer)
		CreatureObject(pPlayer):sendSystemMessage("That path through the Force has faded. Seek the guidance revealed by your awakening.")
		return
	end

	if (not QuestManager.hasActiveQuest(pPlayer, QuestManager.quests.FS_VILLAGE_ELDER)) then
		local pGhost = CreatureObject(pPlayer):getPlayerObject()

		if (pGhost == nil) then
			return
		end

		QuestManager.activateQuest(pPlayer, QuestManager.quests.FS_VILLAGE_ELDER)
		VillageJediManagerCommon.setJediProgressionScreenPlayState(pPlayer, VILLAGE_JEDI_PROGRESSION_HAS_VILLAGE_ACCESS)
		CreatureObject(pPlayer):sendSystemMessage("@quest/force_sensitive/intro:force_sensitive")

		if (not PlayerObject(pGhost):isJedi()) then
			PlayerObject(pGhost):setJediState(1)
		end

		awardSkill(pPlayer, "force_title_jedi_novice")

		-- Grant the full force sensitive skill trees immediately on village entry (for now, testing).
		awardSkill(pPlayer, "force_sensitive_combat_prowess_master")
		awardSkill(pPlayer, "force_sensitive_crafting_mastery_master")
		awardSkill(pPlayer, "force_sensitive_enhanced_reflexes_master")
		awardSkill(pPlayer, "force_sensitive_heightened_senses_master")
	end
end

return GoToDathomir
