-- Focused enhancements use the real optional armor-enhancement ingredient.
-- Their attributes are initialized by LootManager, not by a decorative name.
for _,row in ipairs({
    {"kinetic","Kinetic",{"kineticeffectiveness","blasteffectiveness"}},
    {"energy","Energy",{"energyeffectiveness","electricaleffectiveness"}},
    {"thermal","Thermal",{"heateffectiveness","coldeffectiveness"}},
}) do
    local id="vlu_beskar_"..row[1]
    local values={{"armor_special_type",0,0,0},{"useCount",25,25,0}}
    for _,property in ipairs(row[3]) do table.insert(values,{property,35,45,10}) end
    local item = {minimumLevel=0,maximumLevel=-1,
        customObjectName=row[2].." Beskar Reinforcement",
        directObjectTemplate="object/tangible/component/armor/armor_segment_enhancement_krayt.iff",
        craftingValues=values,customizationStringNames={},customizationValues={}}
    -- Preserve both established IDs for existing callers and validation. Group
    -- resolution precedes item lookup natively, so its leaf needs a distinct ID.
    addLootItemTemplate(id,item)
    addLootItemTemplate(id.."_item",item)
    addLootGroupTemplate(id,{description="",minimumLevel=0,maximumLevel=-1,
        lootItems={{itemTemplate=id.."_item",weight=10000000}}})
end
