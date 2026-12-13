dant_discipleScreenplay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "dant_discipleScreenplay",
	planet = "dantooine",
}
registerScreenPlay("dant_discipleScreenplay", true)

function dant_discipleScreenplay:start()
	if isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function dant_discipleScreenplay:spawnMobiles()
	if self.bossId ~= nil and getSceneObject(self.bossId) ~= nil then return end
	-- These are outdoor world coordinates. The dormant script's 15098000 parent
	-- was not a validated Dantooine cell and would prevent a safe spawn.
	local pBoss = VluClassicBoss:spawn(self, self.planet, "dant_disciple", 4331.3, 25.8, 3907.1, -14, 0)
	if pBoss == nil then return end
	VluClassicBoss:trackSupport(self, spawnMobile(self.planet, "janta_scion", -1, 4335.6, 25.7, 3910.4, -28, 0))
	VluClassicBoss:trackSupport(self, spawnMobile(self.planet, "janta_scion", -1, 4326.1, 25.0, 3907.9, 14, 0))
end

function dant_discipleScreenplay:queueRocks(pBoss, callback, delays)
	for _, seconds in ipairs(delays) do
		createEvent(seconds * 1000, self.screenplayName, callback, pBoss, "")
	end
end

function dant_discipleScreenplay:npcDamageObserver(pBoss, pAttacker, damage)
	if not VluClassicBoss:isActive(self, pBoss) then return 0 end
	local boss = CreatureObject(pBoss)
	local health, maximum = boss:getHAM(0), boss:getMaxHAM(0)
	if maximum <= 0 then return 0 end
	local thresholds = {0.99, 0.95, 0.70, 0.50, 0.30, 0.10}
	while self.phase < #thresholds and health <= maximum * thresholds[self.phase + 1] do
	self.phase = self.phase + 1
	boss:playEffect("clienteffect/frs_dark_envy.cef", "")
	if self.phase == 1 then
		spatialChat(pBoss, "It was foolish of you to challenge me.")
		self:queueRocks(pBoss, "rockthrow_last", {5, 10})
	elseif self.phase == 2 then
		self:queueRocks(pBoss, "rockthrow", {5, 10, 20, 30, 50})
	elseif self.phase == 3 then
		self:queueRocks(pBoss, "rockthrow", {0, 5, 10, 15, 20})
	elseif self.phase == 4 then
		spatialChat(pBoss, "My Scions will destroy you!")
		self:queueRocks(pBoss, "rockthrow_mid", {0, 2, 5, 7, 8})
	elseif self.phase == 5 then
		self:queueRocks(pBoss, "rockthrow_last", {0, 2, 5, 7, 9})
	else
		spatialChat(pBoss, "Your life force is mine!")
		self:queueRocks(pBoss, "finisher", {0})
	end
	if self.phase >= 3 and self.phase <= 5 then
		VluClassicBoss:spawnSupport(self, pBoss, pAttacker, "janta_scion",
			{{-3, 2, 93}, {3, 2, 141}, {-3, -2, 173}, {3, -2, -173}})
	end
	end
	return 0
end

function dant_discipleScreenplay:rockthrow(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 500, 700, 40, "clienteffect/pl_force_lightning_end.cef")
end

function dant_discipleScreenplay:rockthrow_mid(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 800, 900, 40, "clienteffect/pl_force_lightning_end.cef")
end

function dant_discipleScreenplay:rockthrow_last(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 900, 1100, 40, "clienteffect/pl_force_lightning_end.cef")
end

function dant_discipleScreenplay:finisher(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 2400, 3200, 40, "clienteffect/frs_dark_suffering.cef")
end

function dant_discipleScreenplay:bossDead(pBoss)
	VluClassicBoss:finish(self, pBoss)
	return 0
end

function dant_discipleScreenplay:respawn()
	if self.bossId == nil and isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function dant_discipleScreenplay:despawnCorpse(pBoss)
	VluClassicBoss:despawnCorpse(pBoss)
end
