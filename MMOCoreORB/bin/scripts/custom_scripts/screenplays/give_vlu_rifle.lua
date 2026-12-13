GiveVluRifleScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
}

registerScreenPlay("GiveVluRifleScreenPlay", true)

function GiveVluRifleScreenPlay:start()
	createEvent(5 * 1000, "GiveVluRifleScreenPlay", "grantRifle", nil, "0")
end

function GiveVluRifleScreenPlay:grantRifle(nilObj, args)
	local attempt = tonumber(args) or 0

	local ok, err = pcall(function()
		local pPlayer = getSceneObject(281474995101906)

		if pPlayer == nil then
			if attempt < 60 then
				createEvent(5 * 1000, "GiveVluRifleScreenPlay", "grantRifle", nil, tostring(attempt + 1))
			end
			return 0
		end

		local player = CreatureObject(pPlayer)

		if player:hasScreenPlayState(1, "vlu_gift_rifle_20260817") then
			return 0
		end

		local pInventory = SceneObject(pPlayer):getSlottedObject("inventory")

		if pInventory == nil then
			createEvent(5 * 1000, "GiveVluRifleScreenPlay", "grantRifle", nil, tostring(attempt + 1))
			return 0
		end

		local pRifle = giveItem(pInventory, "object/weapon/ranged/rifle/vlus_vanguard.iff", -1)

		if pRifle == nil then
			player:sendSystemMessage("VLU's Vanguard could not be granted - contact staff.")
			return 0
		end

		SceneObject(pRifle):setCustomObjectName("VLU's Vanguard")

		player:setScreenPlayState(1, "vlu_gift_rifle_20260817")
		player:sendSystemMessage("You have received VLU's Vanguard - a custom gift rifle.")
	end)

	if not ok then
		printLuaError("GiveVluRifleScreenPlay:grantRifle: " .. tostring(err))
	end

	return 0
end
