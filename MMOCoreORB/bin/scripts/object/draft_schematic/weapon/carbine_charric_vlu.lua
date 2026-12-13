
object_draft_schematic_weapon_carbine_charric_vlu = object_draft_schematic_weapon_shared_carbine_blaster_cdef:new {

   clientTemplateFileName = "object/draft_schematic/weapon/shared_carbine_charric.iff",

   templateType = DRAFTSCHEMATIC,

   customObjectName = "Charric Carbine",

   craftingToolTab = 1, -- (See DraftSchematicObjectTemplate.h)
   complexity = 1, 
   size = 3, 

   xpType = "crafting_weapons_general", 
   xp = 205, 

   assemblySkill = "weapon_assembly", 
   experimentingSkill = "weapon_experimentation", 
   customizationSkill = "weapon_customization", 

   customizationOptions = {},
   customizationStringNames = {},
   customizationDefaults = {},

   ingredientTemplateNames = {"craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n"},
   ingredientTitleNames = {"frame_assembly", "receiver_assembly", "grip_assembly", "powerhandler", "barrel", "scope", "stock"},
   ingredientSlotType = {0, 0, 0, 1, 1, 3, 3},
   resourceTypes = {"steel_ditanium", "iron_polonium", "metal", "object/tangible/component/weapon/shared_blaster_power_handler_advanced.iff", "object/tangible/component/weapon/shared_blaster_rifle_barrel_advanced.iff", "object/tangible/component/weapon/shared_scope_weapon_advanced.iff", "object/tangible/component/weapon/shared_stock_advanced.iff"},
   resourceQuantities = {65, 25, 12, 7, 1, 1, 1},
   contribution = {100, 100, 100, 100, 100, 100, 100},
   ingredientAppearance = {"", "", "", "", "muzzle", "scope", "stock"},


   targetTemplate = "object/weapon/ranged/carbine/carbine_charric.iff",

   additionalTemplates = {
             }

}
ObjectTemplates:addTemplate(object_draft_schematic_weapon_carbine_charric_vlu, "object/draft_schematic/weapon/carbine_charric_vlu.iff")
