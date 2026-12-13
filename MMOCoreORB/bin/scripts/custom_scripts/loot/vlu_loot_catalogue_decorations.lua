-- Vlu decorative catalogue. Aliases do not receive duplicate loot weight.
local entries = {
    {"ancient_jedaii_holocron_cube",{"ancient_jedaii_holocron_cube"},"object/tangible/furniture/all/frn_all_holocron_cube.iff","Ancient Jedaii Holocron Cube"},
    {"ancient_jedaii_holocron_dode",{"ancient_jedaii_holocron_dode"},"object/tangible/furniture/all/frn_all_holocron_dode.iff","Ancient Jedaii Holocron Relic"},
    {"ancient_jedaii_holocron_triangle",{"ancient_jedaii_holocron_triangle"},"object/tangible/furniture/all/frn_all_holocron_triangle.iff","Ancient Jedaii Holocron Pyramid"},
    {"painting01",{"painting01"},"object/tangible/furniture/lifeday/lifeday_painting_s01.iff","Life Day: The Gathering Tree"},
    {"painting02",{"painting02"},"object/tangible/furniture/lifeday/lifeday_painting_s02.iff","Life Day: Forest Sanctuary"},
    {"painting03",{"painting03"},"object/tangible/furniture/lifeday/lifeday_painting_s03.iff","Life Day: Endor Memories"},
    {"painting04",{"painting04"},"object/tangible/furniture/lifeday/lifeday_painting_s04.iff","Life Day: Peaceful Valley"},
    {"painting05",{"painting05"},"object/tangible/furniture/lifeday/lifeday_painting_s05.iff","Life Day: Falling Waters"},
    {"painting_s01",{"painting_s01"},"object/tangible/furniture/lifeday/lifeday_painting_2010_s01.iff","Life Day: Golden Bloom"},
    {"painting_s02",{"painting_s02"},"object/tangible/furniture/lifeday/lifeday_painting_2010_s02.iff","Life Day: Blumbush"},
    {"painting_s03",{"painting_s03"},"object/tangible/furniture/lifeday/lifeday_painting_2010_s03.iff","Life Day: Rainbow Berries"},
    {"painting_s04",{"painting_s04"},"object/tangible/furniture/lifeday/lifeday_painting_2010_s04.iff","Life Day: Nebula Flower"},
    {"decorative_painting_alliance_propaganda",{"decorative_painting_alliance_propaganda"},"object/tangible/tcg/series1/decorative_painting_alliance_propaganda.iff","Alliance Propaganda Painting"},
    {"decorative_painting_darth_vader",{"decorative_painting_darth_vader"},"object/tangible/tcg/series1/decorative_painting_darth_vader.iff","Darth Vader Painting"},
    {"decorative_painting_imperial_propaganda",{"decorative_painting_imperial_propaganda"},"object/tangible/tcg/series1/decorative_painting_imperial_propaganda.iff","Imperial Propaganda Painting"},
    {"decorative_painting_jedi_crest",{"decorative_painting_jedi_crest"},"object/tangible/tcg/series1/decorative_painting_jedi_crest.iff","Jedi Knight Commemorative Painting"},
    {"decorative_painting_trooper",{"decorative_painting_trooper"},"object/tangible/tcg/series1/decorative_painting_trooper.iff","Stormtrooper Painting"},
    {"decorative_indoor_garden_01",{"decorative_indoor_garden_01","tcg18"},"object/tangible/tcg/series1/decorative_indoor_garden_01.iff","Indoor Garden: Broadleaf"},
    {"decorative_indoor_garden_02",{"decorative_indoor_garden_02","tcg19"},"object/tangible/tcg/series1/decorative_indoor_garden_02.iff","Indoor Garden: Verdant"},
    {"minitree",{"minitree"},"object/tangible/furniture/lifeday/lifeday_mini_tree.iff","Life Day Potted Tree"},
    {"artifactreward45",{"artifactreward45"},"object/tangible/collection/col_nym_weed_01.iff","Nym's Botanical Specimen 1"},
    {"artifactreward46",{"artifactreward46"},"object/tangible/collection/col_nym_weed_02.iff","Nym's Botanical Specimen 2"},
    {"artifactreward47",{"artifactreward47"},"object/tangible/collection/col_nym_weed_03.iff","Nym's Botanical Specimen 3"},
    {"artifactreward48",{"artifactreward48"},"object/tangible/collection/col_nym_weed_04.iff","Nym's Botanical Specimen 4"},
    {"artifactreward49",{"artifactreward49"},"object/tangible/collection/col_nym_weed_05.iff","Nym's Botanical Specimen 5"},
    {"artifactreward50",{"artifactreward50"},"object/tangible/collection/col_nym_weed_06.iff","Nym's Botanical Specimen 6"},
    {"artifactreward28",{"artifactreward28"},"object/tangible/collection/col_nym_weed_07.iff","Nym's Botanical Specimen 7"},
    {"artifactreward29",{"artifactreward29"},"object/tangible/collection/col_nym_weed_08.iff","Nym's Botanical Specimen 8"},
    {"artifactreward30",{"artifactreward30"},"object/tangible/collection/col_nym_weed_09.iff","Nym's Botanical Specimen 9"},
    {"artifactreward31",{"artifactreward31"},"object/tangible/collection/col_nym_weed_10.iff","Nym's Botanical Specimen 10"},
}
local drops = {}
local masterArtifacts = {
    ancient_jedaii_holocron_cube = true,
    ancient_jedaii_holocron_dode = true,
    ancient_jedaii_holocron_triangle = true,
}
for i, row in ipairs(entries) do
    for _, id in ipairs(row[2]) do
        assert(_G[id] == nil, "Catalogue decoration already loaded: " .. id)
        local item = {minimumLevel=0, maximumLevel=-1,
            customObjectName=row[4], directObjectTemplate=row[3],
            craftingValues={}, customizationStringNames={}, customizationValues={}}
        _G[id]=item
        addLootItemTemplate(id,item)
    end
    -- Keep the existing item identities registered for crafting and owned items,
    -- but new artifacts come only from the dedicated Master-tier Jedi roll.
    if not masterArtifacts[row[1]] then
        drops[#drops+1]={itemTemplate=row[1]}
    end
end
assert(#drops == 27, "Review decoration weights after catalogue changes")
for i, row in ipairs(drops) do
    row.weight = 370370 + (i <= 10 and 1 or 0)
end
addLootGroupTemplate("vlu_catalogue_decoration_drops", {
    description="", minimumLevel=0, maximumLevel=0, lootItems=drops
})
