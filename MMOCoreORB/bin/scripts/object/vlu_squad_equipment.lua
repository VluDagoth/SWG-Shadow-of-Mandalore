-- Requires the paired native crafting/lease guards and distinct client drafts.
dofile("scripts/screenplays/vlu_squad_catalogue.lua")

local function register(row, supply)
    local product=VluSquadCatalogue:product(row.id)
    local kit=object_tangible_loot_misc_shared_briefcase_s01:new {
        customName=row.name..(supply and "" or " Kit"),
        useCount=1, maxCondition=1000,
    }
    if not supply then kit.objectMenuComponent="VluSquadBaseKitMenu" end
    ObjectTemplates:addTemplate(kit,product)

    local recipe=object_draft_schematic_scout_item_camp_basic:new {
        clientTemplateFileName=VluSquadCatalogue:clientDraft(row.id),
        customObjectName=row.name..(supply and "" or " Kit"),
        craftingToolTab=524288, complexity=row.complexity, size=1,
        factoryCrateSize=0,
        xpType="camp", xp=row.complexity*10,
        assemblySkill="general_assembly", experimentingSkill="general_experimentation",
        customizationOptions={}, customizationStringNames={}, customizationDefaults={},
        ingredientTemplateNames={"vlu_squad_leader","vlu_squad_leader","vlu_squad_leader"},
        ingredientTitleNames=supply and {"supply_chemical","supply_water","supply_organic"}
            or {"base_frame","base_shell","base_structure"},
        ingredientSlotType={0,0,0},
        resourceTypes=supply and {"chemical","water","organic"} or {"metal","fiberplast","ore"},
        resourceQuantities=row.resources, contribution={100,100,100},
        targetTemplate=product, additionalTemplates={},
    }
    ObjectTemplates:addTemplate(recipe,VluSquadCatalogue:draft(row.id))
end

for _,row in ipairs(VluSquadCatalogue.bases) do register(row,false) end
register(VluSquadCatalogue.supply,true)
