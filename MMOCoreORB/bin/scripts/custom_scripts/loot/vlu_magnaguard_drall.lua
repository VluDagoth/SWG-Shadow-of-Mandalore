-- Dedicated Drall mobile rolls. Existing cave-container groups are unchanged.
-- Stable internal loot item IDs retain compatibility with registered templates.
addLootGroupTemplate("vlu_magnaguard_schematic", {
	description = "", minimumLevel = 0, maximumLevel = 0,
	lootItems = {
		{itemTemplate = "vlu_tarkin_lance_magnaguard_schematic", weight = 10000000},
	}
})

-- Nine original non-schematic outcomes, normalized after removing the staff
-- schematic. Mobile callers use 90% of the old rare-roll chance to preserve
-- the original individual drop probabilities to integer-roll precision.
addLootGroupTemplate("vlu_drall_other_rare", {
	description = "", minimumLevel = 0, maximumLevel = 0,
	lootItems = {
		{itemTemplate = "vlu_tarkin_pistol_tchotchee_schematic", weight = 1111111},
		{itemTemplate = "vlu_tarkin_muzzle_pistol_tchotchee", weight = 1111111},
		{itemTemplate = "vlu_tarkin_carbine_hair_trigger_schematic", weight = 1111111},
		{itemTemplate = "vlu_tarkin_barrel_carbine_hair_trigger", weight = 1111111},
		{itemTemplate = "vlu_tarkin_rifle_ld1_schematic", weight = 1111111},
		{itemTemplate = "vlu_tarkin_coil_rifle_ld1", weight = 1111111},
		{itemTemplate = "vlu_tarkin_unarmed_blasterfist_schematic", weight = 1111111},
		{itemTemplate = "vlu_tarkin_blast_controller", weight = 1111111},
		{itemTemplate = "vlu_tarkin_magnaguard_capacitor", weight = 1111112},
	}
})
