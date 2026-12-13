-- Preserve historical reward templates and every combat/crafting property.
-- Only the client appearance and visible faction label differ on new variants.
local prefix = 'object/tangible/wearables/armor/composite/vlu_gcw_'
local rewards = {}
for _, tier in ipairs({'standard','elite','legendary'}) do
    for _, role in ipairs({'assault','defender','medic'}) do
        rewards[#rewards+1] = {tier..'_'..role, tier == 'legendary'}
    end
end
for _, role in ipairs({'marshal','pathfinder','lifeline'}) do
    rewards[#rewards+1] = {'campaign_'..role, role == 'marshal'}
end
for _, row in ipairs(rewards) do
    local source = assert(ObjectTemplates[crcString(prefix..row[1]..'.iff')])
    for _, faction in ipairs({'imperial','rebel'}) do
        local appearance = 'object/tangible/wearables/armor/marine/shared_armor_marine_chest_plate_rebel.iff'
        if faction == 'imperial' then
            appearance = 'object/tangible/wearables/armor/stormtrooper/shared_armor_stormtrooper_'..
                (row[2] and 'pvp_officer_chest_plate.iff' or 'chest_plate.iff')
        end
        -- Native shared-template readers iterate raw Lua fields; metatable
        -- inheritance alone would silently drop skillMods and maxCondition.
        local fields = {}
        for key, value in pairs(source) do
            if key ~= '__index' then fields[key] = value end
        end
        fields.clientTemplateFileName = appearance
        fields.customName = (faction == 'imperial' and 'Imperial ' or 'Rebel ')..source.customName
        ObjectTemplates:addTemplate(source:new(fields), prefix..row[1]..'_'..faction..'.iff')
    end
end
