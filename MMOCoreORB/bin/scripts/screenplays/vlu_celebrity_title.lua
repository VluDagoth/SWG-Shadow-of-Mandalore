VluCelebrityTitle = ScreenPlay:new { screenplayName = "VluCelebrityTitle" }
registerScreenPlay("VluCelebrityTitle", false)

function VluCelebrityTitle:reconcile(pPlayer)
	if pPlayer == nil then return end
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return end
	local ghost = PlayerObject(pGhost)
	if ghost:hasBadge(167) or ghost:hasBadge(168) or ghost:hasBadge(169) then
		if not CreatureObject(pPlayer):hasSkill("celebrity_killer") then
			awardSkill(pPlayer, "celebrity_killer")
		end
	end
	-- Never select a title here. Clearing/switching the active title must survive
	-- login, and earning another badge must not erase the persistent unlock.
end

function VluCelebrityTitle:badgeAwarded(pPlayer, pPlayer2, badgeNumber)
	if badgeNumber == 167 or badgeNumber == 168 or badgeNumber == 169 then
		self:reconcile(pPlayer)
	end
	return 0
end

function VluCelebrityTitle:onLogin(pPlayer)
	if pPlayer == nil then return end
	dropObserver(BADGEAWARDED, "VluCelebrityTitle", "badgeAwarded", pPlayer)
	createObserver(BADGEAWARDED, "VluCelebrityTitle", "badgeAwarded", pPlayer)
	self:reconcile(pPlayer)
end
