-- Mission-only elite Hutt Expeditionary Force variants. The ordinary Yavin IV
-- expedition templates remain unchanged.

local eliteHuttLoot = {
	{
		groups = {
			{group = "rare_lewt_box_01", chance = 1500000},
			{group = "rarelootsystem", chance = 1500000},
			{group = "legendary_comp_group", chance = 1000000},
			{group = "armor_attachments", chance = 1500000},
			{group = "clothing_attachments", chance = 1500000},
			{group = "weapons_all", chance = 1000000},
			{group = "hutt_exp_common", chance = 2000000}
		}
	}
}

elite_hutt_expeditionary_member = hutt_expeditonary_force_member:new {
	level = 180,
	chanceHit = 4.0,
	damageMin = 1400 * 8,
	damageMax = 1900 * 8,
	baseXp = 100000,
	baseHAM = 160000,
	baseHAMmax = 200000,
	armor = 3,
	resists = {70, 70, 65, 60, 70, 65, 60, 55, 40},
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	lootGroups = eliteHuttLoot,
	weapons = {"pirate_weapons_heavy"},
	attacks = merge(brawlermaster, marksmanmaster)
}

elite_hutt_expeditionary_surveyor = hutt_expeditionary_force_surveyor:new {
	level = 180,
	chanceHit = 4.2,
	damageMin = 1350 * 8,
	damageMax = 1850 * 8,
	baseXp = 100000,
	baseHAM = 145000,
	baseHAMmax = 185000,
	armor = 3,
	resists = {65, 65, 65, 75, 65, 60, 60, 55, 40},
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	lootGroups = eliteHuttLoot,
	weapons = {"pirate_weapons_heavy"},
	attacks = merge(brawlermaster, marksmanmaster)
}

elite_hutt_expeditionary_leader = hutt_expeditonary_force_leader:new {
	level = 220,
	chanceHit = 5.0,
	damageMin = 1800 * 8,
	damageMax = 2400 * 8,
	baseXp = 175000,
	baseHAM = 250000,
	baseHAMmax = 320000,
	armor = 3,
	resists = {80, 80, 75, 75, 80, 75, 70, 65, 50},
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	lootGroups = {eliteHuttLoot[1], eliteHuttLoot[1]},
	weapons = {"pirate_weapons_heavy"},
	attacks = merge(brawlermaster, marksmanmaster)
}

CreatureTemplates:addCreatureTemplate(elite_hutt_expeditionary_member, "elite_hutt_expeditionary_member")
CreatureTemplates:addCreatureTemplate(elite_hutt_expeditionary_surveyor, "elite_hutt_expeditionary_surveyor")
CreatureTemplates:addCreatureTemplate(elite_hutt_expeditionary_leader, "elite_hutt_expeditionary_leader")
