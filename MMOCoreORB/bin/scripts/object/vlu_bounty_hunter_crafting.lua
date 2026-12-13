-- Reuse registered Bounty Hunter identities and established armor recipes.
-- The imported draft/loot entries were shells, with no learnable crafting target.
local parts = {
    {"helmet", "Helmet", "helmet"}, {"chest_plate", "Chestplate", "chest"},
    {"leggings", "Leggings", "leggings"}, {"boots", "Boots", "boots"},
    {"gloves", "Gloves", "gloves"}, {"bicep_l", "Left Bicep", "bicep_l"},
    {"bicep_r", "Right Bicep", "bicep_r"}, {"bracer_l", "Left Bracer", "bracer_l"},
    {"bracer_r", "Right Bracer", "bracer_r"}, {"belt", "Belt", "bracer_l"},
}
for _, part in ipairs(parts) do
    local key, label, recipe = part[1], part[2], part[3]
    -- Composite has no belt recipe: use its small-piece left-bracer resource
    -- quantities for the belt. No existing Bounty Hunter ingredients existed.
    local base = _G['object_draft_schematic_clothing_clothing_armor_composite_' .. recipe]
    assert(base and base.targetTemplate, 'Missing Bounty Hunter recipe parent')
    local draftPath = 'object/draft_schematic/clothing/clothing_armor_bounty_hunter_' .. key .. '.iff'
    local draft = base:new {
        clientTemplateFileName = 'object/draft_schematic/clothing/shared_clothing_armor_bounty_hunter_' .. key .. '.iff',
        customObjectName = 'Bounty Hunter Armor ' .. label,
        targetTemplate = 'object/tangible/wearables/armor/bounty_hunter/armor_bounty_hunter_' .. key .. '.iff',
    }
    -- Native DraftSchematicObjectTemplate::readObject uses lua_next, which does
    -- NOT traverse Lua metatables. Materialize the existing composite recipe's
    -- own fields; inheritance alone hides tool tab, ingredients, XP and skills.
    for name, value in pairs(base) do
        if name ~= '__index' and type(value) ~= 'function' and rawget(draft, name) == nil then
            draft[name] = value
        end
    end
    ObjectTemplates:addTemplate(draft, draftPath)
    local lootBase = _G['object_tangible_loot_loot_schematic_shared_death_watch_bounty_hunter_' .. key .. '_schematic']
    assert(lootBase, 'Missing Bounty Hunter schematic parent')
    ObjectTemplates:addTemplate(lootBase:new {
        templateType = LOOTSCHEMATIC,
        objectMenuComponent = 'LootSchematicMenuComponent',
        attributeListComponent = 'LootSchematicAttributeListComponent',
        customObjectName = 'Bounty Hunter Armor ' .. label .. ' Schematic',
        requiredSkill = 'crafting_armorsmith_master',
        targetDraftSchematic = draftPath,
        targetUseCount = 1,
    }, 'object/tangible/loot/loot_schematic/death_watch_bounty_hunter_' .. key .. '_schematic.iff')
end
