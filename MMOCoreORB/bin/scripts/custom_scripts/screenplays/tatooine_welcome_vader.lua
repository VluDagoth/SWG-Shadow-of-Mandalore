TatooineWelcomeVaderScreenPlay = ScreenPlay:new {
	numberOfActs = 1,
}

registerScreenPlay("TatooineWelcomeVaderScreenPlay", true)

function TatooineWelcomeVaderScreenPlay:start()
	if (isZoneEnabled("tatooine")) then
		self:spawnVader()
	end
end

function TatooineWelcomeVaderScreenPlay:spawnVader()
	local pVader = spawnMobile("tatooine", "darth_vader", 1, 3521, 5, -4820, 40, 0)

	if pVader == nil then
		return
	end

	createObserver(OBJECTRADIALOPENED, "TatooineWelcomeVaderScreenPlay", "grantNastysGlowstick", pVader)
	createEvent(15 * 1000, "TatooineWelcomeVaderScreenPlay", "greet", pVader, "")
end

function TatooineWelcomeVaderScreenPlay:grantNastysGlowstick(pVader, pPlayer)
	local ok, err = pcall(function()
		if pVader == nil or pPlayer == nil then
			return 0
		end

		local player = CreatureObject(pPlayer)

		if player:hasScreenPlayState(1, "tatooine_welcome_vader_nastys_glowstick") then
			player:sendSystemMessage("Lord Vader has already issued you Nasty's Glowstick and the matching robe.")
			return 0
		end

		local pInventory = SceneObject(pPlayer):getSlottedObject("inventory")

		if pInventory == nil then
			return 0
		end

		local slotsRemaining = SceneObject(pInventory):getContainerVolumeLimit() - SceneObject(pInventory):getContainerObjectsSize()

		if slotsRemaining < 3 then
			player:sendSystemMessage("Lord Vader requires three free inventory slots to issue Nasty's Glowstick, its crystals, and the robe.")
			return 0
		end

		local pSaber = giveItem(pInventory, "object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_gen5.iff", -1)

		if pSaber == nil then
			player:sendSystemMessage("Lord Vader was unable to forge the glowstick. Please contact staff.")
			return 0
		end

		SceneObject(pSaber):setCustomObjectName("Nasty's Glowstick")

		local pSaberContainer = giveItem(pSaber, "object/tangible/inventory/lightsaber_inventory_5.iff", 4)

		if pSaberContainer == nil then
			player:sendSystemMessage("Lord Vader was unable to install the crystal chamber. Please contact staff.")
			return 0
		end

		SceneObject(pSaberContainer):setContainerOwnerID(SceneObject(pSaber):getObjectID())
		SceneObject(pSaberContainer):setContainerInheritPermissionsFromParent(true)
		SceneObject(pSaberContainer):setContainerDefaultDenyPermission(8)
		SceneObject(pSaberContainer):setContainerDenyPermission("owner", 8)

		local playerID = CreatureObject(pPlayer):getObjectID()

		local function grantAndInsertCrystal(iff, color, name, itemLevel, quality)
			local pCrystal = giveItem(pInventory, iff, -1)

			if pCrystal == nil then
				return nil
			end

			LightsaberCrystalComponent(pCrystal):setOwnerID(playerID)
			LightsaberCrystalComponent(pCrystal):setColor(color)

			if itemLevel ~= nil then
				LightsaberCrystalComponent(pCrystal):setItemLevel(itemLevel)
			end

			if quality ~= nil then
				LightsaberCrystalComponent(pCrystal):setQuality(quality)
			end

			LightsaberCrystalComponent(pCrystal):generateCrystalStats()
			SceneObject(pCrystal):setCustomObjectName(name)

			if SceneObject(pSaberContainer):transferObject(pCrystal, -1, true) then
				return pCrystal
			end

			return nil
		end

		local pColorCrystal = grantAndInsertCrystal("object/tangible/component/weapon/lightsaber/lightsaber_module_krayt_dragon_pearl.iff", 24, "Krayt Dragon Pearl", 350, nil)

		for i = 1, 4 do
			grantAndInsertCrystal("object/tangible/component/weapon/lightsaber/lightsaber_module_krayt_dragon_pearl.iff", 31, "Flawless Krayt Dragon Pearl", 350, 6)
		end

		local pRobe = giveItem(pInventory, "object/tangible/wearables/robe/robe_jedi_dark_s01.iff", -1)

		if pRobe ~= nil then
			SceneObject(pRobe):setCustomObjectName("Robe of the Sith Eternal")
		end

		player:setScreenPlayState(1, "tatooine_welcome_vader_nastys_glowstick")
		player:sendSystemMessage("Lord Vader has issued you Nasty's Glowstick and the Robe of the Sith Eternal.")
		spatialChat(pVader, "Take these, and let your journey to the dark side begin.")
	end)

	if not ok then
		printLuaError("grantNastysGlowstick: " .. tostring(err))
	end

	return 0
end

function TatooineWelcomeVaderScreenPlay:greet(pVader)
	if pVader == nil then
		return
	end

	spatialChat(pVader, "Welcome to SWG: Shadow of Mandalore. Please head to the cantina to make new friends.")
	createEvent(90 * 1000, "TatooineWelcomeVaderScreenPlay", "greet", pVader, "")
end
