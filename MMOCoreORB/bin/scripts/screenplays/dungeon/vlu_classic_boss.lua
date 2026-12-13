-- Shared lifecycle for the four public, non-instanced boss encounters.
VluClassicBoss = {}

function VluClassicBoss:spawn(screenplay, planet, template, x, z, y, heading, cell)
	if screenplay.bossId ~= nil then
		local pExisting = getSceneObject(screenplay.bossId)
		if pExisting ~= nil then return pExisting end
	end

	local pBoss = spawnMobile(planet, template, -1, x, z, y, heading, cell)
	if pBoss == nil then
		printLuaError("Vlu boss spawn failed: " .. screenplay.screenplayName .. " / " .. template)
		return nil
	end

	screenplay.bossId = SceneObject(pBoss):getObjectID()
	screenplay.phase = 0
	screenplay.supportIds = {}
	createObserver(DAMAGERECEIVED, screenplay.screenplayName, "npcDamageObserver", pBoss)
	createObserver(OBJECTDESTRUCTION, screenplay.screenplayName, "bossDead", pBoss)
	print("Vlu classic boss ready: " .. screenplay.screenplayName)
	return pBoss
end

function VluClassicBoss:isActive(screenplay, pBoss)
	return pBoss ~= nil and screenplay.bossId ~= nil
		and SceneObject(pBoss):getObjectID() == screenplay.bossId
		and not CreatureObject(pBoss):isDead()
end

function VluClassicBoss:trackSupport(screenplay, pMobile)
	if pMobile ~= nil then
		screenplay.supportIds[#screenplay.supportIds + 1] = SceneObject(pMobile):getObjectID()
	end
	return pMobile
end

function VluClassicBoss:spawnSupport(screenplay, pBoss, pTarget, template, offsets)
	if not self:isActive(screenplay, pBoss) then return end
	local boss = CreatureObject(pBoss)
	local x, z, y = boss:getPositionX(), boss:getPositionZ(), boss:getPositionY()
	local cell = SceneObject(pBoss):getParentID()
	for _, offset in ipairs(offsets) do
		local pGuard = self:trackSupport(screenplay,
			spawnMobile(screenplay.planet, template, -1, x + offset[1], z, y + offset[2], offset[3], cell))
		if pGuard ~= nil and pTarget ~= nil then CreatureObject(pGuard):engageCombat(pTarget) end
	end
end

function VluClassicBoss:damageNearby(screenplay, pBoss, low, high, radius, effect)
	if not self:isActive(screenplay, pBoss) then return end
	local players = SceneObject(pBoss):getPlayersInRange(radius)
	if players == nil then return end
	for _, pPlayer in ipairs(players) do
		if pPlayer ~= nil and not CreatureObject(pPlayer):isDead() then
			CreatureObject(pPlayer):inflictDamage(pPlayer, 0, getRandomNumber(low, high), 1)
			if effect ~= nil then CreatureObject(pPlayer):playEffect(effect, "") end
		end
	end
end

function VluClassicBoss:rewardNearby(pBoss)
	local players = SceneObject(pBoss):getPlayersInRange(100)
	if players == nil then return end
	for _, pPlayer in ipairs(players) do
		if pPlayer ~= nil then
			local pInventory = SceneObject(pPlayer):getSlottedObject("inventory")
			if pInventory ~= nil and not SceneObject(pInventory):isContainerFullRecursive() then
				giveItem(pInventory, "object/tangible/item/stardust_pvp_token_generic.iff", -1)
			else
				CreatureObject(pPlayer):sendSystemMessage("You did not receive a boss token because your inventory is full.")
			end
		end
	end
end

function VluClassicBoss:finish(screenplay, pBoss)
	if pBoss == nil or screenplay.bossId ~= SceneObject(pBoss):getObjectID() then return false end
	screenplay.bossId = nil -- pending damage events now become harmless
	screenplay.phase = 0
	self:rewardNearby(pBoss)
	for _, id in ipairs(screenplay.supportIds or {}) do
		local pGuard = getSceneObject(id)
		if pGuard ~= nil then SceneObject(pGuard):destroyObjectFromWorld() end
	end
	screenplay.supportIds = {}
	createEvent(120000, screenplay.screenplayName, "despawnCorpse", pBoss, "")
	createEvent(1800 * 1000, screenplay.screenplayName, "respawn", nil, "")
	return true
end

function VluClassicBoss:despawnCorpse(pBoss)
	if pBoss ~= nil then SceneObject(pBoss):destroyObjectFromWorld() end
end
