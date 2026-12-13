-- Mission-only Yavin IV targets. Existing Geonosian Lab and wilderness
-- creatures are deliberately left unchanged.

mission_yavin_grueling_acklay = acklay:new {
	customName = "a Primeval Acklay",
	level = 300,
	chanceHit = 8.0,
	damageMin = 2500 * 8,
	damageMax = 4000 * 8,
	baseXp = 300000,
	baseHAM = 750000,
	baseHAMmax = 900000,
	armor = 3,
	resists = {85, 85, 85, 80, 85, 75, 70, 70, 45},
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	lootGroups = {
		{groups = {{group = "acklay", chance = 10000000}}, lootChance = 10000000},
		{groups = {{group = "boss_common", chance = 7500000}, {group = "boss_rare", chance = 2500000}}, lootChance = 5000000}
	},
	attacks = {
		{"posturedownattack", "stateAccuracyBonus=70"},
		{"creatureareacombo", "stateAccuracyBonus=70"},
		{"creatureareaknockdown", "stateAccuracyBonus=60"}
	}
}

mission_yavin_geonosian_warrior = geonosian_death_dealer:new {
	customName = "a Geonosian Warrior",
	level = 190,
	chanceHit = 5.5,
	damageMin = 1200 * 8,
	damageMax = 1900 * 8,
	baseXp = 90000,
	baseHAM = 85000,
	baseHAMmax = 110000,
	armor = 3,
	resists = {68, 68, 68, 58, 68, 63, 58, 58, 35},
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER,
	lootGroups = {
		{
			groups = {
				{group = "geonosian_common", chance = 6000000},
				{group = "geonosian_cubes", chance = 2000000},
				{group = "geonosian_relic", chance = 2000000}
			},
			lootChance = 5000000
		}
	},
	weapons = {"geonosian_weapons"},
	attacks = merge(marksmanmaster, pistoleermaster, riflemanmaster, tkamaster)
}

mission_yavin_geonosian_champion = mission_yavin_geonosian_warrior:new {
	customName = "a Geonosian Warrior Champion",
	level = 225,
	chanceHit = 7.0,
	damageMin = 1750 * 8,
	damageMax = 2600 * 8,
	baseXp = 175000,
	baseHAM = 180000,
	baseHAMmax = 225000,
	armor = 3,
	resists = {78, 78, 78, 68, 78, 73, 68, 68, 45}
}

CreatureTemplates:addCreatureTemplate(mission_yavin_grueling_acklay, "mission_yavin_grueling_acklay")
CreatureTemplates:addCreatureTemplate(mission_yavin_geonosian_warrior, "mission_yavin_geonosian_warrior")
CreatureTemplates:addCreatureTemplate(mission_yavin_geonosian_champion, "mission_yavin_geonosian_champion")
