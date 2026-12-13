includeFile("events/vlu_hollow_signal_data.lua")

VluHollowSignal = ScreenPlay:new {screenplayName = "VluHollowSignal"}
registerScreenPlay("VluHollowSignal", true)

function VluHollowSignal:key(suffix) return self.screenplayName .. ":" .. suffix end
function VluHollowSignal:ledger() return self.screenplayName .. ":" .. VluHollowSignalData.edition end
function VluHollowSignal:value(p, key) return tonumber(readScreenPlayData(p, self:ledger(), key)) or 0 end
function VluHollowSignal:save(p, key, value) writeScreenPlayData(p, self:ledger(), key, tostring(value)) end
function VluHollowSignal:active()
	local d, now = VluHollowSignalData, os.time()
	return d.enabled and d.startsAt > 0 and d.endsAt > d.startsAt and now >= d.startsAt and now < d.endsAt
end

function VluHollowSignal:start()
	-- Runtime IDs use engine shared memory, not per-Lua-thread table members.
	if readData(self:key("scheduled")) ~= 0 then return end
	writeData(self:key("scheduled"), 1)
	createEvent(1000, self.screenplayName, "tick", nil, "")
end

function VluHollowSignal:removeObject(id)
	local p = getSceneObject(id)
	if p ~= nil then SceneObject(p):destroyObjectFromWorld() end
end

function VluHollowSignal:clearSite(i)
	local key = self:key("site:" .. i .. ":")
	local bossId = readData(key .. "boss")
	-- Invalidate first so queued damage/death callbacks cannot reward a despawn.
	deleteData(key .. "boss")
	if bossId ~= 0 then
		deleteData(self:key("boss:" .. bossId))
		deleteData(self:key("phase:" .. bossId))
		deleteStringData(self:key("participants:" .. bossId))
		self:removeObject(bossId)
	end
	for n = 1, 6 do
		local k = key .. "guard:" .. n
		self:removeObject(readData(k))
		deleteData(k)
	end
	deleteData(key .. "born")
end

function VluHollowSignal:stopEvent()
	serverBroadcastGalaxy("The Hollow Signal festival has ended. Your investigation record and reward ledger have been preserved.")
	for i = 1, #VluHollowSignalData.sites do
		local boss = getSceneObject(readData(self:key("site:" .. i .. ":boss")))
		if boss ~= nil then
			-- Actor-bound tasks serialize against damage/death callbacks.
			createEvent(1, self.screenplayName, "retireSite", boss, tostring(i))
		else self:clearSite(i) end
		local corpseKey = self:key("site:" .. i .. ":corpse")
		self:removeObject(readData(corpseKey))
		deleteData(corpseKey)
	end
	for i = 1, #VluHollowSignalData.hubs do
		for _, part in ipairs({"host", "web", "watcher"}) do
			local k = self:key("hub:" .. i .. ":" .. part)
			local id = readData(k)
			deleteData(self:key("host:" .. id))
			self:removeObject(id)
			deleteData(k)
		end
	end
	deleteData(self:key("running"))
end

function VluHollowSignal:spawnHubs()
	for i, hub in ipairs(VluHollowSignalData.hubs) do
		if isZoneEnabled(hub.planet) then
			local k = self:key("hub:" .. i .. ":")
			if getSceneObject(readData(k .. "host")) == nil then
				local p = spawnMobile(hub.planet, "vlu_hollow_steward", -1, hub.x, hub.z, hub.y, hub.heading, 0)
				if p ~= nil then
					local id = SceneObject(p):getObjectID()
					writeData(k .. "host", id)
					writeData(self:key("host:" .. id), i)
				end
			end
			for _, prop in ipairs({{"web", "object/tangible/event_perk/halloween_spider_web_01.iff", -3},
				{"watcher", "object/tangible/storyteller/prop/pr_scarecrow_01.iff", 3}}) do
				if getSceneObject(readData(k .. prop[1])) == nil then
					local p = spawnSceneObject(hub.planet, prop[2], hub.x + prop[3], hub.z, hub.y + 3, 0, 0)
					if p ~= nil then writeData(k .. prop[1], SceneObject(p):getObjectID()) end
				end
			end
		end
	end
end

function VluHollowSignal:spawnSite(i)
	local site = VluHollowSignalData.sites[i]
	if not self:active() or site == nil or not isZoneEnabled(site.planet) then return false end
	local key = self:key("site:" .. i .. ":")
	if getSceneObject(readData(key .. "boss")) ~= nil then return false end
	if os.time() < readData(key .. "ready") then return false end
	-- Clear any tracked guards left by an interrupted previous death callback.
	self:clearSite(i)
	-- Never force a spawn through collision/no-build checks. Retry next tick.
	local point = getSpawnPoint(site.planet, site.x, site.y, 10, 45, false)
	if point == nil or getCityRegionAt(site.planet, point[1], point[3]) ~= nil
		or getPlayerCitySpawnStatus(site.planet, point[1], point[3]) ~= 0 then return false end
	local p = spawnMobile(site.planet, site.boss, -1, point[1], point[2], point[3], 0, 0)
	if p == nil then return false end
	local id = SceneObject(p):getObjectID()
	writeData(key .. "boss", id)
	writeData(key .. "born", os.time())
	writeData(self:key("boss:" .. id), i)
	createObserver(DAMAGERECEIVED, self.screenplayName, "onDamage", p)
	createObserver(OBJECTDESTRUCTION, self.screenplayName, "onDeath", p)
	return true
end

function VluHollowSignal:tick()
	if self:active() then
		if readData(self:key("running")) == 0 then
			serverBroadcastGalaxy("The Hollow Signal festival is open! Visit a Festival Steward in Mos Eisley or Moenia for tales, keepsakes and an investigation across Tatooine, Dathomir, Endor and Yavin IV.")
		end
		writeData(self:key("running"), 1)
		self:spawnHubs()
		for i = 1, #VluHollowSignalData.sites do
			local key = self:key("site:" .. i .. ":")
			local id, born = readData(key .. "boss"), readData(key .. "born")
			if id ~= 0 then
				local boss = getSceneObject(id)
				if boss == nil then
					writeData(key .. "ready", os.time() + VluHollowSignalData.respawnSeconds)
					self:clearSite(i)
				elseif os.time() - born >= VluHollowSignalData.lifetimeSeconds then
					createEvent(1, self.screenplayName, "retireSite", boss, tostring(i))
				end
			end
			self:spawnSite(i)
		end
	elseif readData(self:key("running")) ~= 0 then self:stopEvent() end
	createEvent(VluHollowSignalData.checkSeconds * 1000, self.screenplayName, "tick", nil, "")
end

function VluHollowSignal:retireSite(pBoss, args)
	local i = tonumber(args)
	if pBoss == nil or VluHollowSignalData.sites[i] == nil then return end
	local key = self:key("site:" .. i .. ":")
	if readData(key .. "boss") ~= SceneObject(pBoss):getObjectID() then return end
	if self:active() and os.time() - readData(key .. "born") < VluHollowSignalData.lifetimeSeconds then return end
	writeData(key .. "ready", os.time() + VluHollowSignalData.respawnSeconds)
	self:clearSite(i)
end

function VluHollowSignal:bossSite(p)
	if p == nil or not self:active() then return nil end
	local id = SceneObject(p):getObjectID()
	local i = readData(self:key("boss:" .. id))
	if VluHollowSignalData.sites[i] == nil or readData(self:key("site:" .. i .. ":boss")) ~= id then return nil end
	return i
end

function VluHollowSignal:playerOwner(p)
	if p == nil then return nil end
	if SceneObject(p):isPlayerCreature() then return p end
	if not SceneObject(p):isCreatureObject() then return nil end
	local owner = CreatureObject(p):getOwner()
	if owner ~= nil and SceneObject(owner):isPlayerCreature() then return owner end
	return nil
end

function VluHollowSignal:onDamage(pBoss, pAttacker)
	local i = self:bossSite(pBoss)
	if i == nil or CreatureObject(pBoss):isDead() then return 0 end
	local id = SceneObject(pBoss):getObjectID()
	local p = self:playerOwner(pAttacker)
	if p ~= nil then
		local key = self:key("participants:" .. id)
		local list = readStringData(key)
		local token = "," .. SceneObject(p):getObjectID() .. ","
		if not string.find(list, token, 1, true) and #list < 16000 then writeStringData(key, list .. token) end
	end
	local maximum = CreatureObject(pBoss):getMaxHAM(0)
	if maximum <= 0 then return 0 end
	local key = self:key("phase:" .. id)
	local phase = readData(key)
	local fraction = CreatureObject(pBoss):getHAM(0) / maximum
	while phase < 3 and fraction <= ({0.75, 0.50, 0.25})[phase + 1] do
		phase = phase + 1
		writeData(key, phase)
		spatialChat(pBoss, "The signal gathers around me! Leave the circle before it breaks!")
		CreatureObject(pBoss):playEffect("clienteffect/combat_pt_electricalfield.cef", "")
		createEvent(5000, self.screenplayName, "signalPulse", pBoss, "")
		local site = VluHollowSignalData.sites[i]
		for n = 1, 2 do
			-- The boss and lair occupy much of the old 6-15 m ring. Live logs
			-- showed this search failing at the Silent Caravan. Keep guards near
			-- the fight without forcing a collision or crossing a city boundary.
			local point = getSpawnPoint(site.planet, SceneObject(pBoss):getWorldPositionX(), SceneObject(pBoss):getWorldPositionY(), 18, 35, false)
			if point ~= nil and getCityRegionAt(site.planet, point[1], point[3]) == nil
				and getPlayerCitySpawnStatus(site.planet, point[1], point[3]) == 0 then
				local guard = spawnMobile(site.planet, site.guard, -1, point[1], point[2], point[3], 0, 0)
				if guard ~= nil then
					writeData(self:key("site:" .. i .. ":guard:" .. ((phase - 1) * 2 + n)), SceneObject(guard):getObjectID())
					if pAttacker ~= nil then CreatureObject(guard):engageCombat(pAttacker) end
				end
			end
		end
	end
	return 0
end

function VluHollowSignal:signalPulse(pBoss)
	if self:bossSite(pBoss) == nil or CreatureObject(pBoss):isDead() then return end
	for _, p in ipairs(SceneObject(pBoss):getPlayersInRange(12) or {}) do
		if SceneObject(p):getParentID() == 0 and not CreatureObject(p):isDead() then
			CreatureObject(p):inflictDamage(pBoss, 0, 1500, 0)
			CreatureObject(p):sendSystemMessage("The Hollow Signal surges through the inner circle!")
		end
	end
end

function VluHollowSignal:eligibleNearby(p, pBoss)
	return p ~= nil and SceneObject(p):isPlayerCreature() and SceneObject(p):getParentID() == 0
		and SceneObject(p):getZoneName() == SceneObject(pBoss):getZoneName()
		and SceneObject(p):getDistanceTo(pBoss) <= 100 and not CreatureObject(p):isDead()
end

function VluHollowSignal:onDeath(pBoss, pKiller)
	local i = self:bossSite(pBoss)
	if i == nil or not CreatureObject(pBoss):isDead() then return 0 end
	local id = SceneObject(pBoss):getObjectID()
	-- Death may be reported more than once. Invalidate before queuing any award.
	-- Set the cooldown FIRST so the scheduler cannot spawn a successor while
	-- this death callback is still cleaning its guards and enumerating players.
	writeData(self:key("site:" .. i .. ":ready"), os.time() + VluHollowSignalData.respawnSeconds)
	deleteData(self:key("boss:" .. id))
	deleteData(self:key("site:" .. i .. ":boss"))
	local recipients = {}
	local function add(p)
		if self:eligibleNearby(p, pBoss) then recipients[SceneObject(p):getObjectID()] = p end
	end
	local function addParty(p)
		p = self:playerOwner(p)
		if not self:eligibleNearby(p, pBoss) then return end
		add(p)
		for n = 0, CreatureObject(p):getGroupSize() - 1 do add(CreatureObject(p):getGroupMember(n)) end
	end
	for playerId in string.gmatch(readStringData(self:key("participants:" .. id)), ",(%d+),") do addParty(getSceneObject(tonumber(playerId))) end
	for _, p in ipairs(CreatureObject(pBoss):getDamageDealerList() or {}) do addParty(p) end
	for _, p in ipairs(CreatureObject(pBoss):getHealingThreatList() or {}) do addParty(p) end
	addParty(pKiller)
	for _, p in pairs(recipients) do createEvent(1, self.screenplayName, "awardEncounter", p, tostring(i)) end
	deleteStringData(self:key("participants:" .. id))
	deleteData(self:key("phase:" .. id))
	self:clearSite(i)
	writeData(self:key("site:" .. i .. ":corpse"), id)
	createEvent(120000, self.screenplayName, "despawnCorpse", pBoss, "")
	return 0
end

function VluHollowSignal:despawnCorpse(p) if p ~= nil then SceneObject(p):destroyObjectFromWorld() end end

-- All player ledger mutations run as player-bound ScreenPlayTasks (native lock).
function VluHollowSignal:awardEncounter(p, args)
	local i = tonumber(args)
	if p == nil or not self:active() or VluHollowSignalData.sites[i] == nil or self:value(p, "enrolled") ~= 1 then return end
	local day = math.floor(os.time() / 86400)
	if i < 4 or (self:value(p, "seal:1") == 1 and self:value(p, "seal:2") == 1 and self:value(p, "seal:3") == 1) then
		self:save(p, "seal:" .. i, 1)
	end
	if self:value(p, "bossDay:" .. i) == day then
		CreatureObject(p):sendSystemMessage("Hollow Signal: your investigation progress has been updated. You already earned this encounter's favors today.")
		return
	end
	self:save(p, "bossDay:" .. i, day)
	self:save(p, "favors", self:value(p, "favors") + 12)
	CreatureObject(p):sendSystemMessage("Hollow Signal: encounter completed. You earned 12 festival favors. Visit a steward for your next waypoint or rewards.")
	if i == 4 and self:value(p, "seal:4") ~= 1 then
		CreatureObject(p):sendSystemMessage("The finale seal requires the Tatooine, Dathomir and Endor seals first. Return after collecting them; daily favor limits still apply.")
	end
end

function VluHollowSignal:validHost(p, npcId)
	local npc = getSceneObject(npcId)
	if not self:active() or p == nil or npc == nil or readData(self:key("host:" .. npcId)) == 0 then return nil end
	if SceneObject(p):getZoneName() ~= SceneObject(npc):getZoneName() or SceneObject(p):getParentID() ~= 0
		or SceneObject(p):getDistanceTo(npc) > 12 or CreatureObject(p):isDead() then return nil end
	return npc
end

function VluHollowSignal:showMenu(p, args)
	local npcId = tonumber(args)
	local npc = self:validHost(p, npcId)
	if npc == nil then return end
	local options = {{"Join the investigation / view my progress", 0}, {"Trick or tale: collect this city's daily festival favor", 0}}
	for _, site in ipairs(VluHollowSignalData.sites) do table.insert(options, {"Waypoint: " .. site.name .. " (" .. site.planet .. ")", 0}) end
	for _, reward in ipairs(VluHollowSignalData.rewards) do table.insert(options, {reward.name .. " - " .. reward.cost .. " favors", 0}) end
	local text = "Hutt-sponsored celebrations in Mos Eisley and Moenia have uncovered a signal crossing four worlds. Join here, then investigate Tatooine, Dathomir and Endor in any order before the Yavin IV finale. Bring a group for the bosses.\n\nEach city awards 5 favors once per UTC day. Each boss awards 12 once per UTC day to nearby participants and their nearby group members. No forced PvP. Your favors: " .. self:value(p, "favors") .. ". Reward quantities are limited per character for this festival."
	LuaSuiManager():sendListBox(npc, p, "The Hollow Signal", text, 2, "Cancel", "", "Choose", self.screenplayName, "onSelection", 12, options)
end

function VluHollowSignal:onSelection(p, pSui, eventIndex, arg0)
	if p == nil or pSui == nil or tonumber(eventIndex) ~= 0 then return end
	local npc = LuaSuiBox(pSui):getUsingObject()
	local index = tonumber(arg0)
	if npc == nil or index == nil or index ~= math.floor(index) or index < 0 or index >= 6 + #VluHollowSignalData.rewards then return end
	createEvent(1, self.screenplayName, "performAction", p, SceneObject(npc):getObjectID() .. ":" .. index)
end

function VluHollowSignal:performAction(p, args)
	local id, selected = string.match(args or "", "^(%d+):(%d+)$")
	if id == nil then return end
	local npcId, index = tonumber(id), tonumber(selected)
	if self:validHost(p, npcId) == nil then return end
	if index == 0 then
		self:save(p, "enrolled", 1)
		local progress = {}
		for i, site in ipairs(VluHollowSignalData.sites) do table.insert(progress, site.name .. ": " .. (self:value(p, "seal:" .. i) == 1 and "complete" or "awaiting investigation")) end
		CreatureObject(p):sendSystemMessage("You are registered for the Hollow Signal. " .. table.concat(progress, "; "))
	elseif self:value(p, "enrolled") ~= 1 then
		CreatureObject(p):sendSystemMessage("Choose 'Join the investigation' first. You can earn decorations through peaceful festival visits too.")
	elseif index == 1 then
		local city = readData(self:key("host:" .. npcId))
		local day = math.floor(os.time() / 86400)
		if self:value(p, "taleDay:" .. city) == day then CreatureObject(p):sendSystemMessage("You have already collected this city's favor today. Come back after 00:00 UTC."); return end
		self:save(p, "taleDay:" .. city, day)
		self:save(p, "favors", self:value(p, "favors") + 5)
		CreatureObject(p):sendSystemMessage(VluHollowSignalData.tales[(day + city) % #VluHollowSignalData.tales + 1] .. " You earned 5 festival favors.")
	elseif index >= 2 and index <= 5 then self:waypoint(p, index - 1)
	elseif index >= 6 then self:redeem(p, index - 5) end
end

function VluHollowSignal:waypoint(p, i)
	local site = VluHollowSignalData.sites[i]
	local ghost = CreatureObject(p):getPlayerObject()
	if ghost == nil or site == nil then return end
	local old = self:value(p, "waypoint")
	if old ~= 0 then PlayerObject(ghost):removeWaypoint(old, true) end
	local boss = getSceneObject(readData(self:key("site:" .. i .. ":boss")))
	local x, y = site.x, site.y
	if boss ~= nil then x, y = SceneObject(boss):getWorldPositionX(), SceneObject(boss):getWorldPositionY() end
	-- Keep the marker through relogs; the ledger stores its ID so a later choice
	-- can replace only this festival waypoint.
	local waypoint = PlayerObject(ghost):addWaypoint(site.planet, "Hollow Signal - " .. site.name, "Festival investigation", x, y, WAYPOINTORANGE, true, true, 0, 1)
	self:save(p, "waypoint", waypoint or 0)
	if boss == nil then
		CreatureObject(p):sendSystemMessage("Festival waypoint added to the investigation area. Its encounter is not active right now; check back after it recovers.")
	else
		CreatureObject(p):sendSystemMessage("Festival waypoint added to the active encounter.")
	end
end

function VluHollowSignal:redeem(p, i)
	local reward = VluHollowSignalData.rewards[i]
	if reward == nil then return end
	if self:value(p, "pendingReward") ~= 0 then CreatureObject(p):sendSystemMessage("A prior festival delivery needs staff verification. Your ledger has been preserved; no further favors were spent."); return end
	local balance = self:value(p, "favors")
	local count = self:value(p, "redeemed:" .. i)
	if balance < reward.cost then CreatureObject(p):sendSystemMessage("You need more festival favors for that reward."); return end
	if count >= reward.limit then CreatureObject(p):sendSystemMessage("You have reached this reward's festival limit."); return end
	if reward.finale and self:value(p, "seal:4") ~= 1 then CreatureObject(p):sendSystemMessage("Complete all four investigations to claim the finale keepsake."); return end
	local inv = SceneObject(p):getSlottedObject("inventory")
	if inv == nil or SceneObject(inv):isContainerFullRecursive() then CreatureObject(p):sendSystemMessage("Make room in your inventory first. No favors were spent."); return end
	-- Reserve before grant. Interrupted deliveries fail closed for staff review,
	-- not an automatic refund which could duplicate a successfully saved item.
	self:save(p, "pendingReward", i)
	self:save(p, "pendingBalance", balance)
	self:save(p, "pendingItem", 0)
	self:save(p, "favors", balance - reward.cost)
	local item = giveItem(inv, reward.template, -1)
	if item == nil then
		self:save(p, "favors", balance)
		self:save(p, "pendingReward", 0)
		CreatureObject(p):sendSystemMessage("The reward could not be delivered. Your favors have been restored.")
		return
	end
	self:save(p, "pendingItem", SceneObject(item):getObjectID())
	SceneObject(item):setCustomObjectName(reward.name)
	self:save(p, "redeemed:" .. i, count + 1)
	self:save(p, "pendingReward", 0)
	CreatureObject(p):sendSystemMessage("Received " .. reward.name .. ". Festival favors remaining: " .. (balance - reward.cost))
end

VluHollowSignalConvoHandler = conv_handler:new {}
function VluHollowSignalConvoHandler:runScreenHandlers(pTemplate, pPlayer, pNpc, selectedOption, pScreen)
	if pPlayer ~= nil and pNpc ~= nil and pScreen ~= nil and LuaConversationScreen(pScreen):getScreenID() == "menu" then
		createEvent(1, "VluHollowSignal", "showMenu", pPlayer, tostring(SceneObject(pNpc):getObjectID()))
	end
	return pScreen
end
