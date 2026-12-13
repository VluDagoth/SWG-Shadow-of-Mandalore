object_tangible_wearables_robe_shared_robe_jedi_crafting = SharedTangibleObjectTemplate:new {
    clientTemplateFileName = "object/tangible/wearables/robe/shared_robe_jedi_crafting.iff"
}

ObjectTemplates:addClientTemplate(
    object_tangible_wearables_robe_shared_robe_jedi_crafting,
    "object/tangible/wearables/robe/shared_robe_jedi_crafting.iff"
)
cd ../../draft_schematic/clothing

nano robe_jedi_crafting.lua

object_draft_schematic_clothing_robe_jedi_crafting = object_draft_schematic_clothing_shared_robe_jedi_crafting:new {

    templateType = DRAFTSCHEMATIC,

    customObjectName = "Jedi Crafting Robe (6 Socket)",

    craftingToolTab = 8,
    complexity = 28,
    size = 3,

    xpType = "crafting_clothing_general",
    xp = 300,

    assemblySkill = "clothing_assembly",
    experimentingSkill = "clothing_experimentation",
    customizationSkill = "clothing_customization",

    ingredientTemplateNames = {
        "fiberplast",
        "fine_cloth",
        "reinforced_fiber_panels",
        "jedi_components"
    },

    ingredientTitleNames = {
        "base_fiberplast",
        "fine_cloth_layer",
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
        "object/tangible/component/clothing/fine_cloth.iff",
        "object/tangible/component/clothing/reinforced_fiber_panels.iff",
        "object/tangible/component/jedi/jedi_focus_crystal.iff"
    },

    resourceQuantities = {
        30,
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

    targetTemplate = "object/tangible/wearables/robe/robe_jedi_crafting.iff"
}

ObjectTemplates:addTemplate(
    object_draft_schematic_clothing_robe_jedi_crafting,
    "object/draft_schematic/clothing/robe_jedi_crafting.iff"
)
object_draft_schematic_clothing_shared_robe_jedi_crafting = SharedDraftSchematicObjectTemplate:new {
    clientTemplateFileName = "object/draft_schematic/clothing/shared_robe_jedi_crafting.iff"
}

ObjectTemplates:addClientTemplate(
    object_draft_schematic_clothing_shared_robe_jedi_crafting,
    "object/draft_schematic/clothing/shared_robe_jedi_crafting.iff"
)
