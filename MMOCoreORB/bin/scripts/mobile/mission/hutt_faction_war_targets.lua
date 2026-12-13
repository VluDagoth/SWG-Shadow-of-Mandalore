-- Wilderness faction-war variants. Allied Black Sun and Death Watch troops
-- are strengthened for the large battles but intentionally carry no bunker
-- loot, preventing unattended NPC combat from becoming a loot generator.

local warAllyStats = {
	level = 170,
	chanceHit = 3.8,
	damageMin = 1250 * 8,
	damageMax = 1750 * 8,
	baseXp = 75000,
	baseHAM = 120000,
	baseHAMmax = 155000,
	armor = 3,
	resists = {65, 65, 65, 60, 65, 60, 55, 50, 35},
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	lootGroups = {}
}

local function newWarAlly(baseTemplate)
	local stats = {}
	for key, value in pairs(warAllyStats) do
		stats[key] = value
	end
	return baseTemplate:new(stats)
end

war_black_sun_assassin = newWarAlly(black_sun_assassin)
war_black_sun_guard = newWarAlly(black_sun_guard)
war_black_sun_henchman = newWarAlly(black_sun_henchman)
war_black_sun_thug = newWarAlly(black_sun_thug)

war_death_watch_bloodguard = newWarAlly(death_watch_bloodguard)
war_death_watch_wraith = newWarAlly(death_watch_wraith)
war_death_watch_ghost = newWarAlly(death_watch_ghost)
war_death_watch_battle_droid = newWarAlly(death_watch_s_battle_droid)

-- Hutt-allied battle droids use the established client-native battle-droid
-- appearance and remain slightly below the expeditionary leader in strength.
elite_hutt_expeditionary_battle_droid = imperial_battle_droid:new {
	customName = "an Elite Hutt Expeditionary Battle Droid",
	socialGroup = "hutt",
	faction = "hutt",
	level = 190,
	chanceHit = 4.5,
	damageMin = 1500 * 8,
	damageMax = 2050 * 8,
	baseXp = 120000,
	baseHAM = 180000,
	baseHAMmax = 225000,
	armor = 3,
	resists = {75, 75, 80, 65, 75, 70, 65, 60, 45},
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	lootGroups = {
		{
			groups = {
				{group = "rare_lewt_box_01", chance = 1000000},
				{group = "rarelootsystem", chance = 1000000},
				{group = "legendary_comp_group", chance = 1500000},
				{group = "armor_attachments", chance = 1500000},
				{group = "clothing_attachments", chance = 1500000},
				{group = "weapons_all", chance = 1500000},
				{group = "hutt_exp_common", chance = 2000000}
			}
		}
	},
	weapons = {"battle_droid_weapons"},
	attacks = merge(pistoleermaster, carbineermaster, marksmanmaster)
}

CreatureTemplates:addCreatureTemplate(war_black_sun_assassin, "war_black_sun_assassin")
CreatureTemplates:addCreatureTemplate(war_black_sun_guard, "war_black_sun_guard")
CreatureTemplates:addCreatureTemplate(war_black_sun_henchman, "war_black_sun_henchman")
CreatureTemplates:addCreatureTemplate(war_black_sun_thug, "war_black_sun_thug")
CreatureTemplates:addCreatureTemplate(war_death_watch_bloodguard, "war_death_watch_bloodguard")
CreatureTemplates:addCreatureTemplate(war_death_watch_wraith, "war_death_watch_wraith")
CreatureTemplates:addCreatureTemplate(war_death_watch_ghost, "war_death_watch_ghost")
CreatureTemplates:addCreatureTemplate(war_death_watch_battle_droid, "war_death_watch_battle_droid")
CreatureTemplates:addCreatureTemplate(elite_hutt_expeditionary_battle_droid, "elite_hutt_expeditionary_battle_droid")
