trainer_prospector = trainer_artisan:new {
	objectName = "@mob/creature_names:trainer_prospector",
	conversationTemplate = "prospectorTrainerConvoTemplate",
	planetMapCategory = "trainer"
}

CreatureTemplates:addCreatureTemplate(trainer_prospector, "trainer_prospector")
