object_tangible_wearables_armor_scout_trooper_armor_swamp_trooper_chest_plate = object_tangible_wearables_armor_scout_trooper_shared_armor_swamp_trooper_chest_plate:new {
	templateType = ARMOROBJECT,
	faction = "Imperial",
	maxCondition = 30000,
	rating = LIGHT,
	kinetic = 80,
	energy = 80,
	electricity = 80,
	stun = 80,
	blast = 80,
	heat = 80,
	cold = 80,
	acid = 80,
	lightSaber = 80,

	-- Crafting-only properties from object/tangible/wearables/armor/scout_trooper/armor_scout_trooper_chest_plate.iff; static/loot stats remain unchanged.
	numberExperimentalProperties = {1, 1, 1, 1, 2, 2, 2, 2, 2, 1, 1, 2, 1},
	experimentalProperties = {"XX", "XX", "XX", "XX", "OQ", "SR", "OQ", "UT", "MA", "OQ", "MA", "OQ", "XX", "XX", "XX", "XX", "OQ", "SR", "XX"},
	experimentalWeights = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
	experimentalGroupTitles = {"null", "null", "null", "exp_durability", "exp_quality", "exp_resistance", "null", "null", "null", "null", "null", "exp_resistance", "null"},
	experimentalSubGroupTitles = {"null", "null", "sockets", "hit_points", "armor_effectiveness", "armor_integrity", "armor_health_encumbrance", "armor_action_encumbrance", "armor_mind_encumbrance", "armor_rating", "armor_special_type", "armor_special_effectiveness", "armor_special_integrity"},
	experimentalMin = {0, 0, 0, 1000, 1, 30000, 0, 0, 0, 1, 0, 0, 0},
	experimentalMax = {0, 0, 0, 1000, 30, 50000, 0, 0, 0, 1, 0, 0, 0},
	experimentalPrecision = {0, 0, 0, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0},
	experimentalCombineType = {0, 0, 4, 1, 1, 1, 1, 1, 1, 4, 4, 4, 1},

}

ObjectTemplates:addTemplate(object_tangible_wearables_armor_scout_trooper_armor_swamp_trooper_chest_plate, "object/tangible/wearables/armor/scout_trooper/armor_swamp_trooper_chest_plate.iff")
