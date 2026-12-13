-- Reuse the proven Pre-CU T-21 server schematic structure (including its
-- resource-weight tables) while retaining the DC-15 client schematic CRC.
object_draft_schematic_weapon_rifle_dc15 = object_draft_schematic_weapon_shared_rifle_t21:new {

   clientTemplateFileName = "object/draft_schematic/weapon/shared_rifle_dc15.iff",

   templateType = DRAFTSCHEMATIC,

   customObjectName = "DC-15 Rifle",

   craftingToolTab = 1, -- (See DraftSchematicObjectTemplate.h)
   complexity = 30,
   size = 4, 
   factoryCrateType = "object/factory/factory_crate_weapon.iff",

   xpType = "crafting_weapons_general", 
   xp = 650, 

   assemblySkill = "weapon_assembly", 
   experimentingSkill = "weapon_experimentation", 
   customizationSkill = "weapon_customization", 

   customizationOptions = {},
   customizationStringNames = {},
   customizationDefaults = {},

   ingredientTemplateNames = {"craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n", "craft_weapon_ingredients_n"},
   ingredientTitleNames = {"frame_assembly", "receiver_assembly", "grip_assembly", "powerhandler_advanced", "barrel_rifle_blaster_advanced", "scope_advanced", "stock_advanced"},
   ingredientSlotType = {0, 0, 0, 1, 1, 3, 3},
   resourceTypes = {"steel_ditanium", "iron_polonium", "metal", "object/tangible/component/weapon/shared_blaster_power_handler_advanced.iff", "object/tangible/component/weapon/shared_blaster_rifle_barrel_advanced.iff", "object/tangible/component/weapon/shared_scope_weapon_advanced.iff", "object/tangible/component/weapon/shared_stock_advanced.iff"},
   resourceQuantities = {150, 85, 20, 10, 1, 1, 1},
   contribution = {100, 100, 100, 100, 100, 100, 100},
   ingredientAppearance = {"", "", "", "", "muzzle", "scope", "stock"},


   targetTemplate = "object/weapon/ranged/rifle/ep3/rifle_dc15.iff",

   additionalTemplates = {
             }

}
ObjectTemplates:addTemplate(object_draft_schematic_weapon_rifle_dc15, "object/draft_schematic/weapon/rifle_dc15.iff")
