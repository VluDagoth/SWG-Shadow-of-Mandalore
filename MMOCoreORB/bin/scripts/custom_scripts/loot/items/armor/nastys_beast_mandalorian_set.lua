local nastysBeastMandalorianPieces = {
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

for i = 1, #nastysBeastMandalorianPieces do
	local piece = nastysBeastMandalorianPieces[i]
	local templateName = "nastys_beast_mandalorian_" .. piece[1]
	local itemTemplate = {
		minimumLevel = 0,
		maximumLevel = 0,
		customObjectName = "Nasty's Beast Mandalorian " .. piece[2],
		directObjectTemplate = piece[3],
		craftingValues = {
			{"armor_rating",3,3,0},
			{"armor_special_type",0,0,0},
			{"armor_effectiveness",100,100,0},
			{"armor_integrity",1000000,1000000,0},
			{"armor_health_encumbrance",0,0,0},
			{"armor_action_encumbrance",0,0,0},
			{"armor_mind_encumbrance",0,0,0},
		},
		customizationStringNames = {"/private/index_color_1", "/private/index_color_2"},
		customizationValues = {{95}, {95}},
		junkDealerTypeNeeded = JUNKGENERIC,
		junkMinValue = 1,
		junkMaxValue = 1,
	}

	addLootItemTemplate(templateName, itemTemplate)
end
