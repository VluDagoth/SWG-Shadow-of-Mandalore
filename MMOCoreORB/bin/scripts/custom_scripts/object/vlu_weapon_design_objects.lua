local designs = dofile("scripts/custom_scripts/vlu_weapon_designs.lua")
for _, row in ipairs(designs) do
    local id, draft, client, parent = row[1], row[2], row[3], row[4]
    local source, name, jedi = row[5], row[6], row[7]
    if not ObjectTemplates[crcString(draft)] then
        if not _G[parent] then
            _G[parent] = SharedDraftSchematicObjectTemplate:new {clientTemplateFileName = client}
        end
        assert(_G[parent].clientTemplateFileName == client, "Unexpected weapon design parent: " .. draft)
        includeFile(source)
    end
    local recipe = ObjectTemplates[crcString(draft)]
    assert(recipe and recipe.clientTemplateFileName == client, "Missing weapon design: " .. draft)
    local plan = object_tangible_loot_quest_shared_lance_nightsister_schematic:new {
        templateType = LOOTSCHEMATIC,
        objectMenuComponent = "LootSchematicMenuComponent",
        attributeListComponent = "LootSchematicAttributeListComponent",
        requiredSkill = jedi and "force_discipline_light_saber_master" or "crafting_weaponsmith_master",
        targetDraftSchematic = draft,
        targetUseCount = 1,
        customName = name .. " Schematic"
    }
    ObjectTemplates:addTemplate(plan, "object/tangible/loot/loot_schematic/vlu_weapon_designs/" .. id .. ".iff")
end
