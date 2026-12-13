-- Artifact display rewards; existing loot and weights are unchanged.
local rows = {
    {"banner1","object/tangible/loot/vlu_display_banner1.iff","Imperial Celebration Banner"},
    {"banner2","object/tangible/loot/vlu_display_banner2.iff","Alliance Celebration Banner"},
    {"banner3","object/tangible/loot/vlu_display_banner3.iff","Neutral Celebration Banner"},
    {"bunting","object/tangible/loot/vlu_display_bunting.iff","Life Day Festive Tapestry"},
    {"incense","object/tangible/loot/vlu_display_incense.iff","Life Day Incense Brazier"},
    {"ornament","object/tangible/loot/vlu_display_ornament.iff","Life Day Glass Ornament"},
    {"paint1","object/tangible/loot/vlu_display_paint1.iff","Life Day Celebration Painting"},
    {"presents","object/tangible/loot/vlu_display_presents.iff","Life Day Gift Chest Display"},
    {"protonchair","object/tangible/loot/vlu_display_protonchair.iff","Life Day Reclining Chair"},
    {"tree1","object/tangible/loot/vlu_display_tree1.iff","Life Day Ceremonial Tree"},
    {"tree2","object/tangible/loot/vlu_display_tree2.iff","Life Day Celebration Tree"},
    {"wreath","object/tangible/loot/vlu_display_wreath.iff","Life Day Hanging Greenery"},
    {"decorative_fish_tank","object/tangible/loot/vlu_display_decorative_fish_tank.iff","Aquarium Display Tank"},
    {"tcg15","object/tangible/loot/vlu_display_decorative_fish_tank.iff","Aquarium Display Tank"},
    {"decorative_indoor_fountain_01","object/tangible/loot/vlu_display_decorative_indoor_fountain_01.iff","Decorative Stone Fountain"},
    {"tcg16","object/tangible/loot/vlu_display_decorative_indoor_fountain_01.iff","Decorative Stone Fountain"},
    {"decorative_indoor_fountain_02","object/tangible/loot/vlu_display_decorative_indoor_fountain_02.iff","Decorative Circular Fountain"},
    {"tcg17","object/tangible/loot/vlu_display_decorative_indoor_fountain_02.iff","Decorative Circular Fountain"},
    {"decorative_jedi_library_bookshelf","object/tangible/loot/vlu_display_decorative_jedi_library_bookshelf.iff","Jedi Library Bookcase"},
    {"decorative_statuette_princess_leia","object/tangible/loot/vlu_display_decorative_statuette_princess_leia.iff","Royal Commemorative Sculpture"},
    {"decorative_statuette_darth_vader","object/tangible/loot/vlu_display_decorative_statuette_darth_vader.iff","Imperial Commemorative Sculpture"},
}
for _, row in ipairs(rows) do
    assert(_G[row[1]] == nil, "Artifact identity already loaded")
    local item = {minimumLevel=0, maximumLevel=-1,
        directObjectTemplate=row[2], customObjectName=row[3],
        craftingValues={}, customizationStringNames={}, customizationValues={}}
    _G[row[1]] = item
    addLootItemTemplate(row[1], item)
end
