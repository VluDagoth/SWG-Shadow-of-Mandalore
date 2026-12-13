VluFactionMembership = ScreenPlay:new {
	supplyPrice = 1000000,
	-- These are the exact inputs accepted by the bunker armor crafting droids.
	supplies = {
		{"Binary Liquid", "object/tangible/loot/dungeon/death_watch_bunker/binary_liquid.iff"},
		{"Protective Liquid Coating", "object/tangible/loot/dungeon/death_watch_bunker/emulsion_protection.iff"},
		{"Alum Minerals", "object/tangible/loot/dungeon/death_watch_bunker/mining_drill_reward.iff"},
		{"Bounty Hunter Chest Plate", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_chest_plate.iff"},
		{"Bounty Hunter Boots", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_boots.iff"},
		{"Bounty Hunter Left Bicep", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_bicep_l.iff"},
		{"Bounty Hunter Right Bicep", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_bicep_r.iff"},
		{"Bounty Hunter Helmet", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_helmet.iff"},
		{"Bounty Hunter Left Bracer", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_bracer_l.iff"},
		{"Bounty Hunter Right Bracer", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_bracer_r.iff"},
		{"Bounty Hunter Leggings", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_leggings.iff"},
		{"Bounty Hunter Gloves", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_gloves.iff"},
		{"Bounty Hunter Belt", "object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_belt.iff"},
	},
	-- Outdoor world coordinates, never bunker cell coordinates.
	spawns = {
		{"endor", "death_watch", -4708, 4326, 270},
		{"endor", "death_watch", -4708, 4314, 270},
		{"yavin4", "black_sun", -265, 4870, 90},
	},
}
registerScreenPlay("VluFactionMembership", true)

function VluFactionMembership:start()
	for _, row in ipairs(self.spawns) do
		if isZoneEnabled(row[1]) then
			local pNpc = spawnMobile(row[1], "vlu_" .. row[2] .. "_recruiter", 0, row[3], 0, row[4], row[5], 0)
			if pNpc ~= nil then
				SceneObject(pNpc):teleport(row[3], getTerrainHeight(pNpc, row[3], row[4]), row[4], 0)
				writeData("VluFactionMembership:contact:" .. row[2], SceneObject(pNpc):getObjectID())
				writeData(SceneObject(pNpc):getObjectID() .. ":VluMembershipRecruiter", row[2] == "death_watch" and 1 or 2)
				print("Vlu independent memberships: spawned " .. row[2] .. " recruiter on " .. row[1])
			else
				error("Vlu independent memberships: recruiter spawn failed on " .. row[1])
			end
		end
	end
end

function VluFactionMembership:isMember(pPlayer, faction)
	return readScreenPlayData(pPlayer, "VluFactionMembership", faction) == "1"
end

function VluFactionMembership:canUse(pPlayer, pNpc, faction)
	if faction ~= "death_watch" and faction ~= "black_sun" then return false end
	if pPlayer == nil or pNpc == nil or not SceneObject(pPlayer):isPlayerCreature() then return false end
	if CreatureObject(pPlayer):getPlayerObject() == nil then return false end
	if readData(SceneObject(pNpc):getObjectID() .. ":VluMembershipRecruiter") ~= (faction == "death_watch" and 1 or 2) then return false end
	if SceneObject(pPlayer):getZoneName() ~= SceneObject(pNpc):getZoneName() then return false end
	if SceneObject(pPlayer):getParentID() ~= SceneObject(pNpc):getParentID() then return false end
	if not SceneObject(pPlayer):isInRangeWithObject(pNpc, 8) then return false end
	return not CreatureObject(pPlayer):isDead() and not CreatureObject(pPlayer):isIncapacitated()
		and not CreatureObject(pPlayer):isInCombat() and not CreatureObject(pNpc):isDead()
end

VluMembershipHandler = conv_handler:new {}

function VluFactionMembership:clearPurchase(pPlayer)
	if pPlayer == nil then return end
	local prefix = SceneObject(pPlayer):getObjectID() .. ":VluDeathWatchSupply:"
	deleteData(prefix .. "item")
	deleteData(prefix .. "recruiter")
end

function VluFactionMembership:buySupply(pPlayer, pNpc, index)
	if not self:canUse(pPlayer, pNpc, "death_watch") or not self:isMember(pPlayer, "death_watch") then return "unavailable" end
	local item = self.supplies[index]
	if item == nil then return "unavailable" end
	local player = CreatureObject(pPlayer)
	local cash, bank = player:getCashCredits(), player:getBankCredits()
	if cash < 0 or bank < 0 or cash + bank < self.supplyPrice then return "purchase_funds" end
	local inventory = SceneObject(pPlayer):getSlottedObject("inventory")
	if inventory == nil or SceneObject(inventory):isContainerFullRecursive() then return "purchase_failed" end
	-- Conversation selection runs under the player's command lock. Deliver
	-- before debiting; failed transfer destroys the undelivered object natively.
	local delivered = giveItem(inventory, item[2], -1)
	if delivered == nil then return "purchase_failed" end
	local cashCost = math.min(cash, self.supplyPrice)
	if cashCost > 0 then player:subtractCashCredits(cashCost) end
	if cashCost < self.supplyPrice then player:subtractBankCredits(self.supplyPrice - cashCost) end
	player:sendSystemMessage("Purchased " .. item[1] .. " for 1,000,000 credits.")
	return "purchase"
end

function VluMembershipHandler:getInitialScreen(pPlayer, pNpc, pTemplate)
	VluFactionMembership:clearPurchase(pPlayer)
	local id = "unavailable"
	if VluFactionMembership:canUse(pPlayer, pNpc, self.faction) then
		id = VluFactionMembership:isMember(pPlayer, self.faction) and "member" or "outsider"
		-- Native compatibility API refreshes both independent faction displays.
		CreatureObject(pPlayer):refreshDeathWatchMembership()
	end
	return LuaConversationTemplate(pTemplate):getScreen(id)
end

function VluMembershipHandler:runScreenHandlers(pTemplate, pPlayer, pNpc, selectedOption, pScreen)
	if pScreen == nil then return nil end
	if not VluFactionMembership:canUse(pPlayer, pNpc, self.faction) then
		VluFactionMembership:clearPurchase(pPlayer)
		return LuaConversationTemplate(pTemplate):getScreen("unavailable")
	end
	local id = LuaConversationScreen(pScreen):getScreenID()
	if id == "duty" or id == "request_overt" or id == "request_covert" then
		if not VluFactionMembership:isMember(pPlayer, self.faction) then return LuaConversationTemplate(pTemplate):getScreen("unavailable") end
		if id == "duty" then
			local copy = LuaConversationScreen(pScreen):cloneScreen()
			local report = LuaConversationScreen(copy)
			report:setCustomDialogText(VluFactionMembership:dutyReport(pPlayer, self.faction))
			report:removeAllOptions()
			local declared = readScreenPlayData(pPlayer, "VluFactionMembership", "declaredSide") or ""
			local pending = readScreenPlayData(pPlayer, "VluFactionMembership", "pendingDuty") or ""
			if pending == "" then
				if declared == self.faction then report:addOption("Return to covert duty.", "confirm_covert")
				elseif declared == "" then report:addOption("Declare overt.", "confirm_overt") end
			end
			report:addOption("Dismissed.", "goodbye")
			return copy
		end
		local session = CreatureObject(pPlayer):getConversationSession()
		local previous = session and LuaConversationSession(session):getLastConversationScreen()
		local overt = id == "request_overt"
		if not previous or LuaConversationScreen(previous):getScreenID() ~= (overt and "confirm_overt" or "confirm_covert") or selectedOption ~= 0 then
			return LuaConversationTemplate(pTemplate):getScreen("unavailable")
		end
		VluFactionMembership:requestDuty(pPlayer, pNpc, self.faction, overt)
		return pScreen
	end
	if id == "syndicate_services" and self.faction == "black_sun" then
		createEvent(1, "VluBlackSun", "showMenu", pPlayer, tostring(SceneObject(pNpc):getObjectID()))
	elseif id == "clan_services" and self.faction == "death_watch" then
		createEvent(1, "VluDeathWatch", "showMenu", pPlayer, tostring(SceneObject(pNpc):getObjectID()))
	end
	if id == "supplies" or id == "confirm_purchase" or id == "purchase" then
		if self.faction ~= "death_watch" or not VluFactionMembership:isMember(pPlayer, "death_watch") then
			VluFactionMembership:clearPurchase(pPlayer)
			return LuaConversationTemplate(pTemplate):getScreen("unavailable")
		end
		local session = CreatureObject(pPlayer):getConversationSession()
		local previous = session ~= nil and LuaConversationSession(session):getLastConversationScreen() or nil
		local previousId = previous ~= nil and LuaConversationScreen(previous):getScreenID() or ""
		local prefix = SceneObject(pPlayer):getObjectID() .. ":VluDeathWatchSupply:"
		if id == "supplies" then
			VluFactionMembership:clearPurchase(pPlayer)
			local clone = LuaConversationScreen(pScreen):cloneScreen()
			local screen = LuaConversationScreen(clone)
			screen:removeAllOptions()
			for _, item in ipairs(VluFactionMembership.supplies) do screen:addOption(item[1] .. " - 1,000,000 credits", "confirm_purchase") end
			screen:addOption("Back.", "member")
			return clone
		elseif id == "confirm_purchase" then
			VluFactionMembership:clearPurchase(pPlayer)
			if previousId ~= "supplies" or selectedOption < 0 or selectedOption ~= math.floor(selectedOption) then
				return LuaConversationTemplate(pTemplate):getScreen("unavailable")
			end
			local index = selectedOption + 1
			local item = VluFactionMembership.supplies[index]
			if item == nil then return LuaConversationTemplate(pTemplate):getScreen("unavailable") end
			writeData(prefix .. "item", index)
			writeData(prefix .. "recruiter", SceneObject(pNpc):getObjectID())
			local clone = LuaConversationScreen(pScreen):cloneScreen()
			LuaConversationScreen(clone):setCustomDialogText("Purchase one " .. item[1] .. " for 1,000,000 credits? Carried credits are used first, then your bank balance.")
			return clone
		else
			local index, recruiter = readData(prefix .. "item"), readData(prefix .. "recruiter")
			-- Consume the server-side confirmation before attempting any transfer.
			VluFactionMembership:clearPurchase(pPlayer)
			if previousId ~= "confirm_purchase" or selectedOption ~= 0 or recruiter ~= SceneObject(pNpc):getObjectID() then
				return LuaConversationTemplate(pTemplate):getScreen("unavailable")
			end
			return LuaConversationTemplate(pTemplate):getScreen(VluFactionMembership:buySupply(pPlayer, pNpc, index))
		end
	end
	VluFactionMembership:clearPurchase(pPlayer)
	if id == "joined" or id == "left" then
		local session = CreatureObject(pPlayer):getConversationSession()
		local previous = session ~= nil and LuaConversationSession(session):getLastConversationScreen() or nil
		local expected = id == "joined" and "confirm_join" or "confirm_leave"
		if previous == nil or LuaConversationScreen(previous):getScreenID() ~= expected or selectedOption ~= 0 then
			return LuaConversationTemplate(pTemplate):getScreen("unavailable")
		end
		if id == "left" and not VluFactionMembership:canResignDuty(pPlayer, self.faction) then
			return LuaConversationTemplate(pTemplate):getScreen("stand_down_first")
		end
		local member = VluFactionMembership:isMember(pPlayer, self.faction)
		if member ~= (id == "joined") then
			writeScreenPlayData(pPlayer, "VluFactionMembership", self.faction, id == "joined" and "1" or "0")
		end
		CreatureObject(pPlayer):refreshDeathWatchMembership()
		if self.faction == "black_sun" and id == "left" then VluBlackSun:onResign(pPlayer) end
		if self.faction == "death_watch" and id == "left" then VluDeathWatch:onResign(pPlayer) end
	end
	return pScreen
end

VluMembership_death_watch = VluMembershipHandler:new {faction = "death_watch"}
VluMembership_black_sun = VluMembershipHandler:new {faction = "black_sun"}

includeFile("independent_faction_duty.lua")
