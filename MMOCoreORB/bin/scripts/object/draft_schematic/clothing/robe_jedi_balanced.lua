object_draft_schematic_clothing_robe_jedi_balanced = object_draft_schematic_clothing_shared_robe_jedi_balanced:new {

    templateType = DRAFTSCHEMATIC,

    customObjectName = "Balanced Jedi Robe",

    craftingToolTab = 8, -- Clothing tab
    complexity = 35,
    size = 3,

    xpType = "crafting_clothing_general",
    xp = 250,

    assemblySkill = "clothing_assembly",
    experimentingSkill = "clothing_experimentation",
    customizationSkill = "clothing_customization",

    ingredientTemplateNames = {
        "fiberplast",
        "synthetic_cloth",
        "reinforced_fiber_panels",
        "jedi_components"
    },

    ingredientTitleNames = {
        "base_fiberplast",
        "cloth_layer",
        "reinforcement_panels",
        "jedi_focus_components"
    },

    ingredientSlotType = {
        0,
        0,
        0,
        1
    },

    resourceTypes = {
        "fiberplast",
        "object/tangible/component/clothing/synthetic_cloth.iff",
        "object/tangible/component/clothing/reinforced_fiber_panels.iff",
        "object/tangible/component/jedi/jedi_focus_crystal.iff"
    },

    resourceQuantities = {
        40,
        20,
        10,
        1
    },

    contribution = {
        100,
        100,
        100,
        100
    },

    targetTemplate = "object/tangible/wearables/robe/robe_jedi_balanced.iff"
}

ObjectTemplates:addTemplate(
    object_draft_schematic_clothing_robe_jedi_balanced,
    "object/draft_schematic/clothing/robe_jedi_balanced.iff"
)
