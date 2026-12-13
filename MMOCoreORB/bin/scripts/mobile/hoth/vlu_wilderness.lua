-- Hoth-only variants. Existing pets, stock smugglers and other worlds are unchanged.
vlu_hoth_wampa = Creature:new {
	objectName = "", customName = "Hoth Wampa",
	socialGroup = "wampa", faction = "",
	level = 350, chanceHit = 12,
	damageMin = 6000, damageMax = 9000,
	baseXp = 35000, baseHAM = 450000, baseHAMmax = 600000,
	armor = 2, resists = {65,65,65,65,40,80,40,40,20},
	meatType = "meat_carnivore", meatAmount = 120,
	hideType = "hide_wooly", hideAmount = 95,
	boneType = "bone_mammal", boneAmount = 75,
	pvpBitmask = AGGRESSIVE + ATTACKABLE + ENEMY,
	creatureBitmask = PACK + KILLER, optionsBitmask = AIENABLED,
	diet = CARNIVORE, tamingChance = 0,
	templates = {"object/mobile/vlu_hoth_wampa.iff"},
	lootGroups = {}, weapons = {},
	attacks = {{"posturedownattack", ""}, {"creatureareaknockdown", ""}},
}
CreatureTemplates:addCreatureTemplate(vlu_hoth_wampa, "vlu_hoth_wampa")

vlu_hoth_tauntaun = Creature:new {
	objectName = "", customName = "Hoth Tauntaun",
	socialGroup = "tauntaun", faction = "",
	level = 350, chanceHit = 12,
	damageMin = 3500, damageMax = 5500,
	baseXp = 35000, baseHAM = 250000, baseHAMmax = 350000,
	armor = 1, resists = {50,50,50,50,25,75,25,25,0},
	meatType = "meat_herbivore", meatAmount = 85,
	hideType = "hide_wooly", hideAmount = 65,
	boneType = "bone_mammal", boneAmount = 50,
	pvpBitmask = ATTACKABLE, creatureBitmask = HERD,
	optionsBitmask = AIENABLED, diet = HERBIVORE, tamingChance = 0,
	templates = {"object/mobile/tauntaun_hue.iff"},
	lootGroups = {}, weapons = {}, attacks = {{"stunattack", ""}},
}
CreatureTemplates:addCreatureTemplate(vlu_hoth_tauntaun, "vlu_hoth_tauntaun")

vlu_hoth_smuggler = smuggler:new {
	objectName = "", customName = "Hoth Smuggler",
	randomNameTag = false,
	level = 350, chanceHit = 12,
	damageMin = 4500, damageMax = 7000,
	baseXp = 35000, baseHAM = 300000, baseHAMmax = 400000,
	armor = 2, resists = {65,65,65,65,45,75,45,45,20},
}
CreatureTemplates:addCreatureTemplate(vlu_hoth_smuggler, "vlu_hoth_smuggler")
