-- Encounter-local copies preserve each familiar mob's appearance, equipment,
-- attacks and loot while keeping the level-300 balance out of missions,
-- dungeons, faction pets and recruiter rewards.
local function registerSurpriseMobile(baseTemplate, templateName)
	local mobile = baseTemplate:new {
		level = 300,
		chanceHit = 20,
		damageMin = 10500,
		damageMax = 15000,
		baseXp = 24000,
		baseHAM = 240000,
		baseHAMmax = 300000,
		armor = 2,
		resists = {75,75,75,75,75,75,75,75,75}
	}
	CreatureTemplates:addCreatureTemplate(mobile, templateName)
end

registerSurpriseMobile(black_sun_initiate, "vlu_surprise_black_sun_initiate")
registerSurpriseMobile(black_sun_smuggler, "vlu_surprise_black_sun_smuggler")
registerSurpriseMobile(black_sun_minion, "vlu_surprise_black_sun_minion")
registerSurpriseMobile(black_sun_assassin, "vlu_surprise_black_sun_assassin")
registerSurpriseMobile(black_sun_guard, "vlu_surprise_black_sun_guard")
registerSurpriseMobile(black_sun_henchman, "vlu_surprise_black_sun_henchman")

registerSurpriseMobile(death_watch_bloodguard, "vlu_surprise_death_watch_bloodguard")
registerSurpriseMobile(death_watch_wraith, "vlu_surprise_death_watch_wraith")
registerSurpriseMobile(death_watch_ghost, "vlu_surprise_death_watch_ghost")
registerSurpriseMobile(death_watch_black_sun_assassin, "vlu_surprise_death_watch_assassin")
registerSurpriseMobile(death_watch_black_sun_guard, "vlu_surprise_death_watch_guard")
registerSurpriseMobile(death_watch_black_sun_thug, "vlu_surprise_death_watch_thug")
registerSurpriseMobile(death_watch_overlord_mines, "vlu_surprise_death_watch_overlord")
