tusken_king_bossScreenplay = ScreenPlay:new {
	numberOfActs = 1,
	screenplayName = "tusken_king_bossScreenplay",
	planet = "tatooine",
}
registerScreenPlay("tusken_king_bossScreenplay", true)

function tusken_king_bossScreenplay:start()
	if isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function tusken_king_bossScreenplay:spawnMobiles()
	-- This is the existing Fort Tusken throne cell, not a new world snapshot.
	VluClassicBoss:spawn(self, self.planet, "tusken_king", 37.2, 22.9, 19.7, 165, 1189182)
end

function tusken_king_bossScreenplay:npcDamageObserver(pBoss, pAttacker, damage)
	if not VluClassicBoss:isActive(self, pBoss) then return 0 end
	local boss = CreatureObject(pBoss)
	local health, maximum = boss:getHAM(0), boss:getMaxHAM(0)
	if maximum <= 0 then return 0 end
	local thresholds = {0.90, 0.70, 0.50, 0.30, 0.10}
	while self.phase < #thresholds and health <= maximum * thresholds[self.phase + 1] do
	self.phase = self.phase + 1
	boss:playEffect("clienteffect/combat_special_attacker_berserk.cef", "")
	if self.phase < 5 then
		for _, seconds in ipairs({0, 5, 10, 15, 20}) do
			createEvent(seconds * 1000, self.screenplayName, "poisonbomb", pBoss, "")
		end
		if self.phase >= 2 then
			VluClassicBoss:spawnSupport(self, pBoss, pAttacker, "tusken_king_guard",
				{{-2, 1, -40}, {2, 1, 176}, {0, -2, 199}})
		if pAttacker ~= nil then CreatureObject(pAttacker):sendSystemMessage("You hear Tusken guards approaching!") end
		end
	else
		createEvent(0, self.screenplayName, "tuskenfinisher", pBoss, "")
		spatialChat(pBoss, "The Tusken King roars and swings his gaffi stick with all his strength!")
	end
	end
	return 0
end

function tusken_king_bossScreenplay:poisonbomb(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 400, 500, 40)
end

function tusken_king_bossScreenplay:tuskenfinisher(pBoss)
	VluClassicBoss:damageNearby(self, pBoss, 2800, 4200, 40)
end

function tusken_king_bossScreenplay:bossDead(pBoss)
	VluClassicBoss:finish(self, pBoss)
	return 0
end

function tusken_king_bossScreenplay:respawn()
	if self.bossId == nil and isZoneEnabled(self.planet) then self:spawnMobiles() end
end

function tusken_king_bossScreenplay:despawnCorpse(pBoss)
	VluClassicBoss:despawnCorpse(pBoss)
end
