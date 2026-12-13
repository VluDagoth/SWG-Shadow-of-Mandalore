-- Preserve the recognizable, classic Village Old Man appearance and physical
-- behavior. The world trainer must not inherit the encounter's ATTACKABLE
-- flag: its INVULNERABLE option is not an NPC combat immunity check.
custom_jedi_old_man = old_man:new {
	customName = "The Old Man",
	objectName = "",
	randomNameType = NAME_NONE,
	randomNameTag = false,
	pvpBitmask = NONE,
	optionsBitmask = INVULNERABLE + CONVERSABLE,
	conversationTemplate = "customJediOldManTrainerConvoTemplate",
}

CreatureTemplates:addCreatureTemplate(custom_jedi_old_man, "custom_jedi_old_man")

-- Voss is intentionally neutral in the game-faction sense. His former
-- Imperial service is story context, not an eligibility gate for this trial.
custom_jedi_jarek_voss = imperial_colonel:new {
	customName = "Retired Commander Jarek Voss",
	objectName = "",
	randomNameType = NAME_NONE,
	randomNameTag = false,
	socialGroup = "custom_jedi_voss",
	faction = "",
	level = 110,
	chanceHit = 1.35,
	damageMin = 3000,
	damageMax = 5200,
	baseXp = 0,
	baseHAM = 125000,
	baseHAMmax = 150000,
	armor = 1,
	resists = {45,45,35,35,35,35,35,35,-1},
	lootGroups = {},
	conversationTemplate = "",
	attacks = merge(brawlermaster,carbineermaster),
}

CreatureTemplates:addCreatureTemplate(custom_jedi_jarek_voss, "custom_jedi_jarek_voss")

local function createTrialDroid(templateName, displayName, level, minDamage, maxDamage, ham, armor, resists, attacks)
	local mobile = Creature:new {
		customName = displayName,
		randomNameType = NAME_NONE,
		randomNameTag = false,
		socialGroup = "custom_jedi_trial",
		faction = "",
		level = level,
		chanceHit = 0.75 + (level / 200),
		damageMin = minDamage,
		damageMax = maxDamage,
		baseXp = 0,
		baseHAM = ham,
		baseHAMmax = ham,
		armor = armor,
		resists = resists,
		meatType = "", meatAmount = 0,
		hideType = "", hideAmount = 0,
		boneType = "", boneAmount = 0,
		milk = 0, tamingChance = 0, ferocity = 0,
		pvpBitmask = ATTACKABLE,
		creatureBitmask = KILLER,
		optionsBitmask = AIENABLED,
		diet = HERBIVORE,
		templates = {"object/mobile/battle_droid.iff"},
		lootGroups = {},
		weapons = {"battle_droid_weapons"},
		conversationTemplate = "",
		attacks = attacks,
	}
	CreatureTemplates:addCreatureTemplate(mobile, templateName)
end

createTrialDroid("custom_jedi_trial_droid_1", "Ancient Training Droid", 55, 700, 1200, 18000, 0,
	{20,20,15,15,15,15,15,15,-1}, brawlermaster)
createTrialDroid("custom_jedi_trial_droid_2", "Ancient Combat Droid", 75, 1200, 1900, 30000, 0,
	{30,30,25,25,25,25,25,25,-1}, carbineermaster)
createTrialDroid("custom_jedi_trial_droid_3", "Ancient Elite Droid", 95, 1800, 2800, 50000, 1,
	{40,40,35,35,35,35,35,35,-1}, riflemanmaster)
createTrialDroid("custom_jedi_trial_droid_4", "Ancient Guardian Droid", 115, 2500, 3800, 80000, 1,
	{50,50,45,45,45,45,45,45,-1}, commandomaster)

custom_jedi_personal_mellichae = mellichae:new {
	customName = "Mellichae",
	objectName = "",
	randomNameType = NAME_NONE,
	randomNameTag = false,
	lootGroups = {},
	baseXp = 0,
}

CreatureTemplates:addCreatureTemplate(custom_jedi_personal_mellichae, "custom_jedi_personal_mellichae")
