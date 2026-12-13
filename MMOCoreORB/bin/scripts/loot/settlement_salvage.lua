-- Remnants of the mine crews and the smugglers who took over their workings.
local finds = {
    {"survey_ledger","Ash-stained Mensix shift ledger","object/tangible/loot/misc/ledger_s01.iff",3000000},
    {"survey_crystal","Uncut Crystal Flats survey sample","object/tangible/loot/misc/force_crystal.iff",1500000},
    {"burner_coil","Scorched ore-burner coil","object/tangible/loot/simple_kit/magnetic_burner.iff",2500000},
    {"sealed_orders","Sealed Blackguard dispatch","object/tangible/loot/tool/datapad_broken.iff",3000000}
}
local salvage={description="",minimumLevel=0,maximumLevel=-1,lootItems={}}
for _,find in ipairs(finds) do
    local key="vlu_settlement_"..find[1]
    addLootItemTemplate(key,{minimumLevel=0,maximumLevel=-1,customObjectName=find[2],
        directObjectTemplate=find[3],craftingValues={},customizationStringNames={},customizationValues={}})
    table.insert(salvage.lootItems,{itemTemplate=key,weight=find[4]})
end
addLootGroupTemplate("vlu_settlement_salvage",salvage)
