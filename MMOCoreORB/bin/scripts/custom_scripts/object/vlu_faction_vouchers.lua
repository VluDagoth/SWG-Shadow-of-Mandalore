-- Stock datadisk appearance substitutes for unavailable token art.
-- Requires the paired native atomic-redemption release.
-- Stable legacy server identities; ordinary datadisks remain unchanged.
for _, faction in ipairs({"imperial", "rebel"}) do
    local token = SharedTangibleObjectTemplate:new {
        clientTemplateFileName = "object/tangible/loot/simple_kit/shared_datadisk.iff",
        gameObjectType = 8211,
        containerType = 0,
        useCount = 1,
        customName = (faction == "imperial" and "Imperial" or "Rebel") .. " Faction Standing Voucher (1,000)",
        objectMenuComponent = "VluFactionVoucherMenu",
    }
    ObjectTemplates:addTemplate(token, "object/tangible/collection/reward/col_" .. faction .. "_gcw_reward.iff")
end
