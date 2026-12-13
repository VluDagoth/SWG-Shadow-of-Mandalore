PersonalJediTrialObjectiveMenuComponent = {}

function PersonalJediTrialObjectiveMenuComponent:fillObjectMenuResponse(pObject, pMenuResponse, pPlayer)
	if pObject == nil or pPlayer == nil then
		return
	end
	LuaObjectMenuResponse(pMenuResponse):addRadialMenuItem(120, 3, "Examine the trial objective")
end

function PersonalJediTrialObjectiveMenuComponent:handleObjectMenuSelect(pObject, pPlayer, selectedID)
	if pObject == nil or pPlayer == nil or selectedID ~= 120 then
		return 0
	end
	local result = CreatureObject(pPlayer):activatePersonalJediTrialObjective(pObject, 0)
	if result ~= 1 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trial_clue_stale")
	end
	return 0
end
