endor_wb = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "endor_wb",
	planet = "endor",
	earthquakeRadius = 7.5,
}
registerScreenPlay("endor_wb", true)

function endor_wb:start()
	if isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function endor_wb:spawnMobiles()
	-- Outdoor coordinates; the dormant 19500000 cell is not part of Endor.
	VluClassicBoss:spawn(self, self.planet, "frenzied_gorax", -4342, 249.4, 7438.5, 169, 0)
end

function endor_wb:queue(pBoss, callback, delays)
	for _, seconds in ipairs(delays) do
		createEvent(seconds * 1000, self.screenplayName, callback, pBoss, "")
	end
end

function endor_wb:npcDamageObserver(pBoss, pAttacker, damage)
	if not VluClassicBoss:isActive(self, pBoss) then return 0 end
	local boss = CreatureObject(pBoss)
	local health, maximum = boss:getHAM(0), boss:getMaxHAM(0)
	if maximum <= 0 then return 0 end
	local thresholds = {0.90, 0.70, 0.50, 0.30, 0.10}
	while self.phase < #thresholds and health <= maximum * thresholds[self.phase + 1] do
	self.phase = self.phase + 1
	boss:playEffect("clienteffect/combat_special_attacker_berserk.cef", "")
	if self.phase == 1 then
		spatialChat(pBoss, "The Gorax slams the ground! Keep moving!")
		self:queue(pBoss, "knockdown", {0})
		self:queue(pBoss, "earthquake", {5})
		self:queue(pBoss, "tremor", {15, 20})
	elseif self.phase == 2 then
		self:queue(pBoss, "knockdown", {0, 13})
		self:queue(pBoss, "earthquake", {5, 15})
		self:queue(pBoss, "tremor", {5})
		self:queue(pBoss, "tremor_mid", {15, 20})
	elseif self.phase == 3 or self.phase == 4 then
		spatialChat(pBoss, "The ground begins to rupture beneath the Gorax!")
		self:queue(pBoss, "knockdown", {0})
		self:queue(pBoss, "earthquake", {0, 17, 25, 45, 65})
		self:queue(pBoss, "tremor_mid", {5, 15, 20})
	else
		spatialChat(pBoss, "The Gorax roars in defiance!")
	end
	end
	return 0
end

function endor_wb:knockdown(pBoss)
	if not VluClassicBoss:isActive(self, pBoss) then return end
	local players = SceneObject(pBoss):getPlayersInRange(40)
	if players == nil then return end
	for _, pPlayer in ipairs(players) do
		if pPlayer ~= nil and not CreatureObject(pPlayer):isDead() then
			CreatureObject(pPlayer):setPosture(KNOCKEDDOWN)
		end
	end
end

function endor_wb:tremor(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 500, 600, 40)
end

function endor_wb:tremor_mid(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 800, 1000, 40)
end

function endor_wb:earthquake(pBoss)
	if not VluClassicBoss:isActive(self, pBoss) then return end
	local players = SceneObject(pBoss):getPlayersInRange(40)
	if players == nil then return end
	for _, pPlayer in ipairs(players) do
		if pPlayer ~= nil and not CreatureObject(pPlayer):isDead() then
			local player = CreatureObject(pPlayer)
			local pBreach = spawnSceneObject(self.planet, "object/static/particle/pt_lok_lava_spirt.iff",
				player:getPositionX(), player:getPositionZ(), player:getPositionY(), 0, 0)
			if pBreach ~= nil then
				createEvent(5000, self.screenplayName, "earthquakeDamage", pBreach, "")
				createEvent(15000, self.screenplayName, "destroyBreach", pBreach, "")
			end
		end
	end
end

function endor_wb:earthquakeDamage(pBreach)
	if pBreach == nil or self.bossId == nil then return end
	local pBoss = getSceneObject(self.bossId)
	if not VluClassicBoss:isActive(self, pBoss) then return end
	local players = SceneObject(pBreach):getPlayersInRange(self.earthquakeRadius)
	if players ~= nil then
		for _, pPlayer in ipairs(players) do
			if pPlayer ~= nil and not CreatureObject(pPlayer):isDead() then
				CreatureObject(pPlayer):addDotState(pBreach, BLEEDING, 450, HEALTH, 60, 100,
					SceneObject(pBreach):getObjectID(), 0)
			end
		end
	end
	createEvent(2000, self.screenplayName, "earthquakeDamage", pBreach, "")
end

function endor_wb:destroyBreach(pBreach)
	if pBreach ~= nil then SceneObject(pBreach):destroyObjectFromWorld() end
end

function endor_wb:bossDead(pBoss)
	VluClassicBoss:finish(self, pBoss)
	return 0
end

function endor_wb:respawn()
	if self.bossId == nil and isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function endor_wb:despawnCorpse(pBoss)
	VluClassicBoss:despawnCorpse(pBoss)
end
