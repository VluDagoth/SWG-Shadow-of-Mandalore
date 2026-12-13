-- VLU's Vanguard - custom gift rifle, added 2026-08-17
-- New model, new client template, top-tier "dev weapon" stats. No cert requirement
-- so it can be equipped and used immediately.

object_weapon_ranged_rifle_vlus_vanguard = object_weapon_ranged_rifle_shared_vlus_vanguard:new {

	playerRaces = { "object/creature/player/bothan_male.iff",
				"object/creature/player/bothan_female.iff",
				"object/creature/player/human_male.iff",
				"object/creature/player/human_female.iff",
				"object/creature/player/ithorian_male.iff",
				"object/creature/player/ithorian_female.iff",
				"object/creature/player/moncal_male.iff",
				"object/creature/player/moncal_female.iff",
				"object/creature/player/rodian_male.iff",
				"object/creature/player/rodian_female.iff",
				"object/creature/player/sullustan_male.iff",
				"object/creature/player/sullustan_female.iff",
				"object/creature/player/trandoshan_male.iff",
				"object/creature/player/trandoshan_female.iff",
				"object/creature/player/twilek_male.iff",
				"object/creature/player/twilek_female.iff",
				"object/creature/player/wookiee_male.iff",
				"object/creature/player/wookiee_female.iff",
				"object/creature/player/zabrak_male.iff",
				"object/creature/player/zabrak_female.iff" },

	attackType = RANGEDATTACK,
	damageType = ENERGY,
	armorPiercing = HEAVY,
	xpType = "combat_rangedspecialize_rifle",

	-- no certification required - usable immediately
	certificationsRequired = { },
	creatureAccuracyModifiers = { "rifle_accuracy" },
	creatureAimModifiers = { "rifle_aim", "aim" },
	defenderDefenseModifiers = { "ranged_defense" },
	defenderSecondaryDefenseModifiers = { "block" },
	speedModifiers = { "rifle_speed" },
	damageModifiers = { },

	healthAttackCost = 12,
	actionAttackCost = 20,
	mindAttackCost = 25,
	forceCost = 0,

	pointBlankRange = 0,
	pointBlankAccuracy = 50,

	idealRange = 64,
	idealAccuracy = 75,

	maxRange = 96,
	maxRangeAccuracy = 25,

	minDamage = 2000,
	maxDamage = 3000,

	attackSpeed = 1.2,

	woundsRatio = 5,

	numberExperimentalProperties = {1, 1, 2, 2, 2, 2, 2, 2, 1, 1, 1, 2, 2, 2, 2},
	experimentalProperties = {"XX", "XX", "CD", "OQ", "CD", "OQ", "CD", "OQ", "CD", "OQ", "CD", "OQ", "CD", "OQ", "XX", "XX", "XX", "CD", "OQ", "CD", "OQ", "CD", "OQ", "CD", "OQ"},
	experimentalWeights = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
	experimentalGroupTitles = {"null", "null", "expDamage", "expDamage", "expDamage", "expDamage", "expEffeciency", "exp_durability", "null", "null", "null", "expRange", "expEffeciency", "expEffeciency", "expEffeciency"},
	experimentalSubGroupTitles = {"null", "null", "mindamage", "maxdamage", "attackspeed", "woundchance", "roundsused", "hitpoints", "zerorangemod", "maxrangemod", "midrange", "midrangemod", "attackhealthcost", "attackactioncost", "attackmindcost"},
	experimentalMin = {0, 0, 2000, 3000, 1.2, 0, 100, 5000, 50, 25, 64, 0, 12, 20, 25},
	experimentalMax = {0, 0, 2000, 3000, 1.2, 0, 100, 5000, 50, 25, 64, 0, 12, 20, 25},
	experimentalPrecision = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	experimentalCombineType = {0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
}

ObjectTemplates:addTemplate(object_weapon_ranged_rifle_vlus_vanguard, "object/weapon/ranged/rifle/vlus_vanguard.iff")
