trainer_gray = trainer_brawler:new {
	objectName = "@mob/creature_names:trainer_gray",
	planetMapCategory = "trainer",
	conversationTemplate = "grayTrainerConvoTemplate",
	templates = {
		"object/mobile/dressed_philosopher.iff",
		"object/mobile/dressed_novice_force_mystic.iff",
	},
}

CreatureTemplates:addCreatureTemplate(trainer_gray, "trainer_gray")
