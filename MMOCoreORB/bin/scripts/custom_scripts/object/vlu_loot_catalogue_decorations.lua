-- Owner-approved Vlu decorative replacements, not usable holocrons or quest tokens.
-- Generated from reviewed decoration-replacements.json; stable server IDs retained.
-- Ancient holocrons also serve as recipe ingredients. Their distinct client IDs
-- require the paired Vlu holocron archive and scoped saved-item identity refresh.
local entries = {
    {"object/tangible/furniture/all/frn_all_holocron_cube.iff","object/tangible/vlu_holocron/shared_ancient_jedaii_cube.iff","Ancient Jedaii Holocron Cube"},
    {"object/tangible/furniture/all/frn_all_holocron_dode.iff","object/tangible/vlu_holocron/shared_ancient_jedaii_dode.iff","Ancient Jedaii Holocron Relic"},
    {"object/tangible/furniture/all/frn_all_holocron_triangle.iff","object/tangible/vlu_holocron/shared_ancient_jedaii_triangle.iff","Ancient Jedaii Holocron Pyramid"},
    {"object/tangible/furniture/lifeday/lifeday_painting_s01.iff","object/tangible/painting/shared_painting_tree.iff","Life Day: The Gathering Tree"},
    {"object/tangible/furniture/lifeday/lifeday_painting_s02.iff","object/tangible/painting/shared_painting_trees_s01.iff","Life Day: Forest Sanctuary"},
    {"object/tangible/furniture/lifeday/lifeday_painting_s03.iff","object/tangible/painting/shared_painting_endor_style_01.iff","Life Day: Endor Memories"},
    {"object/tangible/furniture/lifeday/lifeday_painting_s04.iff","object/tangible/painting/shared_painting_valley_view.iff","Life Day: Peaceful Valley"},
    {"object/tangible/furniture/lifeday/lifeday_painting_s05.iff","object/tangible/painting/shared_painting_waterfall.iff","Life Day: Falling Waters"},
    {"object/tangible/furniture/lifeday/lifeday_painting_2010_s01.iff","object/tangible/painting/shared_painting_bestine_golden_flower_01.iff","Life Day: Golden Bloom"},
    {"object/tangible/furniture/lifeday/lifeday_painting_2010_s02.iff","object/tangible/painting/shared_painting_bestine_blumbush.iff","Life Day: Blumbush"},
    {"object/tangible/furniture/lifeday/lifeday_painting_2010_s03.iff","object/tangible/painting/shared_painting_bestine_rainbow_berry_bush.iff","Life Day: Rainbow Berries"},
    {"object/tangible/furniture/lifeday/lifeday_painting_2010_s04.iff","object/tangible/painting/shared_painting_nebula_flower.iff","Life Day: Nebula Flower"},
    {"object/tangible/tcg/series1/decorative_painting_alliance_propaganda.iff","object/tangible/painting/shared_painting_freedom.iff","Alliance Propaganda Painting"},
    {"object/tangible/tcg/series1/decorative_painting_darth_vader.iff","object/tangible/painting/shared_painting_vader_victory.iff","Darth Vader Painting"},
    {"object/tangible/tcg/series1/decorative_painting_imperial_propaganda.iff","object/tangible/painting/shared_painting_victorious_reign.iff","Imperial Propaganda Painting"},
    {"object/tangible/tcg/series1/decorative_painting_jedi_crest.iff","object/tangible/painting/shared_frn_all_painting_jedi_knight_01.iff","Jedi Knight Commemorative Painting"},
    {"object/tangible/tcg/series1/decorative_painting_trooper.iff","object/tangible/painting/shared_painting_bw_stormtrooper.iff","Stormtrooper Painting"},
    {"object/tangible/tcg/series1/decorative_indoor_garden_01.iff","object/tangible/furniture/all/shared_frn_all_plant_potted_lg_s1.iff","Indoor Garden: Broadleaf"},
    {"object/tangible/tcg/series1/decorative_indoor_garden_02.iff","object/tangible/furniture/all/shared_frn_all_plant_potted_lg_s2.iff","Indoor Garden: Verdant"},
    {"object/tangible/furniture/lifeday/lifeday_mini_tree.iff","object/tangible/furniture/all/shared_frn_all_tree_potted_s1.iff","Life Day Potted Tree"},
    {"object/tangible/collection/col_nym_weed_01.iff","object/tangible/furniture/all/shared_frn_all_potted_plants_sml_s01.iff","Nym's Botanical Specimen 1"},
    {"object/tangible/collection/col_nym_weed_02.iff","object/tangible/furniture/all/shared_frn_all_potted_plants_sml_s02.iff","Nym's Botanical Specimen 2"},
    {"object/tangible/collection/col_nym_weed_03.iff","object/tangible/furniture/all/shared_frn_all_potted_plants_sml_s03.iff","Nym's Botanical Specimen 3"},
    {"object/tangible/collection/col_nym_weed_04.iff","object/tangible/furniture/all/shared_frn_all_potted_plants_sml_s04.iff","Nym's Botanical Specimen 4"},
    {"object/tangible/collection/col_nym_weed_05.iff","object/tangible/furniture/all/shared_frn_all_potted_plants_sml_s05.iff","Nym's Botanical Specimen 5"},
    {"object/tangible/collection/col_nym_weed_06.iff","object/tangible/furniture/all/shared_frn_all_plant_potted_lg_s1.iff","Nym's Botanical Specimen 6"},
    {"object/tangible/collection/col_nym_weed_07.iff","object/tangible/furniture/all/shared_frn_all_plant_potted_lg_s2.iff","Nym's Botanical Specimen 7"},
    {"object/tangible/collection/col_nym_weed_08.iff","object/tangible/furniture/all/shared_frn_all_plant_potted_lg_s3.iff","Nym's Botanical Specimen 8"},
    {"object/tangible/collection/col_nym_weed_09.iff","object/tangible/furniture/all/shared_frn_all_plant_potted_lg_s4.iff","Nym's Botanical Specimen 9"},
    {"object/tangible/collection/col_nym_weed_10.iff","object/tangible/furniture/all/shared_frn_all_tree_potted_s2.iff","Nym's Botanical Specimen 10"},
}
for _, row in ipairs(entries) do
    assert(ObjectTemplates[crcString(row[1])] == nil, "Catalogue template already loaded: " .. row[1])
    ObjectTemplates:addTemplate(SharedTangibleObjectTemplate:new {
        clientTemplateFileName=row[2], customName=row[3],
        objectMenuComponent="TangibleObjectMenuComponent",
        gameObjectType=8211, maxCondition=1000, useCount=0,
        optionsBitmask=256, pvpStatusBitmask=0,
    }, row[1])
end
