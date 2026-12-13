PersonalJediTrialBeaconMenuComponent = {}

function PersonalJediTrialBeaconMenuComponent:fillObjectMenuResponse(pObject, pMenuResponse, pPlayer)
	if pObject == nil or pPlayer == nil then
		return
	end
	local response = LuaObjectMenuResponse(pMenuResponse)
	response:addRadialMenuItem(120, 3, "Begin the personal Jedi trial")
end

function PersonalJediTrialBeaconMenuComponent:handleObjectMenuSelect(pObject, pPlayer, selectedID)
	if pObject == nil or pPlayer == nil or selectedID ~= 120 then
		return 0
	end
	local result = CreatureObject(pPlayer):activatePersonalJediTrialBeacon(pObject)
	if result == 1 then
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trial_device_started")
	else
		CreatureObject(pPlayer):sendSystemMessage("@custom_knight_frs:trial_device_rejected")
	end
	return 0
end
