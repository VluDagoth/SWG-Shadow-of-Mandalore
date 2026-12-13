local sithHunterRisColors = {
	{"/private/index_color_1", 0},
	{"/private/index_color_2", 32}
}

sith_hunter_trooper_outfit = {
	{
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_bicep_l.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_bicep_r.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_boots.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_bracer_l.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_bracer_r.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_chest_plate.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_gloves.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_helmet.iff", customizationVariables = sithHunterRisColors},
		{objectTemplate = "object/tangible/wearables/armor/ris/armor_ris_leggings.iff", customizationVariables = sithHunterRisColors}
	}
}

addOutfitGroup("sith_hunter_trooper_outfit", sith_hunter_trooper_outfit)
