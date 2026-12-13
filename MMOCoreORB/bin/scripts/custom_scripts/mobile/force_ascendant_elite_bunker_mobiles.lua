-- Narrow mission-only derivatives. All donors are loaded before this custom
-- mobile loader. Preserve general appearances/weapons/loot and active Knight
-- combat/loot; never enable the dormant fdark_jedi_knight catalog.
local function eliteGeneral(general, battlefieldTrooper)
	return general:new {
		level = battlefieldTrooper.level,
		chanceHit = battlefieldTrooper.chanceHit,
		damageMin = battlefieldTrooper.damageMin,
		damageMax = battlefieldTrooper.damageMax,
		baseXp = battlefieldTrooper.baseXp,
		baseHAM = battlefieldTrooper.baseHAM,
		baseHAMmax = battlefieldTrooper.baseHAMmax,
		armor = battlefieldTrooper.armor,
		resists = battlefieldTrooper.resists,
		optionsBitmask = AIENABLED,
		conversationTemplate = "",
	}
end

force_ascendant_rebel_elite_high_general = eliteGeneral(rebel_high_general, fbase_rebel_elite_heavy_trooper_extreme)
CreatureTemplates:addCreatureTemplate(force_ascendant_rebel_elite_high_general, "force_ascendant_rebel_elite_high_general")

force_ascendant_imperial_elite_high_general = eliteGeneral(imperial_high_general, fbase_elite_dark_trooper_extreme)
CreatureTemplates:addCreatureTemplate(force_ascendant_imperial_elite_high_general, "force_ascendant_imperial_elite_high_general")

-- The loaded Dark Jedi Knight is a neutral hostile CL265 NPC. Give ONLY this
-- derivative Imperial allegiance, avoiding friendly fire on its own guards.
force_ascendant_imperial_bunker_dark_jedi_knight = dark_jedi_knight:new {
	faction = "imperial",
	socialGroup = "imperial",
	pvpBitmask = ATTACKABLE,
}
CreatureTemplates:addCreatureTemplate(force_ascendant_imperial_bunker_dark_jedi_knight, "force_ascendant_imperial_bunker_dark_jedi_knight")
