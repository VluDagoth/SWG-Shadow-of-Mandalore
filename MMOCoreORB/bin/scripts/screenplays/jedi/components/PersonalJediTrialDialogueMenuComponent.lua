PersonalJediTrialDialogueMenuComponent = {}

function PersonalJediTrialDialogueMenuComponent:fillObjectMenuResponse(pObject, pMenuResponse, pPlayer)
	if pObject == nil or pPlayer == nil then
		return
	end
	local response = LuaObjectMenuResponse(pMenuResponse)
	response:addRadialMenuItem(121, 3, "Confront the Jedi's aggression")
	response:addRadialMenuItem(122, 3, "Appeal to reason")
	response:addRadialMenuItem(123, 3, "Challenge the temptation of power")
end

function PersonalJediTrialDialogueMenuComponent:handleObjectMenuSelect(pObject, pPlayer, selectedID)
	if pObject == nil or pPlayer == nil or selectedID < 121 or selectedID > 123 then
		return 0
	end
	local choice = selectedID - 120
	local result = CreatureObject(pPlayer):activatePersonalJediTrialObjective(pObject, choice)
	if result ~= 1 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trial_response_stale")
	end
	return 0
end
