object_draft_schematic_bio_engineer_creature_creature_krayt_dragon = object_draft_schematic_bio_engineer_creature_shared_creature_krayt_dragon:new {
	templateType = DRAFTSCHEMATIC,
	factoryCrateSize = 0,
	customObjectName = "Krayt Dragon",
	craftingToolTab = 256,
	complexity = 35,
	size = 1,
	factoryCrateType = "object/factory/factory_crate_clothing.iff",
	xpType = "crafting_bio_engineer_creature",
	xp = 325,
	assemblySkill = "bio_engineer_assembly",
	experimentingSkill = "bio_engineer_experimentation",
	customizationSkill = "bio_engineer_experimentation",
	customizationOptions = {},
	customizationStringNames = {},
	customizationDefaults = {},
	ingredientTemplateNames = {"craft_creature_ingredients_n", "craft_creature_ingredients_n", "craft_creature_ingredients_n"},
	ingredientTitleNames = {"dna_template", "protein_base", "organic_nutrition_materials"},
	ingredientSlotType = {1, 0, 0},
	resourceTypes = {"object/tangible/component/dna/shared_dna_template_generic.iff", "creature_food", "flora_food"},
	resourceQuantities = {1, 90, 80},
	contribution = {100, 100, 100},
	targetTemplate = "object/tangible/deed/pet_deed/krayt_dragon_deed.iff",
	additionalTemplates = {}
}

ObjectTemplates:addTemplate(object_draft_schematic_bio_engineer_creature_creature_krayt_dragon, "object/draft_schematic/bio_engineer/creature/creature_krayt_dragon.iff")
