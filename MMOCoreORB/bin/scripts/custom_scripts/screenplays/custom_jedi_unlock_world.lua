local QuestManager = require("managers.quest.quest_manager")

function CustomJediUnlock:start()
	self:spawnWorldLocation("oldMan", CustomJediUnlockConfig.world.oldMan)
	self:spawnWorldLocation("falon", CustomJediUnlockConfig.world.falon)
	self:spawnWorldLocation("jarek", CustomJediUnlockConfig.world.jarek)
	self:spawnWorldLocation("survival", CustomJediUnlockConfig.world.survival)
	self:spawnWorldLocation("village", CustomJediUnlockConfig.world.village)
end

function CustomJediUnlock:spawnWorldLocation(role, location)
	local pArea = spawnActiveArea(location.zone, "object/active_area.iff", location.x, 0, location.y, location.radius, 0)
	if pArea == nil then
		printLuaError("CustomJediUnlock failed to create active area: " .. role)
		return
	end

	local roleCodes = { oldMan = 1, falon = 2, jarek = 3, survival = 4, village = 5 }
	writeData(tostring(SceneObject(pArea):getObjectID()) .. ":CustomJediUnlock:areaRole", roleCodes[role] or 0)
	createObserver(ENTEREDAREA, self.className, "enteredProgressionArea", pArea)
	createObserver(EXITEDAREA, self.className, "exitedProgressionArea", pArea)
	local z = getTerrainHeight(pArea, location.x, location.y)

	if role == "oldMan" then
		-- Native respawn reuses this same NPC/object ID; it does not duplicate
		-- the camp or reset any player's progression. Keep a recovery timer even
		-- though ordinary direct/area attacks are blocked by the template.
		local pOldMan = spawnMobile(location.zone, "custom_jedi_old_man", 60, location.x, z, location.y, 180, 0)
		spawnSceneObject(location.zone, "object/tangible/camp/camp_tent_s2.iff", location.x + 5, z, location.y + 3, 0, math.rad(35))
		spawnSceneObject(location.zone, "object/tangible/camp/campfire_logs_smoldering.iff", location.x + 2, z, location.y - 2, 0, 0)
		if pOldMan ~= nil then
			-- Explicit runtime guard also protects spawns while a server still
			-- has the earlier creature template cached.
			CreatureObject(pOldMan):setPvpStatusBitmask(0)
			writeData("CustomJediUnlock:oldMan", SceneObject(pOldMan):getObjectID())
			print("Vlu Old Man: protected world trainer ready on Rori.")
		else
			printLuaError("Vlu Old Man: world trainer failed to spawn.")
		end
	elseif role == "falon" then
		-- The recoverable quest object must not be the real training-saber
		-- container: that template exposes its crystal slot through the normal
		-- Open radial.  Use a dedicated inert pedestal as the interaction target
		-- and registered static objects for the non-interactive visual display.
		local pPedestal = spawnSceneObject(location.zone, "object/tangible/ui/ui_char_cust_pedestal.iff", location.x, z + 1.2, location.y, 0, math.rad(25))
		spawnSceneObject(location.zone, "object/static/item/item_newbie_crate.iff", location.x, z, location.y, 0, math.rad(25))
		spawnSceneObject(location.zone, "object/static/item/wp_mle_sword_lightsaber_leather.iff", location.x, z + 1.2, location.y, 0, math.rad(25))
		if pPedestal ~= nil then
			SceneObject(pPedestal):setCustomObjectName("Falon Grey's Broken Lightsaber")
			TangibleObject(pPedestal):setLuaStringData("customJediRole", "falon_world")
			SceneObject(pPedestal):playEffect("clienteffect/pl_force_generic.cef", "")
		end
	elseif role == "jarek" then
		spawnSceneObject(location.zone, "object/tangible/camp/camp_tent_s2.iff", location.x + 7, z, location.y + 4, 0, math.rad(210))
		spawnSceneObject(location.zone, "object/tangible/container/loot/placable_loot_crate.iff", location.x - 3, z, location.y + 2, 0, math.rad(15))
	elseif role == "survival" then
		local pBeacon = spawnSceneObject(location.zone, "object/tangible/item/quest/force_sensitive/fs_sculpture_1.iff", location.x, z, location.y, 0, 0)
		if pBeacon ~= nil then
			SceneObject(pBeacon):setCustomObjectName("Ancient Jedi Training Device")
			TangibleObject(pBeacon):setLuaStringData("customJediRole", "survival_beacon")
		end
	elseif role == "village" then
		local pDevice = spawnSceneObject(location.zone, "object/tangible/item/quest/force_sensitive/fs_sculpture_2.iff", location.x, z, location.y, 0, 0)
		if pDevice ~= nil then
			SceneObject(pDevice):setCustomObjectName("Corrupted Force Focusing Device")
			TangibleObject(pDevice):setLuaStringData("customJediRole", "mellichae_device")
			SceneObject(pDevice):playEffect("clienteffect/pl_force_dark.cef", "")
		end
	end
end

function CustomJediUnlock:enteredProgressionArea(pArea, pPlayer)
	if pArea == nil or pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return 0 end
	local roles = { [1] = "oldMan", [2] = "falon", [3] = "jarek", [4] = "survival", [5] = "village" }
	local role = roles[readData(tostring(SceneObject(pArea):getObjectID()) .. ":CustomJediUnlock:areaRole")]
	local stage = self:getStage(pPlayer)

	if role == "oldMan" then
		self:handleOldManArrival(pPlayer)
	elseif role == "jarek" and stage == CustomJediUnlockConfig.stages.JAREK_SENT then
		self:spawnPersonalJarek(pPlayer)
	end
	return 0
end

function CustomJediUnlock:exitedProgressionArea(pArea, pPlayer)
	if pArea == nil or pPlayer == nil or not SceneObject(pPlayer):isPlayerCreature() then return 0 end
	local roles = { [1] = "oldMan", [2] = "falon", [3] = "jarek", [4] = "survival", [5] = "village" }
	local role = roles[readData(tostring(SceneObject(pArea):getObjectID()) .. ":CustomJediUnlock:areaRole")]
	if role == "survival" and self:read(pPlayer, "trialActive", 0) == 1 then
		self:failSurvival(pPlayer, "You left the trial grounds. The survival trial has reset.")
	elseif role == "jarek" then
		self:resetJarek(pPlayer)
	elseif role == "village" and self:read(pPlayer, "mellichaeActive", 0) == 1 then
		self:resetMellichae(pPlayer)
		CreatureObject(pPlayer):sendSystemMessage("You withdrew from Mellichae. His focusing device can be challenged again.")
	end
	return 0
end

function CustomJediUnlock:handleOldManArrival(pPlayer)
	if self:getStage(pPlayer) == CustomJediUnlockConfig.stages.GLOWY then
		CreatureObject(pPlayer):sendSystemMessage("The mysterious Old Man watches you carefully. Speak with him to begin your Force-sensitive training.")
	end
end

function CustomJediUnlock:ensureVillageAccess(pPlayer)
	if pPlayer == nil then return false end

	VillageJediManagerCommon.setJediProgressionScreenPlayState(pPlayer, VILLAGE_JEDI_PROGRESSION_HAS_VILLAGE_ACCESS)

	local villageQuest = QuestManager.quests.FS_VILLAGE_ELDER
	if not QuestManager.hasCompletedQuest(pPlayer, villageQuest) then
		QuestManager.completeQuest(pPlayer, villageQuest)
	end

	return VillageJediManagerCommon.hasJediProgressionScreenPlayState(pPlayer, VILLAGE_JEDI_PROGRESSION_HAS_VILLAGE_ACCESS) and
		QuestManager.hasCompletedQuest(pPlayer, villageQuest)
end

function CustomJediUnlock:handleOldManConversation(pPlayer)
	local stage = self:getStage(pPlayer)
	if stage == CustomJediUnlockConfig.stages.GLOWY then
		if not self:ensureFsTrainingAccess(pPlayer) then
			CreatureObject(pPlayer):sendSystemMessage("The Old Man could not open your Force-sensitive training paths. Your progression was not advanced; please report this to an administrator.")
			return
		end
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.FS_TRAINING)
		CreatureObject(pPlayer):sendSystemMessage("The Old Man recognizes your awakening and unlocks training access to all four Force-sensitive disciplines. No Force-sensitive skill boxes were granted.")
		CreatureObject(pPlayer):sendSystemMessage("Earn the appropriate FS experience and train each box normally. Master any two disciplines to continue; the other two remain optional and permanently trainable.")
	elseif stage == CustomJediUnlockConfig.stages.FS_TRAINING then
		if not self:ensureFsTrainingAccess(pPlayer) then
			CreatureObject(pPlayer):sendSystemMessage("The Old Man could not restore your Force-sensitive training paths. Please report this to an administrator.")
			return
		end
		local mastered = self:getMasteredFsTreeCount(pPlayer)
		if mastered == 1 then
			CreatureObject(pPlayer):sendSystemMessage("You have mastered one Force-sensitive discipline. Master any one of the remaining three to continue; all further training remains optional afterward.")
		else
			CreatureObject(pPlayer):sendSystemMessage("Choose any two of the four Force-sensitive disciplines. No Village phase or rotation stands between you and that training.")
		end
	elseif stage == CustomJediUnlockConfig.stages.TWO_TREES then
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.FALON_SENT)
		CreatureObject(pPlayer):sendSystemMessage("Your connection has developed sufficiently to continue. The other two disciplines are optional, and the Old Man will always train you in them.")
		CreatureObject(pPlayer):sendSystemMessage("Seek the ruins of the Jedi Temple on Dantooine. A broken weapon waits where the Force still echoes.")
		self:showProgressionPopup(pPlayer, "AN ECHO ON DANTOOINE", "Your connection to the Force has grown strong enough to continue.\n\nTravel to the ruined Jedi Temple on Dantooine. Search the ruins for Falon Grey's broken lightsaber.\n\nThe remaining Force-sensitive disciplines are optional, and the Old Man will continue training you.", "Seek the weapon")
	elseif stage == CustomJediUnlockConfig.stages.FALON_RECOVERED then
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.JAREK_SENT)
		CreatureObject(pPlayer):sendSystemMessage("The broken weapon belonged to Falon Grey. A retired relic hunter named Jarek Voss keeps Jedi artifacts at a secluded Talus homestead near 3519, 4894.")
		self:showProgressionPopup(pPlayer, "THE RELIC HUNTER", "Falon Grey's weapon cannot function without a suitable crystal.\n\nA retired Imperial relic hunter named Jarek Voss keeps confiscated Jedi artifacts at a secluded homestead on Talus near 3519, 4894. Confront him and recover the crystal he guards.", "Find Jarek Voss")
	elseif stage == CustomJediUnlockConfig.stages.YELLOW_CRYSTAL then
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.SURVIVAL_SENT)
		CreatureObject(pPlayer):sendSystemMessage("The yellow crystal answers the damaged saber, but relics alone are not enough. Seek the ancient training device on Tatooine near -2370, -6580.")
		self:showProgressionPopup(pPlayer, "THE TRIAL OF SURVIVAL", "Relics alone are not enough. You must prove that you can remain composed when overwhelmed.\n\nTravel to Tatooine near -2370, -6580 and find the Ancient Jedi Training Device. Prepare before beginning: four escalating waves will test you for up to three minutes.", "Face the trial")
	elseif stage == CustomJediUnlockConfig.stages.SURVIVAL_COMPLETE then
		if not self:ensureVillageAccess(pPlayer) then
			CreatureObject(pPlayer):sendSystemMessage("The Old Man could not open the path to the hidden Village. Your progression was not advanced; please report this to an administrator.")
			return
		end
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.VILLAGE_SENT)
		CreatureObject(pPlayer):sendSystemMessage("You have endured. The Old Man reveals the hidden Village on Dathomir. Break Mellichae's hold over it and recover the focusing assembly he guards.")
		self:showProgressionPopup(pPlayer, "THE HIDDEN VILLAGE", "The Old Man reveals the hidden Force-sensitive Village on Dathomir near 5291, -4126.\n\nFind and disrupt Mellichae's corrupted Force focusing device. Its destruction will draw him out for your personal final confrontation.", "Confront Mellichae")
	elseif stage == CustomJediUnlockConfig.stages.FALON_SENT then
		CreatureObject(pPlayer):sendSystemMessage("Falon Grey's broken weapon still waits among the Dantooine Jedi Temple ruins.")
	elseif stage == CustomJediUnlockConfig.stages.JAREK_SENT then
		CreatureObject(pPlayer):sendSystemMessage("Jarek Voss keeps his stolen relics at the secluded Talus homestead near 3519, 4894.")
	elseif stage == CustomJediUnlockConfig.stages.SURVIVAL_SENT then
		CreatureObject(pPlayer):sendSystemMessage("The ancient Tatooine training device near -2370, -6580 awaits your survival trial.")
	elseif stage == CustomJediUnlockConfig.stages.VILLAGE_SENT then
		CreatureObject(pPlayer):sendSystemMessage("Mellichae's dark focusing device binds the hidden Village. Disrupt it and face him personally.")
	elseif stage == CustomJediUnlockConfig.stages.SABER_READY then
		CreatureObject(pPlayer):sendSystemMessage("You possess every part of Falon Grey's weapon. Use the broken saber's radial menu to repair it.")
	end

	self:recoverMissingProgressionItems(pPlayer)
end

function CustomJediUnlock:getInventory(pPlayer)
	return SceneObject(pPlayer):getSlottedObject("inventory")
end

function CustomJediUnlock:findQuestItem(pPlayer, role)
	local pInventory = self:getInventory(pPlayer)
	if pInventory == nil then return nil end
	for i = 0, SceneObject(pInventory):getContainerObjectsSize() - 1 do
		local pItem = SceneObject(pInventory):getContainerObject(i)
		if pItem ~= nil and TangibleObject(pItem):getLuaStringData("customJediRole") == role and
			TangibleObject(pItem):getLuaStringData("customJediOwner") == tostring(SceneObject(pPlayer):getObjectID()) then
			return pItem
		end
	end
	return nil
end

function CustomJediUnlock:isOwnedQuestItem(pPlayer, pItem, role)
	if pPlayer == nil or pItem == nil then return false end
	return TangibleObject(pItem):getLuaStringData("customJediRole") == role and
		TangibleObject(pItem):getLuaStringData("customJediOwner") == tostring(SceneObject(pPlayer):getObjectID())
end

function CustomJediUnlock:restoreRestoredSaberIdentity(pPlayer, pSaber)
	if pPlayer == nil or pSaber == nil or not SceneObject(pSaber):isASubChildOf(pPlayer) then return nil end
	local template = SceneObject(pSaber):getTemplateObjectPath()
	if template ~= CustomJediUnlockConfig.items.saber and template ~= CustomJediUnlockConfig.items.broken then return nil end

	-- Lua string metadata and an instance menu override are not reliable recovery
	-- anchors across every legacy object/restart path.  The screenplay's saved
	-- object ID is persistent, so validate that exact object is still held by the
	-- same player and is one of the two known restored-saber templates, then
	-- rehydrate the runtime identity needed by the quest radial.
	TangibleObject(pSaber):setLuaStringData("customJediRole", "restored_saber")
	TangibleObject(pSaber):setLuaStringData("customJediOwner", tostring(SceneObject(pPlayer):getObjectID()))
	SceneObject(pSaber):setObjectMenuComponent("CustomJediUnlockMenuComponent")
	return pSaber
end

function CustomJediUnlock:findOwnedRestoredSaber(pPlayer)
	if pPlayer == nil then return nil end

	local savedID = self:read(pPlayer, "restoredSaberID", 0)
	if savedID > 0 then
		local pSaved = getSceneObject(savedID)
		local pRestored = self:restoreRestoredSaberIdentity(pPlayer, pSaved)
		if pRestored ~= nil then return pRestored end
	end

	local pInventorySaber = self:findQuestItem(pPlayer, "restored_saber")
	if pInventorySaber ~= nil then
		SceneObject(pInventorySaber):setObjectMenuComponent("CustomJediUnlockMenuComponent")
		return pInventorySaber
	end

	-- A failed repair from the original implementation could leave its partial
	-- result equipped. Find it so repair can either reuse the current template
	-- or safely replace the obsolete template after the player unequips it.
	local pEquipped = SceneObject(pPlayer):getSlottedObject("hold_r")
	if self:isOwnedQuestItem(pPlayer, pEquipped, "restored_saber") then
		SceneObject(pEquipped):setObjectMenuComponent("CustomJediUnlockMenuComponent")
		return pEquipped
	end

	return nil
end

function CustomJediUnlock:getOrCreateTrainingSaberContainer(pSaber)
	if pSaber == nil then return nil end
	local saber = SceneObject(pSaber)
	-- Lightsaber crystal chambers are slotted children, not ordinary container
	-- contents.  Reading getContainerObject(0) therefore reports an empty saber
	-- even when its normal saber_inv chamber already exists.
	local pExisting = saber:getSlottedObject("saber_inv")
	if pExisting ~= nil then return pExisting end

	-- Retain a recovery path for a genuinely incomplete legacy shell.  This is
	-- attempted only when the saber_inv slot is actually empty, so it cannot
	-- collide with the chamber that normal object creation already supplied.
	local pContainer = giveItem(pSaber, "object/tangible/inventory/lightsaber_inventory_training.iff", 4)
	if pContainer == nil then return nil end
	SceneObject(pContainer):setContainerOwnerID(saber:getObjectID())
	SceneObject(pContainer):setContainerInheritPermissionsFromParent(true)
	SceneObject(pContainer):setContainerDefaultDenyPermission(8)
	SceneObject(pContainer):setContainerDenyPermission("owner", 8)
	return pContainer
end

function CustomJediUnlock:giveQuestItem(pPlayer, template, role, name)
	local existing = self:findQuestItem(pPlayer, role)
	if existing ~= nil then return existing end
	local pInventory = self:getInventory(pPlayer)
	if pInventory == nil or SceneObject(pInventory):isContainerFullRecursive() then
		CreatureObject(pPlayer):sendSystemMessage("You need an empty inventory slot before this progression item can be recovered.")
		return nil
	end
	local pItem = giveItem(pInventory, template, -1, true)
	if pItem ~= nil then
		SceneObject(pItem):setCustomObjectName(name)
		SceneObject(pItem):setForceNoTrade(true)
		TangibleObject(pItem):setLuaStringData("customJediRole", role)
		TangibleObject(pItem):setLuaStringData("customJediOwner", tostring(SceneObject(pPlayer):getObjectID()))
		if role == "broken" then SceneObject(pItem):setObjectMenuComponent("CustomJediUnlockMenuComponent") end
	end
	return pItem
end

function CustomJediUnlock:recoverFalonSaber(pPlayer)
	if self:getStage(pPlayer) ~= CustomJediUnlockConfig.stages.FALON_SENT then
		CreatureObject(pPlayer):sendSystemMessage("The broken lightsaber does not answer your touch.")
		return false
	end
	if self:giveQuestItem(pPlayer, CustomJediUnlockConfig.items.broken, "broken", "Falon Grey's Broken Lightsaber") ~= nil then
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.FALON_RECOVERED)
		CreatureObject(pPlayer):sendSystemMessage("An echo of Falon Grey moves through the Force. Return the broken weapon to the Old Man.")
		self:showProgressionPopup(pPlayer, "FALON GREY'S BROKEN LIGHTSABER", "You have recovered Falon Grey's broken lightsaber.\n\nReturn to the Old Man beside the creeks southwest of Narmle on Rori. He may know what is needed to restore it.", "Return to the Old Man")
		return true
	end
	CreatureObject(pPlayer):sendSystemMessage("Falon Grey's broken lightsaber could not be recovered. Make sure your inventory has room and try again.")
	return false
end

function CustomJediUnlock:isPadawanProgressionComplete(pPlayer)
	if pPlayer == nil then return false end
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	return CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_01") and
		CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02") and
		CreatureObject(pPlayer):hasSkill("jedi_padawan_novice") and
		tonumber(readScreenPlayData(pPlayer, "PadawanTrials", "completedTrials")) == 1 and
		pGhost ~= nil and PlayerObject(pGhost):getJediState() >= 2
end

function CustomJediUnlock:repairPadawanProgressionInvariants(pPlayer)
	if pPlayer == nil then return false end
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return false end

	-- JediTrials owns the one-time robe, mail, announcement, and completion
	-- effects. Repair only the gameplay invariants here so a fresh grant can be
	-- verified and a stage-15 recovery cannot duplicate those rewards.
	if not CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_01") then
		awardSkill(pPlayer, "force_title_jedi_rank_01")
	end
	if not CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02") then
		awardSkill(pPlayer, "force_title_jedi_rank_02")
	end
	if not CreatureObject(pPlayer):hasSkill("jedi_padawan_novice") then
		awardSkill(pPlayer, "jedi_padawan_novice")
	end
	if not CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_02") or
		not CreatureObject(pPlayer):hasSkill("jedi_padawan_novice") then return false end

	if tonumber(readScreenPlayData(pPlayer, "PadawanTrials", "completedTrials")) ~= 1 then
		writeScreenPlayData(pPlayer, "PadawanTrials", "completedTrials", 1)
	end
	if PlayerObject(pGhost):getJediState() < 2 then PlayerObject(pGhost):setJediState(2) end
	return self:isPadawanProgressionComplete(pPlayer)
end

function CustomJediUnlock:recoverMissingProgressionItems(pPlayer)
	local stage = self:getStage(pPlayer)
	if stage >= CustomJediUnlockConfig.stages.VILLAGE_SENT and stage < CustomJediUnlockConfig.stages.PADAWAN then
		self:ensureVillageAccess(pPlayer)
	end
	if stage == CustomJediUnlockConfig.stages.PADAWAN then
		if not self:isPadawanProgressionComplete(pPlayer) then
			self:completePadawanProgression(pPlayer)
		else
			local pCompletedSaber = self:findOwnedRestoredSaber(pPlayer)
			if pCompletedSaber ~= nil then
				SceneObject(pCompletedSaber):setObjectMenuComponent("LightsaberObjectMenuComponent")
			end
		end
		return
	end
	local pSavedSaber = nil
	if stage >= CustomJediUnlockConfig.stages.SABER_READY and stage < CustomJediUnlockConfig.stages.PADAWAN then
		pSavedSaber = self:findOwnedRestoredSaber(pPlayer)
	end
	local interruptedIgnition = stage >= CustomJediUnlockConfig.stages.SABER_READY and
		stage < CustomJediUnlockConfig.stages.PADAWAN and
		tonumber(readScreenPlayData(pPlayer, "PadawanTrials", "completedTrials")) == 1 and
		pSavedSaber ~= nil
	if interruptedIgnition then
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.SABER_REPAIRED)
		self:write(pPlayer, "restoredSaberID", SceneObject(pSavedSaber):getObjectID())
		-- A previous login may have restored the consumed inputs after failing to
		-- find an equipped saber. Remove only those owner-tagged recovery copies;
		-- the installed crystal remains safely inside the restored saber.
		for _, role in ipairs({ "broken", "yellow_crystal", "lens" }) do
			local pItem = self:findQuestItem(pPlayer, role)
			if pItem ~= nil then self:destroyQuestItem(pItem) end
		end
		self:completePadawanProgression(pPlayer)
		return
	end
	if stage == CustomJediUnlockConfig.stages.SABER_REPAIRED then
		local pSaber = pSavedSaber
		if pSaber ~= nil then
			self:write(pPlayer, "restoredSaberID", SceneObject(pSaber):getObjectID())
			-- Finish cleanup if a disconnect occurred after the durable repaired
			-- stage was saved but before the obsolete inputs were removed.
			local pBroken = self:findQuestItem(pPlayer, "broken")
			local pLens = self:findQuestItem(pPlayer, "lens")
			if pBroken ~= nil then self:destroyQuestItem(pBroken) end
			if pLens ~= nil then self:destroyQuestItem(pLens) end
			self:finishPadawanIgnition(pPlayer, pSaber)
			return
		end
		-- The result was lost before Padawan completed. Return to the last fully
		-- recoverable input state; owner-bound inputs can then be remade safely.
		self:write(pPlayer, "stage", CustomJediUnlockConfig.stages.SABER_READY)
		stage = CustomJediUnlockConfig.stages.SABER_READY
	end
	if stage >= CustomJediUnlockConfig.stages.FALON_RECOVERED and stage < CustomJediUnlockConfig.stages.SABER_REPAIRED then
		self:giveQuestItem(pPlayer, CustomJediUnlockConfig.items.broken, "broken", "Falon Grey's Broken Lightsaber")
	end
	if stage >= CustomJediUnlockConfig.stages.YELLOW_CRYSTAL and stage < CustomJediUnlockConfig.stages.SABER_REPAIRED then
		self:giveYellowCrystal(pPlayer)
	end
	if stage >= CustomJediUnlockConfig.stages.LENS_OBTAINED and stage < CustomJediUnlockConfig.stages.SABER_REPAIRED then
		self:giveQuestItem(pPlayer, CustomJediUnlockConfig.items.lens, "lens", "Falon Grey's Lightsaber Focusing Lens")
	elseif stage == CustomJediUnlockConfig.stages.MELLICHAE_COMPLETE then
		if self:giveQuestItem(pPlayer, CustomJediUnlockConfig.items.lens, "lens", "Falon Grey's Lightsaber Focusing Lens") ~= nil then
			self:setStage(pPlayer, CustomJediUnlockConfig.stages.SABER_READY)
		end
	end
end

function CustomJediUnlock:spawnPersonalJarek(pPlayer)
	local playerID = SceneObject(pPlayer):getObjectID()
	local activeID = readData(playerID .. ":CustomJediUnlock:jarek")
	if activeID > 0 and getSceneObject(activeID) ~= nil then return end
	local loc = CustomJediUnlockConfig.world.jarek
	local z = getTerrainHeight(pPlayer, loc.x, loc.y)
	local pJarek = spawnMobile(loc.zone, "custom_jedi_jarek_voss", 0, loc.x + 5, z, loc.y, 180, 0)
	if pJarek == nil then return end
	TangibleObject(pJarek):setLuaStringData("customJediOwnerID", tostring(playerID))
	TangibleObject(pJarek):setLuaStringData("customJediRole", "jarek")
	writeData(playerID .. ":CustomJediUnlock:jarek", SceneObject(pJarek):getObjectID())
	CreatureObject(pJarek):engageCombat(pPlayer)
	CreatureObject(pPlayer):sendSystemMessage("Jarek Voss recognizes what you seek and draws his weapon to defend his collection.")
end

function CustomJediUnlock:resetJarek(pPlayer)
	if pPlayer == nil then return end
	local key = SceneObject(pPlayer):getObjectID() .. ":CustomJediUnlock:jarek"
	local pJarek = getSceneObject(readData(key))
	if pJarek ~= nil then SceneObject(pJarek):destroyObjectFromWorld() end
	deleteData(key)
end

function CustomJediUnlock:giveYellowCrystal(pPlayer)
	local pCrystal = self:giveQuestItem(pPlayer, CustomJediUnlockConfig.items.crystal, "yellow_crystal", "Yellow Lightsaber Color Crystal")
	if pCrystal ~= nil then
		local crystal = LuaLightsaberCrystalComponent(pCrystal)
		crystal:setColor(29)
		crystal:updateCrystal(29)
	end
	return pCrystal
end

function CustomJediUnlock:onJarekKilled(pPlayer, pVictim)
	if self:getStage(pPlayer) ~= CustomJediUnlockConfig.stages.JAREK_SENT then return end
	local owner = TangibleObject(pVictim):getLuaStringData("customJediOwnerID")
	if owner ~= tostring(SceneObject(pPlayer):getObjectID()) then return end
	self:setStage(pPlayer, CustomJediUnlockConfig.stages.YELLOW_CRYSTAL)
	if self:giveYellowCrystal(pPlayer) ~= nil then
		CreatureObject(pPlayer):sendSystemMessage("Among Voss's relics you recover a yellow lightsaber crystal. Return to the Old Man.")
		self:showProgressionPopup(pPlayer, "A YELLOW CRYSTAL", "Among Jarek Voss's relics, you recover a yellow lightsaber crystal.\n\nReturn to the Old Man beside the creeks southwest of Narmle on Rori. The crystal may answer Falon Grey's damaged weapon.", "Return to the Old Man")
	end
	deleteData(SceneObject(pPlayer):getObjectID() .. ":CustomJediUnlock:jarek")
end

function CustomJediUnlock:beginSurvivalTrial(pPlayer)
	if self:getStage(pPlayer) ~= CustomJediUnlockConfig.stages.SURVIVAL_SENT or self:read(pPlayer, "trialActive", 0) == 1 then return end
	if not self:isWithinProgressionArea(pPlayer, CustomJediUnlockConfig.world.survival) then
		CreatureObject(pPlayer):sendSystemMessage("You must remain at the ancient training grounds to begin this trial.")
		return
	end
	self:write(pPlayer, "trialActive", 1)
	self:write(pPlayer, "trialWave", 0)
	self:write(pPlayer, "trialKills", 0)
	CreatureObject(pPlayer):sendSystemMessage("The survival trial begins in 10 seconds. Remain within the training grounds.")
	createEvent(CustomJediUnlockConfig.survival.countdownSeconds * 1000, self.className, "startSurvivalCombat", pPlayer, "")
end

function CustomJediUnlock:startSurvivalCombat(pPlayer)
	if pPlayer == nil or self:read(pPlayer, "trialActive", 0) ~= 1 then return end
	if not self:isValidSurvivalPlayer(pPlayer) then
		self:failSurvival(pPlayer, "The survival trial could not begin because you left the grounds or became incapacitated.")
		return
	end
	self:spawnSurvivalWave(pPlayer, 1)
	for wave = 2, 4 do
		createEvent(CustomJediUnlockConfig.survival.waveFallbackSeconds[wave] * 1000, self.className, "fallbackSurvivalWave", pPlayer, tostring(wave))
	end
	createEvent(CustomJediUnlockConfig.survival.maximumSeconds * 1000, self.className, "completeSurvivalByTime", pPlayer, "")
	createEvent(2000, self.className, "monitorSurvivalTrial", pPlayer, "")
end

function CustomJediUnlock:isWithinProgressionArea(pPlayer, location)
	if pPlayer == nil or SceneObject(pPlayer):getZoneName() ~= location.zone then return false end
	local dx = SceneObject(pPlayer):getWorldPositionX() - location.x
	local dy = SceneObject(pPlayer):getWorldPositionY() - location.y
	return dx * dx + dy * dy <= location.radius * location.radius
end

function CustomJediUnlock:isValidSurvivalPlayer(pPlayer)
	return pPlayer ~= nil and not CreatureObject(pPlayer):isDead() and not CreatureObject(pPlayer):isIncapacitated() and
		self:isWithinProgressionArea(pPlayer, CustomJediUnlockConfig.world.survival)
end

function CustomJediUnlock:monitorSurvivalTrial(pPlayer)
	if pPlayer == nil or self:read(pPlayer, "trialActive", 0) ~= 1 then return end
	if not self:isValidSurvivalPlayer(pPlayer) then
		self:failSurvival(pPlayer, "The survival trial has reset because you died, became incapacitated, or left the grounds.")
		return
	end
	createEvent(2000, self.className, "monitorSurvivalTrial", pPlayer, "")
end

function CustomJediUnlock:spawnSurvivalWave(pPlayer, wave)
	if self:read(pPlayer, "trialActive", 0) ~= 1 or wave <= self:read(pPlayer, "trialWave", 0) then return end
	local waveData = CustomJediUnlockConfig.survival.waves[wave]
	if waveData == nil then return end
	self:write(pPlayer, "trialWave", wave)
	self:write(pPlayer, "trialKills", 0)
	local loc = CustomJediUnlockConfig.world.survival
	local playerID = SceneObject(pPlayer):getObjectID()
	for i = 1, waveData.count do
		local angle = (math.pi * 2 * i) / waveData.count
		local distance = 18 + (i % 3) * 4
		local x = loc.x + math.cos(angle) * distance
		local y = loc.y + math.sin(angle) * distance
		local z = getTerrainHeight(pPlayer, x, y)
		local pDroid = spawnMobile(loc.zone, waveData.template, 0, x, z, y, math.deg(angle), 0)
		if pDroid ~= nil then
			TangibleObject(pDroid):setLuaStringData("customJediOwnerID", tostring(playerID))
			TangibleObject(pDroid):setLuaStringData("customJediRole", "trial_droid")
			TangibleObject(pDroid):setLuaStringData("customJediWave", tostring(wave))
			local slot = self:read(pPlayer, "trialMobSlots", 0) + 1
			self:write(pPlayer, "trialMobSlots", slot)
			self:write(pPlayer, "trialMob_" .. slot, SceneObject(pDroid):getObjectID())
			CreatureObject(pDroid):engageCombat(pPlayer)
		end
	end
	CreatureObject(pPlayer):sendSystemMessage("Survival trial wave " .. wave .. " has begun.")
end

function CustomJediUnlock:fallbackSurvivalWave(pPlayer, args)
	local wave = tonumber(args)
	if wave ~= nil then self:spawnSurvivalWave(pPlayer, wave) end
end

function CustomJediUnlock:onTrialDroidKilled(pPlayer, pVictim)
	if self:read(pPlayer, "trialActive", 0) ~= 1 then return end
	if TangibleObject(pVictim):getLuaStringData("customJediOwnerID") ~= tostring(SceneObject(pPlayer):getObjectID()) then return end
	local wave = self:read(pPlayer, "trialWave", 0)
	if tonumber(TangibleObject(pVictim):getLuaStringData("customJediWave")) ~= wave then return end
	local kills = self:read(pPlayer, "trialKills", 0) + 1
	self:write(pPlayer, "trialKills", kills)
	local required = CustomJediUnlockConfig.survival.waves[wave].count
	if kills >= required then
		if wave >= 4 then self:completeSurvival(pPlayer) else self:spawnSurvivalWave(pPlayer, wave + 1) end
	end
end

function CustomJediUnlock:completeSurvivalByTime(pPlayer)
	if pPlayer ~= nil and self:read(pPlayer, "trialActive", 0) == 1 then
		if self:isValidSurvivalPlayer(pPlayer) then self:completeSurvival(pPlayer)
		else self:failSurvival(pPlayer, "The survival trial has reset.") end
	end
end

function CustomJediUnlock:cleanupTrialMobs(pPlayer)
	local slots = self:read(pPlayer, "trialMobSlots", 0)
	for i = 1, slots do
		local id = self:read(pPlayer, "trialMob_" .. i, 0)
		local pMob = getSceneObject(id)
		if pMob ~= nil then SceneObject(pMob):destroyObjectFromWorld() end
		deleteScreenPlayData(pPlayer, self.state, "trialMob_" .. i)
	end
	self:write(pPlayer, "trialMobSlots", 0)
end

function CustomJediUnlock:failSurvival(pPlayer, message)
	self:cleanupTrialMobs(pPlayer)
	self:write(pPlayer, "trialActive", 0)
	self:write(pPlayer, "trialWave", 0)
	if message ~= nil then CreatureObject(pPlayer):sendSystemMessage(message) end
end

function CustomJediUnlock:completeSurvival(pPlayer)
	if self:read(pPlayer, "trialActive", 0) ~= 1 then return end
	self:cleanupTrialMobs(pPlayer)
	self:write(pPlayer, "trialActive", 0)
	self:setStage(pPlayer, CustomJediUnlockConfig.stages.SURVIVAL_COMPLETE)
	CreatureObject(pPlayer):sendSystemMessage("You have endured the trial. Return to the Old Man.")
	self:showProgressionPopup(pPlayer, "THE TRIAL IS COMPLETE", "You endured the Ancient Jedi Training Device's assault.\n\nReturn to the Old Man beside the creeks southwest of Narmle on Rori. Your final trial is approaching.", "Return to the Old Man")
end

function CustomJediUnlock:beginMellichaeEncounter(pPlayer)
	if self:getStage(pPlayer) ~= CustomJediUnlockConfig.stages.VILLAGE_SENT or self:read(pPlayer, "mellichaeActive", 0) == 1 then return end
	self:write(pPlayer, "mellichaeActive", 1)
	local loc = CustomJediUnlockConfig.world.village
	local z = getTerrainHeight(pPlayer, loc.x + 12, loc.y)
	CreatureObject(pPlayer):playEffect("clienteffect/pl_force_dark.cef", "")
	CreatureObject(pPlayer):sendSystemMessage("A powerful disturbance ripples through the Force. You sense something approaching...")
	local pMellichae = spawnMobile(loc.zone, "custom_jedi_personal_mellichae", 0, loc.x + 12, z, loc.y, 270, 0)
	if pMellichae == nil then self:write(pPlayer, "mellichaeActive", 0); return end
	TangibleObject(pMellichae):setLuaStringData("customJediOwnerID", tostring(SceneObject(pPlayer):getObjectID()))
	TangibleObject(pMellichae):setLuaStringData("customJediRole", "mellichae")
	self:write(pPlayer, "mellichaeID", SceneObject(pMellichae):getObjectID())
	CreatureObject(pMellichae):engageCombat(pPlayer)
	createEvent(2000, self.className, "monitorMellichaeEncounter", pPlayer, "")
end

function CustomJediUnlock:monitorMellichaeEncounter(pPlayer)
	if pPlayer == nil or self:read(pPlayer, "mellichaeActive", 0) ~= 1 then return end
	local pMellichae = getSceneObject(self:read(pPlayer, "mellichaeID", 0))
	if pMellichae == nil then
		self:resetMellichae(pPlayer)
		return
	end
	if CreatureObject(pPlayer):isDead() or CreatureObject(pPlayer):isIncapacitated() or
		not self:isWithinProgressionArea(pPlayer, CustomJediUnlockConfig.world.village) then
		self:resetMellichae(pPlayer)
		CreatureObject(pPlayer):sendSystemMessage("Mellichae has withdrawn. Disrupt the focusing device when you are ready to try again.")
		return
	end
	createEvent(2000, self.className, "monitorMellichaeEncounter", pPlayer, "")
end

function CustomJediUnlock:resetMellichae(pPlayer)
	local pMellichae = getSceneObject(self:read(pPlayer, "mellichaeID", 0))
	if pMellichae ~= nil then SceneObject(pMellichae):destroyObjectFromWorld() end
	self:write(pPlayer, "mellichaeID", 0)
	self:write(pPlayer, "mellichaeActive", 0)
end

function CustomJediUnlock:onMellichaeKilled(pPlayer, pVictim)
	if self:getStage(pPlayer) ~= CustomJediUnlockConfig.stages.VILLAGE_SENT then return end
	if TangibleObject(pVictim):getLuaStringData("customJediOwnerID") ~= tostring(SceneObject(pPlayer):getObjectID()) then return end
	self:setStage(pPlayer, CustomJediUnlockConfig.stages.MELLICHAE_COMPLETE)
	self:write(pPlayer, "mellichaeActive", 0)
	self:write(pPlayer, "mellichaeID", 0)
	if self:giveQuestItem(pPlayer, CustomJediUnlockConfig.items.lens, "lens", "Falon Grey's Lightsaber Focusing Lens") ~= nil then
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.LENS_OBTAINED)
		self:setStage(pPlayer, CustomJediUnlockConfig.stages.SABER_READY)
		CreatureObject(pPlayer):sendSystemMessage("Mellichae carried a focusing lens marked like Falon Grey's broken weapon. Use the broken saber's radial menu to repair it.")
		self:showProgressionPopup(pPlayer, "FALON GREY'S FOCUSING LENS", "Mellichae carried the missing focusing lens. It has been recovered into your inventory.\n\nUse Falon Grey's Broken Lightsaber and select Repair Lightsaber. The broken saber, yellow crystal, and focusing lens must all be in your inventory.", "Restore the lightsaber")
	end
end

function CustomJediUnlock:destroyQuestItem(pItem)
	if pItem == nil then return end
	SceneObject(pItem):destroyObjectFromWorld()
	SceneObject(pItem):destroyObjectFromDatabase(true)
end

function CustomJediUnlock:deleteProgressionItems(pPlayer)
	for _, role in ipairs({ "broken", "yellow_crystal", "lens", "restored_saber" }) do
		local pItem = self:findQuestItem(pPlayer, role)
		if pItem ~= nil then self:destroyQuestItem(pItem) end
	end
end

function CustomJediUnlock:findRoleInContainer(pContainer, role, ownerID)
	if pContainer == nil then return nil end
	for i = 0, SceneObject(pContainer):getContainerObjectsSize() - 1 do
		local pItem = SceneObject(pContainer):getContainerObject(i)
		if pItem ~= nil and TangibleObject(pItem):getLuaStringData("customJediRole") == role and
			TangibleObject(pItem):getLuaStringData("customJediOwner") == ownerID then return pItem end
	end
	return nil
end

function CustomJediUnlock:finishPadawanIgnition(pPlayer, pSaber)
	if pPlayer == nil or pSaber == nil or self:getStage(pPlayer) >= CustomJediUnlockConfig.stages.PADAWAN then return end
	self:write(pPlayer, "restoredSaberID", SceneObject(pSaber):getObjectID())
	SceneObject(pSaber):setObjectMenuComponent("CustomJediUnlockMenuComponent")
	local sui = SuiMessageBox.new(self.className, "completePadawanIgnition")
	sui.setTitle("Falon Grey's Restored Lightsaber")
	sui.setPrompt("The repaired weapon rests in your hands. Its yellow crystal is aligned and ready for its first ignition.")
	sui.setOkButtonText("Ignite")
	sui.sendTo(pPlayer)
	CreatureObject(pPlayer):sendSystemMessage("Your restored training lightsaber is ready. Ignite it to complete your journey to Padawan.")
end

function CustomJediUnlock:completePadawanProgression(pPlayer)
	if pPlayer == nil then return false end
	local stage = self:getStage(pPlayer)
	if stage ~= CustomJediUnlockConfig.stages.SABER_REPAIRED and
		stage ~= CustomJediUnlockConfig.stages.PADAWAN then return false end
	local repairingCompletedStage = stage == CustomJediUnlockConfig.stages.PADAWAN
	if not self:isPadawanProgressionComplete(pPlayer) then
		local grantComplete = false
		if repairingCompletedStage then
			grantComplete = self:repairPadawanProgressionInvariants(pPlayer)
		else
			grantComplete = JediTrials:unlockJediPadawan(pPlayer, true, "custom_jedi_unlock") == true
			if grantComplete and not self:isPadawanProgressionComplete(pPlayer) then
				grantComplete = self:repairPadawanProgressionInvariants(pPlayer)
			end
		end
		if not grantComplete or not self:isPadawanProgressionComplete(pPlayer) then
			CreatureObject(pPlayer):sendSystemMessage("Your Padawan progression could not be completed. Your restored lightsaber and progression have been preserved; contact an administrator.")
			return false
		end
	end
	self:setStage(pPlayer, CustomJediUnlockConfig.stages.PADAWAN)
	local pSaber = self:findOwnedRestoredSaber(pPlayer)
	if pSaber ~= nil then SceneObject(pSaber):setObjectMenuComponent("LightsaberObjectMenuComponent") end
	if repairingCompletedStage then
		CreatureObject(pPlayer):sendSystemMessage("Your interrupted Padawan progression has been restored.")
		return true
	end
	CreatureObject(pPlayer):playMusicMessage("sound/music_become_jedi.snd")
	CreatureObject(pPlayer):playEffect("clienteffect/pl_force_generic.cef", "")
	CreatureObject(pPlayer):sendSystemMessage("THE FORCE FLOWS THROUGH YOU.")
	CreatureObject(pPlayer):sendSystemMessage("YOU HAVE BECOME A JEDI PADAWAN.")
	self:showProgressionPopup(pPlayer, "JEDI PADAWAN", "THE FORCE FLOWS THROUGH YOU.\n\nYOU HAVE BECOME A JEDI PADAWAN.", "Continue")
	return true
end


function CustomJediUnlock:completePadawanIgnition(pPlayer, pSui, eventIndex, args)
	if pPlayer == nil or self:getStage(pPlayer) ~= CustomJediUnlockConfig.stages.SABER_REPAIRED then return end
	local pSaber = self:findOwnedRestoredSaber(pPlayer)
	if pSaber == nil then
		CreatureObject(pPlayer):sendSystemMessage("The restored lightsaber could not be found. Return to the Old Man to recover your progression.")
		return
	end
	self:completePadawanProgression(pPlayer)
end

function CustomJediUnlock:repairLightsaber(pPlayer)
	local stage = self:getStage(pPlayer)
	if stage ~= CustomJediUnlockConfig.stages.SABER_READY and stage ~= CustomJediUnlockConfig.stages.SABER_REPAIRED then return end
	local pBroken = self:findQuestItem(pPlayer, "broken")
	local pCrystal = self:findQuestItem(pPlayer, "yellow_crystal")
	local pLens = self:findQuestItem(pPlayer, "lens")
	local pInventory = self:getInventory(pPlayer)
	if pInventory == nil then return end
	local ownerID = tostring(SceneObject(pPlayer):getObjectID())
	local pSaber = self:findOwnedRestoredSaber(pPlayer)
	if stage == CustomJediUnlockConfig.stages.SABER_READY and pSaber ~= nil and
		SceneObject(pSaber):getTemplateObjectPath() ~= CustomJediUnlockConfig.items.saber then
		-- The original broken transaction issued a stock, low-damage training
		-- saber shell. Replace only that owner-tagged partial result. Requiring it
		-- to be unequipped avoids destroying an actively slotted weapon.
		if SceneObject(pPlayer):getSlottedObject("hold_r") == pSaber then
			CreatureObject(pPlayer):sendSystemMessage("Unequip the incomplete restored lightsaber, then select Repair Lightsaber again. It will be safely replaced with the corrected weapon.")
			return
		end
		self:destroyQuestItem(pSaber)
		self:write(pPlayer, "restoredSaberID", 0)
		pSaber = nil
	end
	if stage == CustomJediUnlockConfig.stages.SABER_REPAIRED and pSaber ~= nil then
		self:finishPadawanIgnition(pPlayer, pSaber)
		return
	end
	if pBroken == nil or pLens == nil or (pSaber == nil and pCrystal == nil) then
		CreatureObject(pPlayer):sendSystemMessage("The broken saber, yellow crystal, and Falon Grey focusing lens must all be in your inventory.")
		return
	end
	if pSaber == nil and SceneObject(pInventory):isContainerFullRecursive() then
		CreatureObject(pPlayer):sendSystemMessage("You need an empty inventory slot to restore the lightsaber.")
		return
	end

	-- Idempotent transaction: create/validate the result first. A retry reuses that
	-- same owner-bound result rather than creating a second saber.
	if pSaber == nil then
		pSaber = giveItem(pInventory, CustomJediUnlockConfig.items.saber, -1, true)
		if pSaber == nil then
			CreatureObject(pPlayer):sendSystemMessage("The restoration could not be completed; no components were consumed.")
			return
		end
		SceneObject(pSaber):setCustomObjectName("Falon Grey's Restored Training Lightsaber")
		SceneObject(pSaber):setForceNoTrade(true)
		TangibleObject(pSaber):setLuaStringData("customJediRole", "restored_saber")
		TangibleObject(pSaber):setLuaStringData("customJediOwner", ownerID)
	end
	-- Persist the owner-bound result immediately so a disconnect or later
	-- validation failure can recover and reuse this exact object.
	self:write(pPlayer, "restoredSaberID", SceneObject(pSaber):getObjectID())

	local pSaberContainer = self:getOrCreateTrainingSaberContainer(pSaber)
	if pSaberContainer == nil then
		CreatureObject(pPlayer):sendSystemMessage("The restored weapon could not create its crystal chamber; no progression components were consumed. Retry the repair or contact an administrator.")
		return
	end
	local pInstalledCrystal = self:findRoleInContainer(pSaberContainer, "yellow_crystal", ownerID)
	if pInstalledCrystal == nil then
		if pCrystal == nil then
			CreatureObject(pPlayer):sendSystemMessage("The yellow crystal is missing; recover it from the Old Man before retrying.")
			return
		end
		local crystal = LuaLightsaberCrystalComponent(pCrystal)
		crystal:setOwnerID(SceneObject(pPlayer):getObjectID())
		crystal:setColor(29)
		if not SceneObject(pSaberContainer):transferObject(pCrystal, -1, true) then
			CreatureObject(pPlayer):sendSystemMessage("The crystal would not seat correctly; no progression was lost.")
			return
		end
	end

	-- The functioning result now exists and owns the crystal. Persist that durable
	-- recovery point before consuming the broken saber and focusing lens. The
	-- installed yellow crystal remains inside the one restored training saber.
	self:setStage(pPlayer, CustomJediUnlockConfig.stages.SABER_REPAIRED)
	self:write(pPlayer, "restoredSaberID", SceneObject(pSaber):getObjectID())
	if pBroken ~= nil then self:destroyQuestItem(pBroken) end
	if pLens ~= nil then self:destroyQuestItem(pLens) end
	self:finishPadawanIgnition(pPlayer, pSaber)
end

CustomJediUnlockMenuComponent = {}

function CustomJediUnlockMenuComponent:fillObjectMenuResponse(pObject, pMenuResponse, pPlayer)
	if pObject == nil or pPlayer == nil then return end
	local role = TangibleObject(pObject):getLuaStringData("customJediRole")
	local ownerID = TangibleObject(pObject):getLuaStringData("customJediOwner")
	local playerID = tostring(SceneObject(pPlayer):getObjectID())
	local menu = LuaObjectMenuResponse(pMenuResponse)
	if role == "falon_world" and CustomJediUnlock:getStage(pPlayer) == CustomJediUnlockConfig.stages.FALON_SENT then
		menu:addRadialMenuItem(120, 3, "Recover Falon Grey's Broken Lightsaber")
	elseif role == "survival_beacon" and CustomJediUnlock:getStage(pPlayer) == CustomJediUnlockConfig.stages.SURVIVAL_SENT then
		menu:addRadialMenuItem(121, 3, "Begin Trial")
	elseif role == "mellichae_device" and CustomJediUnlock:getStage(pPlayer) == CustomJediUnlockConfig.stages.VILLAGE_SENT then
		menu:addRadialMenuItem(122, 3, "Disrupt the Dark Force Device")
	elseif role == "broken" and ownerID == playerID and SceneObject(pObject):isASubChildOf(pPlayer) and
		CustomJediUnlock:getStage(pPlayer) == CustomJediUnlockConfig.stages.SABER_READY then
		menu:addRadialMenuItem(123, 3, "Repair Lightsaber")
	elseif role == "restored_saber" and ownerID == playerID and SceneObject(pObject):isASubChildOf(pPlayer) and
		CustomJediUnlock:getStage(pPlayer) == CustomJediUnlockConfig.stages.SABER_REPAIRED then
		menu:addRadialMenuItem(123, 3, "Ignite Lightsaber")
	end
end

function CustomJediUnlockMenuComponent:handleObjectMenuSelect(pObject, pPlayer, selectedID)
	if pObject == nil or pPlayer == nil then return 0 end
	local role = TangibleObject(pObject):getLuaStringData("customJediRole")
	local stage = CustomJediUnlock:getStage(pPlayer)
	local ownerID = TangibleObject(pObject):getLuaStringData("customJediOwner")
	local playerID = tostring(SceneObject(pPlayer):getObjectID())
	if selectedID == 120 and role == "falon_world" and stage == CustomJediUnlockConfig.stages.FALON_SENT then
		-- Selecting the server-spawned progression pedestal already proves the
		-- player is interacting at the ruins.  Do not reject a valid recovery on
		-- a second coordinate-radius calculation.
		CustomJediUnlock:recoverFalonSaber(pPlayer)
	elseif selectedID == 121 and role == "survival_beacon" and stage == CustomJediUnlockConfig.stages.SURVIVAL_SENT then
		CustomJediUnlock:beginSurvivalTrial(pPlayer)
	elseif selectedID == 122 and role == "mellichae_device" and stage == CustomJediUnlockConfig.stages.VILLAGE_SENT and
		CustomJediUnlock:isWithinProgressionArea(pPlayer, CustomJediUnlockConfig.world.village) then
		CustomJediUnlock:beginMellichaeEncounter(pPlayer)
	elseif selectedID == 123 and role == "broken" and ownerID == playerID and
		SceneObject(pObject):isASubChildOf(pPlayer) and stage == CustomJediUnlockConfig.stages.SABER_READY then
		CustomJediUnlock:repairLightsaber(pPlayer)
	elseif selectedID == 123 and role == "restored_saber" and ownerID == playerID and
		SceneObject(pObject):isASubChildOf(pPlayer) and stage == CustomJediUnlockConfig.stages.SABER_REPAIRED then
		CustomJediUnlock:finishPadawanIgnition(pPlayer, pObject)
	end
	return 0
end
