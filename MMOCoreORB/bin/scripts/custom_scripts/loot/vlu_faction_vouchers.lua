-- Display names live in loot definitions; requires the paired native handler.
for _, row in ipairs({{"imppointsitem", "imperial", "Imperial"}, {"rebpointsitem", "rebel", "Rebel"}}) do
    addLootItemTemplate(row[1], {
        minimumLevel = 0,
        maximumLevel = -1,
        customObjectName = row[3] .. " Faction Standing Voucher (1,000)",
        directObjectTemplate = "object/tangible/collection/reward/col_" .. row[2] .. "_gcw_reward.iff",
        craftingValues = {},
        customizationStringNames = {},
        customizationValues = {},
    })
end
