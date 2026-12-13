includeFile("vlu_celebrity_title.lua")
includeFile("vlu_dagoth_profession_reset.lua")
PlayerTriggers = { }

VluDagothTitleReconciliation = ScreenPlay:new {
	screenplayName = "VluDagothTitleReconciliation"
}
registerScreenPlay("VluDagothTitleReconciliation", false)

function VluDagothTitleReconciliation:reconcile(pPlayer)
	if pPlayer == nil or SceneObject(pPlayer):getObjectID() ~= 281474996813217 then return end
	local pGhost = CreatureObject(pPlayer):getPlayerObject()
	if pGhost == nil then return end

	local titleSkill = "vlu_title_death_watch_overlord"
	if not CreatureObject(pPlayer):hasSkill(titleSkill) then awardSkill(pPlayer, titleSkill) end
	-- Neither getTitle nor setTitle is exported to Lua on this Core. Grant
	-- the title skill using the supported API; selection uses the normal UI.
	if readScreenPlayData(pPlayer, "VluDagothAdmin", "DeathWatchOverlordTitle") ~= "complete" and
		CreatureObject(pPlayer):hasSkill(titleSkill) then
		CreatureObject(pPlayer):sendSystemMessage("Death Watch Overlord is available in your character title list.")
		writeScreenPlayData(pPlayer, "VluDagothAdmin", "DeathWatchOverlordTitle", "complete")
	end
end

function VluDagothTitleReconciliation:reconcileDelayed(pPlayer)
	self:reconcile(pPlayer)
end

function PlayerTriggers:playerLoggedIn(pPlayer)
	if (pPlayer == nil) then
		return
	end

	-- Preserve the earned title, but retire the superseded repeating profession
	-- grants and badge cleanup. The owner now requests Bounty Hunter only.
	if SceneObject(pPlayer):getObjectID() == 281474996813217 then
		-- Reconcile immediately and once more after other login-time skill/title
		-- handlers finish; the completion marker keeps this one-time grant safe.
		VluDagothTitleReconciliation:reconcile(pPlayer)
		createEvent(15 * 1000, "VluDagothTitleReconciliation", "reconcileDelayed", pPlayer, "")
	end

	VluCelebrityTitle:onLogin(pPlayer)
	VluAdventures:onLogin(pPlayer)
	VluFactionMembership:resumeDuty(pPlayer)
	VluBlackSun:onLogin(pPlayer)
	VluSmuggler:onLogin(pPlayer)
	VluRanger:onLogin(pPlayer)
	VluDeathWatch:onLogin(pPlayer)
	OuterRimInvasion:onPlayerLoggedIn(pPlayer)
	VluUfoAbduction:onPlayerLoggedIn(pPlayer)
	VluBigToothEncounter:onPlayerLoggedIn(pPlayer)
	ServerEventAutomation:playerLoggedIn(pPlayer)
	BestineElection:playerLoggedIn(pPlayer)
	VluDagothProfessionReset:onLogin(pPlayer)
end

function PlayerTriggers:playerLoggedOut(pPlayer)
	if (pPlayer == nil) then
		return
	end
	ServerEventAutomation:playerLoggedOut(pPlayer)
	VluBlackSun:onLogout(pPlayer)
	VluDeathWatch:onLogout(pPlayer)
end
