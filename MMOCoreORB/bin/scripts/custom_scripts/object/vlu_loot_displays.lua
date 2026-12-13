-- Inert artifact displays; no quest, collection or instrument commands.
-- Vlu-only templates preserve previously owned objects. Stock art replacements.
local rows = {
    {"object/tangible/loot/vlu_display_banner1.iff","object/tangible/furniture/all/shared_bestine_quest_imp_banner.iff","Imperial Celebration Banner"},
    {"object/tangible/loot/vlu_display_banner2.iff","object/tangible/furniture/all/shared_frn_all_banner_rebel.iff","Alliance Celebration Banner"},
    {"object/tangible/loot/vlu_display_banner3.iff","object/tangible/furniture/all/shared_event_flag_game_neut_banner.iff","Neutral Celebration Banner"},
    {"object/tangible/loot/vlu_display_bunting.iff","object/tangible/furniture/decorative/shared_tatooine_tapestry.iff","Life Day Festive Tapestry"},
    {"object/tangible/loot/vlu_display_incense.iff","object/tangible/furniture/decorative/shared_slave_brazier.iff","Life Day Incense Brazier"},
    {"object/tangible/loot/vlu_display_ornament.iff","object/tangible/loot/misc/shared_glass_heirloom_s01.iff","Life Day Glass Ornament"},
    {"object/tangible/loot/vlu_display_paint1.iff","object/tangible/painting/shared_painting_tree.iff","Life Day Celebration Painting"},
    {"object/tangible/loot/vlu_display_presents.iff","object/tangible/container/general/shared_tech_chest.iff","Life Day Gift Chest Display"},
    {"object/tangible/loot/vlu_display_protonchair.iff","object/tangible/furniture/all/shared_frn_all_chair_recliner_s1.iff","Life Day Reclining Chair"},
    {"object/tangible/loot/vlu_display_tree1.iff","object/tangible/furniture/all/shared_frn_all_tree_potted_s1.iff","Life Day Ceremonial Tree"},
    {"object/tangible/loot/vlu_display_tree2.iff","object/tangible/furniture/all/shared_frn_all_tree_potted_s2.iff","Life Day Celebration Tree"},
    {"object/tangible/loot/vlu_display_wreath.iff","object/tangible/furniture/decorative/shared_hanging_planter.iff","Life Day Hanging Greenery"},
    {"object/tangible/loot/vlu_display_decorative_fish_tank.iff","object/tangible/furniture/decorative/shared_bubble_tank.iff","Aquarium Display Tank"},
    {"object/tangible/loot/vlu_display_decorative_indoor_fountain_01.iff","object/tangible/furniture/city/shared_fountain_generic.iff","Decorative Stone Fountain"},
    {"object/tangible/loot/vlu_display_decorative_indoor_fountain_02.iff","object/tangible/furniture/city/shared_fountain_circle.iff","Decorative Circular Fountain"},
    {"object/tangible/loot/vlu_display_decorative_jedi_library_bookshelf.iff","object/tangible/furniture/elegant/shared_bookcase_s01.iff","Jedi Library Bookcase"},
    {"object/tangible/loot/vlu_display_decorative_statuette_princess_leia.iff","object/tangible/loot/collectible/collectible_rewards/shared_collectible_sculpture_s01.iff","Royal Commemorative Sculpture"},
    {"object/tangible/loot/vlu_display_decorative_statuette_darth_vader.iff","object/tangible/loot/collectible/collectible_rewards/shared_collectible_sculpture_s01.iff","Imperial Commemorative Sculpture"},
}
for _, row in ipairs(rows) do
    assert(ObjectTemplates[crcString(row[1])] == nil, "Artifact template already loaded")
    ObjectTemplates:addTemplate(SharedTangibleObjectTemplate:new {
        clientTemplateFileName=row[2], customName=row[3], gameObjectType=8211,
        objectMenuComponent="TangibleObjectMenuComponent", maxCondition=1000,
        useCount=0, optionsBitmask=256, pvpStatusBitmask=0,
    }, row[1])
end
