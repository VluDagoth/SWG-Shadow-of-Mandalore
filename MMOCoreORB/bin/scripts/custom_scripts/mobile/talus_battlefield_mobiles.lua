-- Battle-specific templates keep the Talus POI challenging without altering
-- faction troops used elsewhere in the galaxy.

local battlefieldCommonLoot = {
	{
		groups = {
			{group = "junk", chance = 4200000},
			{group = "weapons_all", chance = 1500000},
			{group = "armor_all", chance = 1500000},
			{group = "clothing_attachments", chance = 350000},
			{group = "armor_attachments", chance = 350000},
			{group = "vlu_talus_battlefield_supplies", chance = 2100000}
		}
	}
}

local battlefieldCommanderLoot = {
	{
		groups = {
			{group = "vlu_talus_battlefield_supplies", chance = 5500000},
			{group = "vlu_talus_battlefield_relics", chance = 1500000},
			{group = "weapons_all", chance = 1000000},
			{group = "armor_all", chance = 1000000},
			{group = "clothing_attachments", chance = 500000},
			{group = "armor_attachments", chance = 500000}
		}
	}
}

vlu_talus_imperial_vanguard = fbase_stormtrooper_extreme:new {
	customName = "Imperial Talus Vanguard",
	level = 220,
	chanceHit = 8.5,
	damageMin = 8200,
	damageMax = 13400,
	baseXp = 24000,
	baseHAM = 150000,
	baseHAMmax = 190000,
	armor = 2,
	resists = {75,75,75,75,75,75,75,60,60},
	lootGroups = battlefieldCommonLoot
}
CreatureTemplates:addCreatureTemplate(vlu_talus_imperial_vanguard, "vlu_talus_imperial_vanguard")

vlu_talus_imperial_shock_trooper = fbase_elite_dark_trooper_extreme:new {
	customName = "Imperial Talus Shock Trooper",
	level = 260,
	chanceHit = 10,
	damageMin = 10500,
	damageMax = 16800,
	baseXp = 30000,
	baseHAM = 210000,
	baseHAMmax = 260000,
	armor = 2,
	resists = {85,85,85,85,85,85,85,70,70},
	lootGroups = battlefieldCommonLoot
}
CreatureTemplates:addCreatureTemplate(vlu_talus_imperial_shock_trooper, "vlu_talus_imperial_shock_trooper")

vlu_talus_imperial_commander = fbase_imperial_army_captain_extreme:new {
	customName = "Imperial Talus Field Commander",
	level = 300,
	chanceHit = 12,
	damageMin = 13200,
	damageMax = 20500,
	baseXp = 40000,
	baseHAM = 340000,
	baseHAMmax = 420000,
	armor = 2,
	resists = {90,90,90,90,90,90,90,80,80},
	lootGroups = battlefieldCommanderLoot,
	conversationTemplate = ""
}
CreatureTemplates:addCreatureTemplate(vlu_talus_imperial_commander, "vlu_talus_imperial_commander")

vlu_talus_rebel_vanguard = fbase_rebel_soldier_extreme:new {
	customName = "Rebel Talus Vanguard",
	level = 220,
	chanceHit = 8.5,
	damageMin = 8200,
	damageMax = 13400,
	baseXp = 24000,
	baseHAM = 150000,
	baseHAMmax = 190000,
	armor = 2,
	resists = {75,75,75,75,75,75,75,60,60},
	lootGroups = battlefieldCommonLoot
}
CreatureTemplates:addCreatureTemplate(vlu_talus_rebel_vanguard, "vlu_talus_rebel_vanguard")

vlu_talus_rebel_commando = fbase_rebel_commando_extreme:new {
	customName = "Rebel Talus Strike Commando",
	level = 260,
	chanceHit = 10,
	damageMin = 10500,
	damageMax = 16800,
	baseXp = 30000,
	baseHAM = 210000,
	baseHAMmax = 260000,
	armor = 2,
	resists = {85,85,85,85,85,85,85,70,70},
	lootGroups = battlefieldCommonLoot
}
CreatureTemplates:addCreatureTemplate(vlu_talus_rebel_commando, "vlu_talus_rebel_commando")

vlu_talus_rebel_commander = fbase_rebel_army_captain_extreme:new {
	customName = "Rebel Talus Field Commander",
	level = 300,
	chanceHit = 12,
	damageMin = 13200,
	damageMax = 20500,
	baseXp = 40000,
	baseHAM = 340000,
	baseHAMmax = 420000,
	armor = 2,
	resists = {90,90,90,90,90,90,90,80,80},
	lootGroups = battlefieldCommanderLoot,
	conversationTemplate = ""
}
CreatureTemplates:addCreatureTemplate(vlu_talus_rebel_commander, "vlu_talus_rebel_commander")
