local deathWatchMandalorianPieces = {
	{"helmet", "Helmet", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_helmet.iff"},
	{"chest_plate", "Chest Plate", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_chest_plate.iff"},
	{"leggings", "Leggings", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_leggings.iff"},
	{"shoes", "Boots", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_shoes.iff"},
	{"gloves", "Gloves", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_gloves.iff"},
	{"belt", "Belt", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_belt.iff"},
	{"bicep_l", "Left Bicep", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_bicep_l.iff"},
	{"bicep_r", "Right Bicep", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_bicep_r.iff"},
	{"bracer_l", "Left Bracer", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_bracer_l.iff"},
	{"bracer_r", "Right Bracer", "object/tangible/wearables/armor/mandalorian/armor_mandalorian_bracer_r.iff"},
}

for i = 1, #deathWatchMandalorianPieces do
	local piece = deathWatchMandalorianPieces[i]
	local templateName = "death_watch_looted_mandalorian_" .. piece[1]
	local itemTemplate = {
		minimumLevel = 0,
		maximumLevel = -1,
		customObjectName = "Death Watch Mandalorian " .. piece[2],
		directObjectTemplate = piece[3],
		craftingValues = {
			{"armor_rating", 3, 3, 0},
			-- Roll every resistance explicitly. The base Mandalorian object
			-- carries inherited vulnerabilities, which take precedence over
			-- armor_special_type in ArmorObjectImplementation::getTypeValue.
			{"armor_special_type", 0, 0, 0},
			{"armor_effectiveness", 80, 90, 0},
			{"kineticeffectiveness", 80, 90, 0},
			{"energyeffectiveness", 80, 90, 0},
			{"electricaleffectiveness", 80, 90, 0},
			{"stuneffectiveness", 80, 90, 0},
			{"blasteffectiveness", 80, 90, 0},
			{"heateffectiveness", 80, 90, 0},
			{"coldeffectiveness", 80, 90, 0},
			{"acideffectiveness", 80, 90, 0},
			{"restraineffectiveness", 80, 90, 0},
			{"armor_integrity", 100000, 150000, 0},
			{"armor_health_encumbrance", 25, 15, 0},
			{"armor_action_encumbrance", 25, 15, 0},
			{"armor_mind_encumbrance", 25, 15, 0},
		},
		skillMods = {},
		customizationStringNames = {"/private/index_color_1", "/private/index_color_2"},
		customizationValues = {{0, 1, 2, 3, 4, 5, 6, 7, 8, 9}, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9}},
		junkDealerTypeNeeded = JUNKGENERIC,
		junkMinValue = 15000,
		junkMaxValue = 30000,
	}

	-- The Death Watch belt is intentionally a wearable container rather than
	-- armor. Do not apply armor-only crafting values to the container object.
	if piece[1] == "belt" then
		itemTemplate.craftingValues = {}
	end

	addLootItemTemplate(templateName, itemTemplate)
end
