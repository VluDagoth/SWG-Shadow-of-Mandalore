ForceShrineMenuComponent = {}

function ForceShrineMenuComponent:fillObjectMenuResponse(pSceneObject, pMenuResponse, pPlayer)
	local menuResponse = LuaObjectMenuResponse(pMenuResponse)

	if (CreatureObject(pPlayer):hasSkill("force_title_jedi_novice")) then
		menuResponse:addRadialMenuItem(120, 3, "@jedi_trials:meditate") -- Meditate
	end

	if (CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02")) then
		menuResponse:addRadialMenuItem(121, 3, "@force_rank:recover_jedi_items") -- Recover Jedi Items
	end

end

function ForceShrineMenuComponent:handleObjectMenuSelect(pObject, pPlayer, selectedID)
	if (pPlayer == nil or pObject == nil) then
		return 0
	end

	if (selectedID == 120 and CreatureObject(pPlayer):hasSkill("force_title_jedi_novice")) then
		if (CreatureObject(pPlayer):getPosture() ~= CROUCHED) then
			CreatureObject(pPlayer):sendSystemMessage("@jedi_trials:show_respect") -- Must respect
		else
			self:doMeditate(pObject, pPlayer)
		end
	elseif (selectedID == 121 and CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02")) then
		self:recoverRobe(pObject, pPlayer)
	end

	return 0
end

function ForceShrineMenuComponent:doMeditate(pObject, pPlayer)
	-- The native personal-trial service owns site selection, prepublication
	-- registration, phase authority, and physical cleanup. Legacy shrine logic
	-- remains byte-for-byte reachable when the native mode is inactive or this
	-- player is not an eligible/persisted personal-trial candidate.
	if CreatureObject(pPlayer):usesPersonalJediTrialShrine(pObject) then
		local transitionCode, confirmation, council =
				CreatureObject(pPlayer):preparePersonalJediKnightTransition(pObject)
		if transitionCode == 0 and confirmation ~= nil and confirmation ~= "" and (council == 1 or council == 2) then
			local sui = SuiMessageBox.new("ForceShrineMenuComponent", "confirmKnightTransition")
			sui.setTitle("@custom_knight_frs:shrine_final_title")
			sui.setPrompt(council == 1 and "@custom_knight_frs:shrine_final_prompt_light" or "@custom_knight_frs:shrine_final_prompt_dark")
			sui.setOkButtonText("@custom_knight_frs:accept")
			sui.setCancelButtonText("@custom_knight_frs:not_yet")
			sui.setTargetNetworkId(SceneObject(pObject):getObjectID())
			sui.setForceCloseDistance(8)
			sui.setStoredData("confirmation", confirmation)
			sui.setStoredData("council", tostring(council))
			sui.sendTo(pPlayer)
			return
		elseif transitionCode == 0 then
			CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:shrine_council_invalid")
			return
		elseif transitionCode == 1 then
			self:presentKnightCompletion(pObject, pPlayer)
			return
		elseif transitionCode == 2 then
			CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:shrine_transition_resume")
			return
		elseif transitionCode ~= 5 then
			CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:shrine_final_reconcile_failed")
			return
		end
		local result = CreatureObject(pPlayer):startNextPersonalJediTrial(pObject)
		if result == 0 then
			CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trial_site_prepared")
		elseif result == 6 or result == 7 then
			CreatureObject(pPlayer):sendSystemMessage("Your Knight Trial site is still clearing. Wait a few seconds, then meditate again. Completed trials remain saved.")
		elseif result == 8 then
			CreatureObject(pPlayer):sendSystemMessage("No safe Knight Trial location was found near this shrine. Try another shrine. Completed trials remain saved.")
		elseif result == 12 then
			CreatureObject(pPlayer):sendSystemMessage("Trial 3 begins at a Force Shrine on Dathomir. Travel there, kneel, and meditate.")
		elseif result == 5 then
			CreatureObject(pPlayer):sendSystemMessage("Complete all of your same-side Jedi Master training before starting the next Knight Trial.")
		elseif result == 14 then
			CreatureObject(pPlayer):sendSystemMessage("Your saved Knight Trials follow a different side of the Force than your current Jedi Master training. Your completed trials have not been changed. Contact an administrator for help.")
		elseif result == 9 then
			CreatureObject(pPlayer):sendSystemMessage("The Knight Trial site could not be prepared. Once the old site clears, meditate again for a new named waypoint. Completed trials remain saved.")
		elseif result == 13 then
			return -- Native owner/generation-bound restart confirmation is displayed.
		else
			CreatureObject(pPlayer):sendSystemMessage("The shrine could not start your Knight Trial (code " .. tostring(result) .. "). Please report this code to an administrator. Completed trials remain saved.")
		end
		return
	end

	if CreatureObject(pPlayer):usesNativeKnightTrials() and CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02") then
		CreatureObject(pPlayer):sendSystemMessage("Complete your Jedi Master training before beginning the new Knight Trials. If you have already completed it, contact an administrator.")
		return
	end

	if CustomJediUnlock ~= nil and CustomJediUnlock:isManagedPrePadawan(pPlayer) then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:padawan_path_old_man")
		return
	end

	if (tonumber(readScreenPlayData(pPlayer, "KnightTrials", "completedTrials")) == 1 and not CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_03")) then
		KnightTrials:resetCompletedTrialsToStart(pPlayer)
	end

	if (JediTrials:isOnKnightTrials(pPlayer)) then
		local pPlayerShrine = KnightTrials:getTrialShrine(pPlayer)

		if (pPlayerShrine ~= nil and pObject ~= pPlayerShrine) then
			local correctShrineZone = SceneObject(pPlayerShrine):getZoneName()
			if (correctShrineZone ~= SceneObject(pObject):getZoneName()) then
				local messageString = LuaStringIdChatParameter("@jedi_trials:knight_shrine_reminder")
				messageString:setTO(getStringId("@jedi_trials:" .. correctShrineZone))
				CreatureObject(pPlayer):sendSystemMessage(messageString:_getObject())
			else
				CreatureObject(pPlayer):sendSystemMessage("@jedi_trials:knight_shrine_wrong")
			end
			return
		end

		local currentTrial = JediTrials:getCurrentTrial(pPlayer)
		local trialsCompleted = JediTrials:getTrialsCompleted(pPlayer)

		if (currentTrial == 0 and trialsCompleted == 0) then
			local sui = SuiMessageBox.new("KnightTrials", "startNextKnightTrial")
			sui.setTitle("@jedi_trials:knight_trials_title")
			sui.setPrompt("@jedi_trials:knight_trials_start_query")
			sui.setOkButtonText("@jedi_trials:button_yes")
			sui.setCancelButtonText("@jedi_trials:button_no")
			sui.sendTo(pPlayer)
		else
			KnightTrials:showCurrentTrial(pPlayer)
		end
	else
		CreatureObject(pPlayer):sendSystemMessage("@jedi_trials:force_shrine_wisdom_" .. getRandomNumber(1, 15))
	end
end

function ForceShrineMenuComponent:confirmKnightTransition(pPlayer, pSui, eventIndex, args)
	if eventIndex == 1 or pPlayer == nil or pSui == nil then
		return
	end
	local pPageData = LuaSuiBoxPage(pSui):getSuiPageData()
	if pPageData == nil then
		return
	end
	local pageData = LuaSuiPageData(pPageData)
	local confirmation = pageData:getStoredData("confirmation")
	local pShrine = getSceneObject(pageData:getTargetNetworkId())
	if confirmation == nil or confirmation == "" or pShrine == nil then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:shrine_stale")
		return
	end
	local result = CreatureObject(pPlayer):confirmPersonalJediKnightTransition(
			pShrine, confirmation)
	if result == 1 then
		self:presentKnightCompletion(pShrine, pPlayer)
	elseif result == 2 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:shrine_projection_pending")
	else
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:shrine_confirm_failed")
	end
end

function ForceShrineMenuComponent:presentKnightCompletion(pShrine, pPlayer)
	local presentation, council =
			CreatureObject(pPlayer):presentPersonalJediKnightTransition(pShrine)
	if presentation == 1 then
		if council == 1 then
			CreatureObject(pPlayer):playMusicMessage("sound/music_become_light_jedi.snd")
		else
			CreatureObject(pPlayer):playMusicMessage("sound/music_become_dark_jedi.snd")
		end
		CreatureObject(pPlayer):sendSystemMessage(council == 1 and
				"@custom_knight_frs:shrine_complete_light" or
				"@custom_knight_frs:shrine_complete_dark")
	elseif presentation == 0 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:shrine_guidance_failed")
	end
	if presentation > 0 then
		CreatureObject(pPlayer):sendSystemMessage(council == 1 and
				"@custom_knight_frs:shrine_guidance_light" or
				"@custom_knight_frs:shrine_guidance_dark")
	end
end

function ForceShrineMenuComponent:recoverRobe(pObject, pPlayer)
	local result = CreatureObject(pPlayer):recoverPersonalJediEarnedRobe(pObject)
	if result == 0 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:robe_restored")
	elseif result == 1 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:robe_none_pending")
	elseif result == 6 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:robe_inventory_full")
	elseif result >= 0 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:robe_reconcile")
	elseif result == -1 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:robe_kneel_close")
	elseif result == -2 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:robe_invalid")
	elseif result == -3 then
		-- Native progression is inactive; this is the sole legacy fallback.
		self:recoverLegacyRobe(pPlayer)
	else
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:robe_unknown_failure")
	end
end

function ForceShrineMenuComponent:recoverLegacyRobe(pPlayer)
	local pInventory = SceneObject(pPlayer):getSlottedObject("inventory")
	if (pInventory == nil) then
		return
	end
	if (SceneObject(pInventory):isContainerFullRecursive()) then
		CreatureObject(pPlayer):sendSystemMessage("@jedi_spam:inventory_full_jedi_robe")
		return
	end
	local robeTemplate
	if (CreatureObject(pPlayer):hasSkill("jedi_dark_side_master_master")) then
		robeTemplate = "object/tangible/wearables/robe/robe_jedi_dark_s01.iff"
	elseif (CreatureObject(pPlayer):hasSkill("jedi_light_side_master_master")) then
		robeTemplate = "object/tangible/wearables/robe/robe_jedi_light_s01.iff"
	else
		robeTemplate = "object/tangible/wearables/robe/robe_jedi_padawan.iff"
	end
	giveItem(pInventory, robeTemplate, -1)
	CreatureObject(pPlayer):sendSystemMessage("@force_rank:items_recovered")
end
