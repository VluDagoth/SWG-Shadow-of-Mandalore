dath_discipleScreenplay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "dath_discipleScreenplay",
	planet = "dathomir",
}
registerScreenPlay("dath_discipleScreenplay", true)

function dath_discipleScreenplay:start()
	if isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function dath_discipleScreenplay:spawnMobiles()
	if self.bossId ~= nil and getSceneObject(self.bossId) ~= nil then return end
	local pBoss = VluClassicBoss:spawn(self, self.planet, "dath_disciple", 1085, 103, -4485.1, -99, 0)
	if pBoss == nil then return end
	for _, point in ipairs({
		{1072.3, 103.3, -4472.3, -150}, {1084, 100.8, -4501.6, -65},
		{1062.8, 96.4, -4508.7, -149}, {1054.1, 100.2, -4474.2, -113},
	}) do
		VluClassicBoss:trackSupport(self,
			spawnMobile(self.planet, "nightsister_ascendant", -1, point[1], point[2], point[3], point[4], 0))
	end
end

function dath_discipleScreenplay:queueRocks(pBoss, callback, delays)
	for _, seconds in ipairs(delays) do
		createEvent(seconds * 1000, self.screenplayName, callback, pBoss, "")
	end
end

function dath_discipleScreenplay:npcDamageObserver(pBoss, pAttacker, damage)
	if not VluClassicBoss:isActive(self, pBoss) then return 0 end
	local boss = CreatureObject(pBoss)
	local health, maximum = boss:getHAM(0), boss:getMaxHAM(0)
	if maximum <= 0 then return 0 end
	local thresholds = {0.99, 0.95, 0.70, 0.50, 0.30, 0.10}
	while self.phase < #thresholds and health <= maximum * thresholds[self.phase + 1] do
	self.phase = self.phase + 1
	boss:playEffect("clienteffect/frs_dark_envy.cef", "")
	if self.phase == 1 then
		spatialChat(pBoss, "I am the new Mother of Dathomir. Behold my power!")
		self:queueRocks(pBoss, "rockthrow_last", {5, 10})
	elseif self.phase == 2 then
		self:queueRocks(pBoss, "rockthrow", {5, 10, 20, 30, 50})
	elseif self.phase == 3 then
		self:queueRocks(pBoss, "rockthrow", {0, 5, 10, 15, 20})
	elseif self.phase == 4 then
		spatialChat(pBoss, "My Ascendants will devour you!")
		self:queueRocks(pBoss, "rockthrow_mid", {0, 2, 5, 7, 8})
	elseif self.phase == 5 then
		self:queueRocks(pBoss, "rockthrow_last", {0, 2, 5, 7, 9})
	else
		spatialChat(pBoss, "No... I was shaped by the Masters...")
		self:queueRocks(pBoss, "finisher", {0})
	end
	if self.phase >= 3 and self.phase <= 5 then
		VluClassicBoss:spawnSupport(self, pBoss, pAttacker, "nightsister_ascendant",
			{{-3, 2, 93}, {3, 2, 141}})
	end
	end
	return 0
end

function dath_discipleScreenplay:rockthrow(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 500, 700, 40, "clienteffect/pl_force_lightning_end.cef")
end

function dath_discipleScreenplay:rockthrow_mid(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 800, 900, 40, "clienteffect/pl_force_lightning_end.cef")
end

function dath_discipleScreenplay:rockthrow_last(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 900, 1100, 40, "clienteffect/pl_force_lightning_end.cef")
end

function dath_discipleScreenplay:finisher(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 2400, 3200, 40, "clienteffect/frs_dark_suffering.cef")
end

function dath_discipleScreenplay:bossDead(pBoss)
	VluClassicBoss:finish(self, pBoss)
	return 0
end

function dath_discipleScreenplay:respawn()
	if self.bossId == nil and isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function dath_discipleScreenplay:despawnCorpse(pBoss)
	VluClassicBoss:despawnCorpse(pBoss)
end
