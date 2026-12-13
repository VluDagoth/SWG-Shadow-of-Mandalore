-- Native-validated AT-AT house parents and complete crafting chain.
-- Original AT-AT building art and geometry remain unchanged. Only unavailable
-- deed/draft/loot-schematic UI appearances use compatible stock assets.
object_building_player_shared_atat_house = SharedBuildingObjectTemplate:new {
    clientTemplateFileName = "object/building/player/shared_atat_house.iff"
}
ObjectTemplates:addClientTemplate(object_building_player_shared_atat_house,
    "object/building/player/shared_atat_house.iff")

object_tangible_deed_player_house_deed_shared_atat_house_deed = SharedTangibleObjectTemplate:new {
    clientTemplateFileName = "object/tangible/deed/player_house_deed/shared_tatooine_house_small_deed.iff"
}

object_draft_schematic_structure_shared_atat_house_schem = SharedDraftSchematicObjectTemplate:new {
    clientTemplateFileName = "object/draft_schematic/structure/shared_generic_house_player_small.iff"
}

object_tangible_loot_loot_schematic_shared_atat_house_loot_schem = SharedTangibleObjectTemplate:new {
    clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_technical_console_s01_schematic.iff"
}

includeFile("building/player/atat_house.lua")
includeFile("tangible/deed/player_house_deed/atat_house_deed.lua")
includeFile("draft_schematic/structure/atat_house_schem.lua")
includeFile("tangible/loot/loot_schematic/atat_house_loot_schem.lua")
