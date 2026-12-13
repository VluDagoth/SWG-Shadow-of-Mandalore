-- Compatibility facade for the active Village Jedi manager. Badge grinding is no
-- longer an unlock source; all pre-Glowy status is owned by CustomJediUnlock.
Glowing = ScreenPlay:new {}

function Glowing:isGlowing(pPlayer)
	if pPlayer == nil then return false end
	return CustomJediUnlock:getStage(pPlayer) >= CustomJediUnlockConfig.stages.GLOWY or
		VillageJediManagerCommon.hasJediProgressionScreenPlayState(pPlayer, VILLAGE_JEDI_PROGRESSION_GLOWING)
end

function Glowing:onPlayerLoggedIn(pPlayer)
	CustomJediUnlock:onPlayerLoggedIn(pPlayer)
end

function Glowing:checkForceStatusCommand(pPlayer)
	CustomJediUnlock:checkForceStatusCommand(pPlayer)
end

function Glowing:registerObservers(pPlayer)
	CustomJediUnlock:registerPlayerObservers(pPlayer)
end

-- Retained for compatibility with any legacy badge observer that was already
-- attached to a character before the custom unlock was installed. Badges are
-- deliberately not an Attunement source and can no longer make a player Glowy.
function Glowing:badgeAwardedEventHandler(pPlayer, pPlayer2, badgeNumber)
	return 0
end

function Glowing:hasRequiredBadgeCount(pPlayer)
	return false
end

function Glowing:getCompletedBadgeTypeCount(pPlayer)
	return 0
end

return Glowing
