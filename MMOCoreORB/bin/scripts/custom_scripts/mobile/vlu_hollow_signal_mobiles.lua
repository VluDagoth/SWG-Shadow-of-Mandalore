-- Independent event templates: no changes to normal creatures, loot or FRS lists.
local host = Creature:new {
	customName = "Hollow Signal Festival Steward", socialGroup = "townsperson", faction = "",
	level = 1, chanceHit = 0, damageMin = 0, damageMax = 0, baseXp = 0,
	baseHAM = 1000, baseHAMmax = 1000, armor = 0, resists = {0,0,0,0,0,0,0,0,0},
	pvpBitmask = NONE, creatureBitmask = NONE, optionsBitmask = AIENABLED + CONVERSABLE,
	templates = {"object/mobile/dressed_commoner_fat_human_male_01.iff"}, lootGroups = {}, weapons = {}, attacks = {},
	conversationTemplate = "vluHollowSignalConvoTemplate"
}
CreatureTemplates:addCreatureTemplate(host, "vlu_hollow_steward")
local models = {
	{"dune", "Dune Herald", "object/mobile/tusken_raider.iff", "tusken_weapons", merge(marksmanmaster,brawlermaster,fencermaster,riflemanmaster)},
	{"web", "Web Matron", "object/mobile/dressed_dathomir_spider_nightsister_web_dancer.iff", "mixed_force_weapons", merge(brawlermaster,pikemanmaster,forcewielder,swordsmanmaster)},
	{"grove", "Grove Colossus", "object/mobile/gorax.iff"},
	{"signal", "Signal Keeper", "object/mobile/dressed_dark_jedi_human_male_01.iff", "dark_jedi_weapons_gen3", merge(lightsabermaster,forcepowermaster)}
}
local bossIds = {"vlu_hollow_dune_herald", "vlu_hollow_web_matron", "vlu_hollow_grove_colossus", "vlu_hollow_signal_keeper"}
for i, row in ipairs(models) do
	for _, boss in ipairs({false, true}) do
		local creature = Creature:new {
			customName = boss and ("Hollow Signal - " .. row[2]) or "Hollow Signal - Echo Guardian",
			socialGroup = "", faction = "", level = boss and (250 + i * 25) or 180,
			chanceHit = boss and 15 or 5, damageMin = boss and 5000 or 1200,
			damageMax = boss and 8500 or 2200, baseXp = boss and 15000 or 1000,
			baseHAM = boss and (600000 + i * 150000) or 60000,
			baseHAMmax = boss and (600000 + i * 150000) or 60000,
			armor = boss and 2 or 1, resists = {60,60,40,40,40,40,40,30,-1},
			meatType = "", meatAmount = 0, hideType = "", hideAmount = 0,
			boneType = "", boneAmount = 0, milk = 0, tamingChance = 0, ferocity = 0,
			pvpBitmask = ATTACKABLE + ENEMY, creatureBitmask = KILLER,
			optionsBitmask = AIENABLED, templates = {row[3]}, lootGroups = {},
			scale = (i == 3 and not boss) and 0.45 or 1.0,
			weapons = row[4] and {row[4]} or {}, conversationTemplate = "",
			attacks = row[5] or {{"creatureareaattack", ""}, {"creatureareaknockdown", ""}}
		}
		CreatureTemplates:addCreatureTemplate(creature, boss and bossIds[i] or ("vlu_hollow_" .. row[1] .. "_guard"))
	end
end
