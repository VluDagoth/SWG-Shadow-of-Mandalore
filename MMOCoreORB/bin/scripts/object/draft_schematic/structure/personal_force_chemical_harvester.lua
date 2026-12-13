object_draft_schematic_structure_personal_force_chemical_harvester = object_draft_schematic_structure_shared_personal_force_chemical_harvester:new {
	templateType = DRAFTSCHEMATIC,
	customObjectName = "Deed for: Force Resonance Chemical Harvester",

	craftingToolTab = 1024,
	complexity = 35,
	size = 10,
	factoryCrateSize = 1,
	factoryCrateType = "object/factory/factory_crate_installation.iff",

	xpType = "crafting_structure_general",
	xp = 5000,

	assemblySkill = "structure_assembly",
	experimentingSkill = "structure_experimentation",
	customizationSkill = "structure_customization",

	customizationOptions = {},
	customizationStringNames = {},
	customizationDefaults = {},

	ingredientTemplateNames = {
		"craft_structure_ingredients_n", "craft_structure_ingredients_n",
		"craft_structure_ingredients_n", "force_resonance_harvesters",
		"force_resonance_harvesters", "craft_structure_ingredients_n",
		"craft_structure_ingredients_n"
	},
	ingredientTitleNames = {
		"load_bearing_frame", "body_shell_and_casing", "structure_foundation",
		"collection_mechanism", "resource_storage", "power_supply_unit",
		"force_resonance_quintessence_of_the_force"
	},
	ingredientSlotType = {0, 0, 0, 0, 0, 1, 1},
	resourceTypes = {
		"steel_duralloy",
		"copper_desh",
		"ore_carbonate_chromite",
		"petrochem_inert_polymer",
		"petrochem_inert_lubricating_oil",
		"object/tangible/component/weapon/shared_blaster_power_handler_enhancement_max_damage.iff",
		"object/tangible/component/weapon/lightsaber/shared_lightsaber_module_force_crystal.iff"
	},
	resourceQuantities = {110, 60, 50, 15, 15, 1, 1},
	contribution = {100, 100, 100, 100, 100, 100, 100},

	targetTemplate = "object/tangible/deed/harvester_deed/personal_force_chemical_harvester_deed.iff",
	additionalTemplates = {}
}

ObjectTemplates:addTemplate(object_draft_schematic_structure_personal_force_chemical_harvester,
	"object/draft_schematic/structure/personal_force_chemical_harvester.iff")
