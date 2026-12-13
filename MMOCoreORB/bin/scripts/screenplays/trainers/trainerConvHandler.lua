trainerConvHandler = conv_handler:new {}

function trainerConvHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	local convoTemplate = LuaConversationTemplate(pConvTemplate)
	local trainerType = SkillTrainer:getTrainerType(pPlayer, pNpc, pConvTemplate)
	local prereqSkills = SkillTrainer:getPrerequisiteTrainerSkills(trainerType)

	if (trainerType == "") then
		return convoTemplate:getScreen("trainer_unknown")
	elseif (not SkillTrainer:hasAllPrereqSkills(pPlayer, trainerType)) then
		return convoTemplate:getScreen("no_qualify")
	elseif (SkillTrainer:hasSurpassedTrainer(pPlayer, trainerType)) then
		return convoTemplate:getScreen("topped_out")
	end

	return convoTemplate:getScreen("intro")
end

function trainerConvHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	local screen = LuaConversationScreen(pConvScreen)
	local screenID = screen:getScreenID()

	local trainerType = SkillTrainer:getTrainerType(pPlayer, pNpc, pConvTemplate)
	local playerID = SceneObject(pPlayer):getObjectID()
	local playerName = CreatureObject(pPlayer):getFirstName()
	local stringTable = "@skill_teacher:"
	local isJediTrainer = false

	if (playerName == "sTitchie") then
		printLuaError("TKA_TRACE screen=" .. screenID .. " option=" .. tostring(selectedOption) .. " trainer=" .. trainerType)
	end

	if (trainerType == "trainer_jedi") then
		isJediTrainer = true
		stringTable = "@jedi_trainer:"
	end

	if (screenID == "intro") then
		local pConvScreen = screen:cloneScreen()
		local clonedConversation = LuaConversationScreen(pConvScreen)

		if (isJediTrainer) then
			clonedConversation:setDialogTextStringId(stringTable .. "greeting")
		else
			clonedConversation:setDialogTextStringId(stringTable .. trainerType)
		end

		clonedConversation:addOption("@skill_teacher:opt1_1", "msg2_1")
		clonedConversation:addOption("@skill_teacher:opt1_2", "msg2_2")
		return pConvScreen
	end

	local skillList

	if (screenID == "msg2_1") then
		pConvScreen = screen:cloneScreen()
		local clonedConversation = LuaConversationScreen(pConvScreen)

		skillList = SkillTrainer:getTeachableSkills(pPlayer, trainerType, true)

		if (#skillList == 0) then
			clonedConversation:setDialogTextStringId(stringTable .. "msg3_1")
			clonedConversation:addOption("@skill_teacher:opt1_1", "msg2_1")
			clonedConversation:addOption("@skill_teacher:opt1_2", "msg2_2")
		else
			clonedConversation:setDialogTextStringId(stringTable .. screenID)
			pConvScreen = self:addSkillResponses(pConvScreen, skillList, stringTable, "learn")
		end
	elseif (screenID == "msg2_2") then
		pConvScreen = screen:cloneScreen()
		local clonedConversation = LuaConversationScreen(pConvScreen)

		clonedConversation:setDialogTextStringId(stringTable .. screenID)
		skillList = SkillTrainer:getTeachableSkills(pPlayer, trainerType, false)
		pConvScreen = self:addSkillResponses(pConvScreen, skillList, stringTable, "info")
	elseif (screenID == "cancel_learn") then
		pConvScreen = screen:cloneScreen()
		local clonedConversation = LuaConversationScreen(pConvScreen)

		clonedConversation:setDialogTextStringId(stringTable .. "msg_no")
		deleteData(playerID .. ":trainerTeachSkill")
		deleteStringData(playerID .. ":trainerTeachSkillName")
	elseif (screenID == "topped_out") then
		pConvScreen = screen:cloneScreen()
		local clonedConversation = LuaConversationScreen(pConvScreen)

		clonedConversation:setDialogTextStringId(stringTable .. "topped_out")
	elseif (screenID == "no_qualify") then
		pConvScreen = screen:cloneScreen()
		local clonedConversation = LuaConversationScreen(pConvScreen)

		clonedConversation:setDialogTextStringId(stringTable .. "no_qualify")

		SkillTrainer:sendPrereqSui(pPlayer, pNpc, trainerType)
	elseif (screenID == "nsf_skill_points") then
		skillList = SkillTrainer:getTeachableSkills(pPlayer, trainerType, true)
		local skillNum = readData(playerID .. ":trainerTeachSkill")
		local skillName = readStringData(playerID .. ":trainerTeachSkillName")

		pConvScreen = self:handleNsfSkillPointsScreen(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen, trainerType, stringTable, skillList, skillNum, skillName)
	elseif (screenID == "confirm_learn") then
		skillList = SkillTrainer:getTeachableSkills(pPlayer, trainerType, true)
		local skillNum = readData(playerID .. ":trainerTeachSkill")
		local skillName = readStringData(playerID .. ":trainerTeachSkillName")

		pConvScreen = self:handleConfirmLearnScreen(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen, trainerType, stringTable, skillList, skillNum, skillName)
	elseif (screenID == "learn") then
		skillList = SkillTrainer:getTeachableSkills(pPlayer, trainerType, true)
		local skillNum = math.floor(selectedOption + 1)

		pConvScreen = self:handleLearnScreen(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen, trainerType, stringTable, skillList, skillNum)
	elseif (screenID == "info") then
		pConvScreen = screen:cloneScreen()
		local clonedConversation = LuaConversationScreen(pConvScreen)

		skillList = SkillTrainer:getTeachableSkills(pPlayer, trainerType, false)
		local skillNum = math.floor(selectedOption + 1)
		local skillName = skillList[skillNum]

		clonedConversation:setDialogTextStringId(stringTable .. "msg3_3")
		clonedConversation:addOption("@skill_teacher:opt1_1", "msg2_1")
		clonedConversation:addOption("@skill_teacher:opt1_2", "msg2_2")
		SkillTrainer:sendSkillInfoSui(pPlayer, pNpc, skillName)
	end

	return pConvScreen
end

function trainerConvHandler:addSkillResponses(pConvScreen, skillList, stringTable, optionTag)
	local clonedConversation = LuaConversationScreen(pConvScreen)

	for i = 1, #skillList, 1 do
		clonedConversation:addOption("@skl_n:" .. skillList[i], optionTag)
	end

	clonedConversation:addOption("@skill_teacher:back", "intro")

	return pConvScreen
end

function trainerConvHandler:handleLearnScreen(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen, trainerType, stringTable, skillList, skillNum)
	local screen = LuaConversationScreen(pConvScreen)
	local pConvScreen = screen:cloneScreen()
	local clonedConversation = LuaConversationScreen(pConvScreen)

	if (skillNum == nil) then
		printLuaError("Nil skillNum sent to handleLearnScreen for trainer type " .. trainerType)
		return pConvScreen
	elseif (skillNum <= 0) then
		printLuaError("Invalid skillNum (" .. skillNum .. ") sent to handleLearnScreen for trainer type " .. trainerType)
		return pConvScreen
	end

	local skillName = skillList[skillNum]
	local skillManager = LuaSkillManager()

	if (CreatureObject(pPlayer):getFirstName() == "sTitchie") then
		printLuaError("TKA_TRACE learn index=" .. tostring(skillNum) .. " listSize=" .. tostring(#skillList) .. " skill=" .. tostring(skillName))
	end

	if (skillName == nil or skillName == "") then
		printLuaError(CreatureObject(pPlayer):getFirstName() .. " tried to learn a nil or empty skillName using trainer type " .. trainerType .. ", skillNum of " .. skillNum .. " with a table size of " .. #skillList)
		return pConvScreen
	end

	local pSkill = skillManager:getSkill(skillName)

	if (pSkill == nil) then
		printLuaError("Trainer could not load selected skill " .. skillName .. " for " .. CreatureObject(pPlayer):getFirstName())
		CreatureObject(pPlayer):sendSystemMessage("The trainer could not load that skill. Please report: " .. skillName)
		return pConvScreen
	end

	local skillStringId = getStringId("@skl_n:" .. skillName)
	local skillObject = LuaSkill(pSkill)

	local moneyRequired = skillObject:getMoneyRequired()
	local persuasion = CreatureObject(pPlayer):getSkillMod("force_persuade")

	if (persuasion > 0) then
		moneyRequired = moneyRequired - ((moneyRequired * persuasion) / 100)
	end

	clonedConversation:setDialogTextStringId(stringTable .. "prose_cost")
	clonedConversation:setDialogTextDI(moneyRequired)
	clonedConversation:setDialogTextTO(skillStringId)

	writeData(SceneObject(pPlayer):getObjectID() .. ":trainerTeachSkill", skillNum)
	writeStringData(SceneObject(pPlayer):getObjectID() .. ":trainerTeachSkillName", skillName)
	clonedConversation:addOption("@skill_teacher:yes", "confirm_learn")
	clonedConversation:addOption("@skill_teacher:no", "cancel_learn")

	return pConvScreen
end

function trainerConvHandler:handleConfirmLearnScreen(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen, trainerType, stringTable, skillList, skillNum, skillName)
	local screen = LuaConversationScreen(pConvScreen)

	if (skillNum == nil) then
		printLuaError("Nil skillNum sent to handleConfirmLearnScreen for trainer type " .. trainerType)
		return pConvScreen
	elseif (skillNum <= 0) then
		printLuaError("Invalid skillNum (" .. skillNum .. ") sent to handleConfirmLearnScreen for trainer type " .. trainerType)
		return pConvScreen
	end

	-- Keep the exact selection across conversation screens. Rebuilding the
	-- teachable list can change its indexes and previously caused silent failures.
	if (skillName == nil or skillName == "") then
		skillName = skillList[skillNum]
	end
	local skillManager = LuaSkillManager()

	if (skillName == nil or skillName == "") then
		printLuaError(CreatureObject(pPlayer):getFirstName() .. " tried to learn a nil or empty skillName using trainer type " .. trainerType .. ", skillNum of " .. skillNum .. " with a table size of " .. #skillList)
		CreatureObject(pPlayer):sendSystemMessage("The trainer could not identify the selected skill. Please reopen the trainer and try again.")
		return pConvScreen
	end

	local pSkill = skillManager:getSkill(skillName)

	if (pSkill == nil) then
		printLuaError("Trainer could not load skill " .. skillName .. " for " .. CreatureObject(pPlayer):getFirstName())
		CreatureObject(pPlayer):sendSystemMessage("The trainer could not load that skill. Please report: " .. skillName)
		return pConvScreen
	end

	local skillStringId = getStringId("@skl_n:" .. skillName)
	local skillObject = LuaSkill(pSkill)

	local moneyRequired = skillObject:getMoneyRequired()
	local persuasion = CreatureObject(pPlayer):getSkillMod("force_persuade")

	if (persuasion > 0) then
		moneyRequired = moneyRequired - ((moneyRequired * persuasion) / 100)
	end

	local cashCredits = CreatureObject(pPlayer):getCashCredits()
	local bankCredits = CreatureObject(pPlayer):getBankCredits()
	local playerCredits = cashCredits + bankCredits

	if playerCredits < moneyRequired then
		local messageString = LuaStringIdChatParameter(stringTable .. "prose_nsf")
		messageString:setDI(moneyRequired)
		messageString:setTO(skillStringId)
		CreatureObject(pPlayer):sendSystemMessage(messageString:_getObject())

		local convoTemplate = LuaConversationTemplate(pConvTemplate)
		pConvScreen = convoTemplate:getScreen("intro")
		return self:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	end

	-- Trainer purchases must enforce both XP and skill-point requirements.
	-- The no-XP mode also bypasses skill points on this server and is reserved
	-- for explicit server/admin grants.
	if (not skillManager:canLearnSkill(pPlayer, skillName, false)) then
		local convoTemplate = LuaConversationTemplate(pConvTemplate)
		pConvScreen = convoTemplate:getScreen("nsf_skill_points")
		return self:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	end

	local success = skillManager:awardSkill(pPlayer, skillName)
	local ownsSkill = CreatureObject(pPlayer):hasSkill(skillName)
	if (success and ownsSkill and skillName == "outdoors_bio_engineer_master") then
		local bioEngineerSchematics = require("custom_scripts.vlu_bio_engineer_pet_schematics")
		bioEngineerSchematics:sync(pPlayer)
	end

	if (CreatureObject(pPlayer):getFirstName() == "sTitchie") then
		printLuaError("TKA_TRACE award skill=" .. skillName .. " success=" .. tostring(success) .. " ownsSkill=" .. tostring(ownsSkill))
	end

	if (success and not ownsSkill) then
		success = false
		CreatureObject(pPlayer):sendSystemMessage("The server could not retain that skill. No credits will be charged; please report: " .. skillName)
	end

	local pConvScreen = screen:cloneScreen()
	local clonedConversation = LuaConversationScreen(pConvScreen)

	if (success) then
		local messageString = LuaStringIdChatParameter(stringTable .. "prose_pay")
		messageString:setDI(moneyRequired)
		messageString:setTO(skillStringId)
		CreatureObject(pPlayer):sendSystemMessage(messageString:_getObject())

		if (moneyRequired <= cashCredits) then
			CreatureObject(pPlayer):subtractCashCredits(moneyRequired)
		else
			bankRequired = moneyRequired - cashCredits
			CreatureObject(pPlayer):subtractCashCredits(cashCredits)
			CreatureObject(pPlayer):subtractBankCredits(bankRequired)
		end

		local messageString = LuaStringIdChatParameter(stringTable .. "prose_skill_learned")
		messageString:setTO(skillStringId)
		CreatureObject(pPlayer):sendSystemMessage(messageString:_getObject())
		clonedConversation:setDialogTextStringId(stringTable .. "msg3_2")

		local pGhost = CreatureObject(pPlayer):getPlayerObject()

		if (pGhost ~= nil and PlayerObject(pGhost):isJediTrainer(pNpc) and not CreatureObject(pPlayer):hasSkill("force_title_jedi_rank_03") and not JediTrials:isOnKnightTrials(pPlayer) and JediTrials:isEligibleForKnightTrials(pPlayer)) then
			KnightTrials:startKnightTrials(pPlayer)
		end
	else
		local messageString = LuaStringIdChatParameter(stringTable .. "prose_train_failed")
		messageString:setTO(skillStringId)
		CreatureObject(pPlayer):sendSystemMessage(messageString:_getObject())
		clonedConversation:setDialogTextStringId(stringTable .. "error_grant_skill")
	end

	if (SkillTrainer:hasSurpassedTrainer(pPlayer, trainerType)) then
		clonedConversation:setDialogTextStringId(stringTable .. "surpass_trainer")
		clonedConversation:setDialogTextTT(CreatureObject(pPlayer):getFirstName())
		clonedConversation:setStopConversation(true)

		return pConvScreen
	end

	deleteData(SceneObject(pPlayer):getObjectID() .. ":trainerTeachSkill")
	deleteStringData(SceneObject(pPlayer):getObjectID() .. ":trainerTeachSkillName")

	clonedConversation:addOption("@skill_teacher:opt1_1", "msg2_1")
	clonedConversation:addOption("@skill_teacher:opt1_2", "msg2_2")

	return pConvScreen
end

function trainerConvHandler:handleNsfSkillPointsScreen(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen, trainerType, stringTable, skillList, skillNum, skillName)
	local screen = LuaConversationScreen(pConvScreen)
	local pConvScreen = screen:cloneScreen()
	local clonedConversation = LuaConversationScreen(pConvScreen)

	if (skillNum == nil) then
		printLuaError("Nil skillNum sent to handleNsfSkillPointsScreen for trainer type " .. trainerType)
		return pConvScreen
	elseif (skillNum <= 0) then
		printLuaError("Invalid skillNum (" .. skillNum .. ") sent to handleNsfSkillPointsScreen for trainer type " .. trainerType)
		return pConvScreen
	end

	if (skillName == nil or skillName == "") then
		skillName = skillList[skillNum]
	end

	if (skillName == nil or skillName == "") then
		printLuaError(CreatureObject(pPlayer):getFirstName() .. " tried to learn a nil or empty skillName using trainer type " .. trainerType .. ", skillNum of " .. skillNum .. " with a table size of " .. #skillList)
		return pConvScreen
	end

	local skillManager = LuaSkillManager()

	local pSkill = skillManager:getSkill(skillName)

	if (pSkill == nil) then
		return pConvScreen
	end

	local skillObject = LuaSkill(pSkill)

	local pointsReq = skillObject:getSkillPointsRequired()
	local skillStringId = getStringId("@skl_n:" .. skillName)

	clonedConversation:setDialogTextStringId(stringTable .. "nsf_skill_pts")
	clonedConversation:setDialogTextDI(pointsReq)
	clonedConversation:setDialogTextTO(skillStringId)

	clonedConversation:addOption("@skill_teacher:opt1_1", "msg2_1")
	clonedConversation:addOption("@skill_teacher:opt1_2", "msg2_2")

	return pConvScreen
end

-- Gray students can replace a lost hilt even after finishing every branch.
grayTrainerConvHandler = trainerConvHandler:new {}

function grayTrainerConvHandler:purchasePracticeSaber(pPlayer, pNpc)
	local actor = CreatureObject(pPlayer)
	if not actor:hasSkill("combat_gray_novice") or not SceneObject(pPlayer):isInRangeWithObject(pNpc, 10) then
		return "Come speak with me in person once you have learned the basics."
	end
	if actor:getCashCredits() < 1000 then
		return "Bring me 1,000 credits in cash for the parts."
	end
	local inventory = SceneObject(pPlayer):getSlottedObject("inventory")
	if inventory == nil or SceneObject(inventory):isContainerFullRecursive() then
		return "Make room in your pack first."
	end
	if not giveItem(inventory, "object/weapon/melee/sword/gray_practice_saber.iff", -1) then
		return "I have no spare hilts today. Keep your credits."
	end
	actor:subtractCashCredits(1000)
	return "Here is your practice saber. Its emitter is sealed, so leave your crystals in your pack."
end

function grayTrainerConvHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	local id = LuaConversationScreen(pConvScreen):getScreenID()
	if id == "gray_practice" then
		local result = LuaConversationScreen(pConvScreen):cloneScreen()
		LuaConversationScreen(result):setCustomDialogText(self:purchasePracticeSaber(pPlayer, pNpc))
		return result
	end
	if id == "topped_out" then
		local result = LuaConversationScreen(pConvScreen):cloneScreen()
		local screen = LuaConversationScreen(result)
		screen:setCustomDialogText("You have learned all I can teach. Do you need a fresh practice saber?")
		screen:addOption("Buy a practice saber for 1,000 credits in cash.", "gray_practice")
		return result
	end
	local result = trainerConvHandler.runScreenHandlers(self, pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	if id == "intro" and CreatureObject(pPlayer):hasSkill("combat_gray_novice") then
		LuaConversationScreen(result):addOption("Buy a practice saber for 1,000 credits in cash.", "gray_practice")
	end
	return result
end

-- Politician is a voluntary free profession grant, not a trainer purchase.
-- Keep this handler bound only to the Politician conversation template.
vluPoliticianTrainerConvHandler = trainerConvHandler:new {}

function vluPoliticianTrainerConvHandler:hasFullTraining(pPlayer)
	local skills = trainerSkills.trainer_politician
	if (skills == nil or #skills == 0) then
		return false
	end
	for i = 1, #skills do
		if (not CreatureObject(pPlayer):hasSkill(skills[i])) then
			return false
		end
	end
	return CreatureObject(pPlayer):hasSkill("social_politician_master")
end

function vluPoliticianTrainerConvHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	if (pPlayer == nil or pNpc == nil or CreatureObject(pPlayer):getPlayerObject() == nil) then
		return nil
	end
	if (SkillTrainer:getTrainerType(pPlayer, pNpc, pConvTemplate) ~= "trainer_politician") then
		return nil
	end
	return LuaConversationTemplate(pConvTemplate):getScreen("intro")
end

function vluPoliticianTrainerConvHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	if (pConvScreen == nil or self:getInitialScreen(pPlayer, pNpc, pConvTemplate) == nil) then
		return nil
	end
	local convoTemplate = LuaConversationTemplate(pConvTemplate)
	local screenID = LuaConversationScreen(pConvScreen):getScreenID()
	if (screenID == "msg2_1") then
		if (not self:hasFullTraining(pPlayer)) then
			-- DirectorManager's global function recursively grants prerequisites
			-- with no XP or skill-point charge. Its Lua binding returns no value;
			-- verify actual ownership rather than treating that nil as failure.
			awardSkill(pPlayer, "social_politician_master")
		end
		local pResult = LuaConversationScreen(convoTemplate:getScreen("topped_out")):cloneScreen()
		local result = LuaConversationScreen(pResult)
		if (self:hasFullTraining(pPlayer)) then
			result:setCustomDialogText("You are now fully trained as a Master Politician. No experience, credits, or skill points were spent.")
		else
			result:setCustomDialogText("I could not complete your Politician training. Please speak to me again to retry. If this continues, contact support. No experience, credits, or skill points were spent.")
		end
		return pResult
	end
	local pResult = LuaConversationScreen(convoTemplate:getScreen("intro")):cloneScreen()
	local result = LuaConversationScreen(pResult)
	if (self:hasFullTraining(pPlayer)) then
		result:setCustomDialogText("You have already completed all Master Politician training.")
	else
		result:setCustomDialogText("I can train you in the complete Politician profession, through Master. No experience, credits, or skill points are required.")
		result:addOption("Train me as a Master Politician.", "msg2_1")
	end
	return pResult
end

-- The custom Old Man remains a fully functional FS trainer while also
-- explaining the custom XP paths and advancing the new unlock only when the
-- player actually speaks with him.
customJediOldManTrainerConvHandler = trainerConvHandler:new {}

function customJediOldManTrainerConvHandler:getInitialScreen(pPlayer, pNpc, pConvTemplate)
	if CustomJediUnlock ~= nil then
		CustomJediUnlock:handleOldManConversation(pPlayer)
	end
	return trainerConvHandler.getInitialScreen(self, pPlayer, pNpc, pConvTemplate)
end

function customJediOldManTrainerConvHandler:runScreenHandlers(pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	local screen = LuaConversationScreen(pConvScreen)
	local screenID = screen:getScreenID()

	if screenID == "custom_jedi_fs_help" then
		local pResult = screen:cloneScreen()
		local result = LuaConversationScreen(pResult)
		result:setCustomDialogText("Combat Prowess and Enhanced Reflexes use FS Combat experience, earned by participating in legitimate PvE combat. Crafting Mastery uses FS Crafting experience, earned by successfully creating physical items. Heightened Senses uses FS Support experience, earned through meaningful support of other players: actual healing, wound healing, state removal, revives, buffs, and Entertainer healing. Master any two disciplines to continue. The other two remain optional and may be trained at any time.")
		result:addOption("I am ready to train.", "msg2_1")
		result:addOption("What skills will I be able to learn next?", "msg2_2")
		return pResult
	end

	local pResult = trainerConvHandler.runScreenHandlers(self, pConvTemplate, pPlayer, pNpc, selectedOption, pConvScreen)
	if screenID == "intro" then
		local result = LuaConversationScreen(pResult)
		result:setCustomDialogText("The Force has awakened in you. I have opened the paths of Combat Prowess, Enhanced Reflexes, Crafting Mastery, and Heightened Senses. I have granted you no skills; you must earn the proper Force-sensitive experience and train each box normally. Master any two disciplines to continue, though all four will remain available to you.")
		result:addOption("How do I earn Force-sensitive experience?", "custom_jedi_fs_help")
	end
	return pResult
end
