EarnedFrsTrainer = {
	READY = 0,
	COMPLETE = 1,
	DISABLED = 2,
	INVALID_PLAYER = 3,
	INVALID_TRAINER = 4,
	NOT_MEMBER = 5,
	MAX_RANK = 6,
	INSUFFICIENT_XP = 7,
	STALE_QUOTE = 8,
	CORRUPT_STATE = 9,
	PROJECTION_PENDING = 10,
	STRINGS = {
		trainer_benefits = "@custom_knight_frs:trainer_benefits",
		trainer_complete = "@custom_knight_frs:trainer_complete",
		trainer_confirmation_expiry = "@custom_knight_frs:trainer_confirmation_expiry",
		trainer_cost = "@custom_knight_frs:trainer_cost",
		trainer_current_rank = "@custom_knight_frs:trainer_current_rank",
		trainer_max_rank = "@custom_knight_frs:trainer_max_rank",
		trainer_need = "@custom_knight_frs:trainer_need",
		trainer_next_benefits = "@custom_knight_frs:trainer_next_benefits",
		trainer_rank = "@custom_knight_frs:trainer_rank",
		trainer_remaining_xp = "@custom_knight_frs:trainer_remaining_xp",
		trainer_spend = "@custom_knight_frs:trainer_spend",
		trainer_train = "@custom_knight_frs:trainer_train",
		trainer_xp_label = "@custom_knight_frs:trainer_xp_label",
		trainer_xp_name = "@custom_knight_frs:trainer_xp_name",
		trainer_xp_to_train = "@custom_knight_frs:trainer_xp_to_train",
	},
}

function EarnedFrsTrainer:text(key)
	return getStringId(self.STRINGS[key])
end

function EarnedFrsTrainer:rankSummary(title, rank, experience)
	return self:text("trainer_current_rank") .. title .. " (" ..
			self:text("trainer_rank") .. tostring(rank) .. "). " ..
			self:text("trainer_xp_label") .. tostring(experience) .. ". "
end

function EarnedFrsTrainer:getRankDefinition(council, rank)
	local definition = earnedFrsRankDefinitions and earnedFrsRankDefinitions[rank]
	if (definition == nil) then
		return nil
	end
	return council == 1 and definition.light or (council == 2 and definition.dark or nil)
end

function EarnedFrsTrainer:getQuote(pPlayer, pNpc)
	if (pPlayer == nil or pNpc == nil) then
		return self.INVALID_TRAINER, "0", 0, -1, -1, 0, 0
	end

	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if (pGhost == nil) then
		return self.INVALID_PLAYER, "0", 0, -1, -1, 0, 0
	end

	return PlayerObject(pGhost):getEarnedFrsTrainingQuote(pNpc)
end

function EarnedFrsTrainer:mayDiscuss(pPlayer, pNpc)
	if (pPlayer == nil or pNpc == nil) then
		return false
	end
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if (pGhost == nil) then
		return false
	end

	-- Conversation probing is deliberately read-only. Native eligibility requires
	-- the earned-mode latch, a committed member snapshot, and the assigned trainer.
	-- The actual selection is the first operation allowed to create a quote.
	return PlayerObject(pGhost):canDiscussEarnedFrsTraining(pNpc)
end

function EarnedFrsTrainer:open(pPlayer, pNpc)
	local code, nonce, council, currentRank, nextRank, cost, experience =
			self:getQuote(pPlayer, pNpc)
	if (code == self.MAX_RANK) then
		local currentDefinition = self:getRankDefinition(council, currentRank)
		local currentTitle = currentDefinition and currentDefinition.title or ("rank " .. tostring(currentRank))
		CreatureObject(pPlayer):sendSystemMessage(self:rankSummary(currentTitle,
				currentRank, experience) .. self:text("trainer_max_rank"))
		return
	elseif (code == self.INSUFFICIENT_XP) then
		local currentDefinition = self:getRankDefinition(council, currentRank)
		local nextDefinition = self:getRankDefinition(council, nextRank)
		local currentTitle = currentDefinition and currentDefinition.title or ("rank " .. tostring(currentRank))
		local nextTitle = nextDefinition and nextDefinition.title or ("rank " .. tostring(nextRank))
		local nextBenefits = nextDefinition and nextDefinition.benefits or "Benefits will be confirmed by the trainer."
		CreatureObject(pPlayer):sendSystemMessage(self:rankSummary(currentTitle,
				currentRank, experience) .. self:text("trainer_need") .. tostring(cost) ..
				self:text("trainer_xp_to_train") .. nextTitle .. ". " ..
				self:text("trainer_next_benefits") .. nextBenefits)
		return
	elseif (code == self.PROJECTION_PENDING) then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trainer_projection_pending")
		return
	elseif (code ~= self.READY) then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trainer_unavailable")
		return
	end
	local nextDefinition = self:getRankDefinition(council, nextRank)
	if (nextDefinition == nil) then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trainer_definitions_unavailable")
		return
	end

	-- The nonce deliberately remains an opaque string. Lua numbers cannot safely
	-- carry every native 64-bit transaction identifier.
	local sui = SuiListBox.new("EarnedFrsTrainer", "confirmCallback")
	sui.setTitle("@custom_knight_frs:trainer_title")
	local currentDefinition = self:getRankDefinition(council, currentRank)
	local currentTitle = currentDefinition and currentDefinition.title or ("rank " .. tostring(currentRank))
	sui.setPrompt(self:rankSummary(currentTitle, currentRank, experience) .. "\n" ..
			self:text("trainer_train") .. nextDefinition.title .. " (" ..
			self:text("trainer_rank") .. tostring(nextRank) .. ")?\n" ..
			self:text("trainer_cost") .. tostring(cost) .. " " .. self:text("trainer_xp_name") ..
			"\n" .. self:text("trainer_next_benefits") .. nextDefinition.benefits ..
			"\n" .. self:text("trainer_confirmation_expiry"))
	sui.setTargetNetworkId(SceneObject(pNpc):getObjectID())
	sui.setForceCloseDistance(10)
	sui.setOkButtonText("@custom_knight_frs:trainer_train_button")
	sui.setStoredData("council", tostring(council))
	sui.add(self:text("trainer_spend") .. tostring(cost) .. " " ..
			self:text("trainer_xp_name"), nonce)
	sui.sendTo(pPlayer)
end

function EarnedFrsTrainer:confirmCallback(pPlayer, pSui, eventIndex, rowIndex)
	if (eventIndex == 1 or pPlayer == nil or pSui == nil) then
		return
	end

	local selectedRow = tonumber(rowIndex)
	if (selectedRow == nil or selectedRow < 0) then
		return
	end

	local pPageData = LuaSuiBoxPage(pSui):getSuiPageData()
	if (pPageData == nil) then
		return
	end
	local pageData = LuaSuiPageData(pPageData)
	local nonce = pageData:getStoredData(tostring(selectedRow))
	if (nonce == nil or nonce == "") then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trainer_quote_invalid")
		return
	end

	local pNpc = getSceneObject(pageData:getTargetNetworkId())
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if (pGhost == nil) then
		return
	end

	local code, currentRank, experience =
			PlayerObject(pGhost):commitEarnedFrsTraining(pNpc, nonce)
	if (code == self.COMPLETE) then
		local council = tonumber(pageData:getStoredData("council"))
		local currentDefinition = self:getRankDefinition(council, currentRank)
		local currentTitle = currentDefinition and currentDefinition.title or ("rank " .. tostring(currentRank))
		local benefits = currentDefinition and currentDefinition.benefits or "Your rank benefits will be confirmed after relog."
		CreatureObject(pPlayer):sendSystemMessage(currentTitle .. " " ..
				self:text("trainer_complete") .. self:text("trainer_current_rank") ..
				tostring(currentRank) .. ". " .. self:text("trainer_remaining_xp") ..
				tostring(experience) .. ". " .. self:text("trainer_benefits") .. benefits)
	elseif (code == self.PROJECTION_PENDING) then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trainer_payment_pending")
	elseif (code == self.STALE_QUOTE or code == self.INVALID_TRAINER) then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trainer_quote_expired")
	else
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trainer_commit_failed")
	end
end
