local directory = "object/tangible/component/weapon/lightsaber/"
local drafts = "object/draft_schematic/weapon/lightsaber/"
local crystals = {
    {"attuned_crystal","Attuned Force Crystal"}, {"attuned_twin_crystal","Attuned Twin Force Crystal"},
    {"synthetic_red","Synthetic Red Force Crystal"}, {"synthetic_superior","Superior Red Force Crystal"},
    {"synthetic_twin","Red Twin Force Crystal"}, {"synthetic_ultimate","Ultimate Red Force Crystal"},
    {"synthetic_superior_twin","Superior Red Twin Force Crystal"},
}
local ore = object_tangible_component_weapon_lightsaber_lightsaber_refined_crystal_pack:new {
    clientTemplateFileName=directory.."shared_resonant_ore.iff", customName="Resonant Ore", forceNoTrade=true,
}
ObjectTemplates:addClientTemplate(ore,directory.."shared_resonant_ore.iff")
ObjectTemplates:addTemplate(ore:new{},directory.."resonant_ore.iff")
for index, row in ipairs(crystals) do
    local key, title = row[1], row[2]
    local shared = directory.."shared_"..key..".iff"
    local item = object_tangible_component_weapon_lightsaber_lightsaber_module_force_crystal:new {
        clientTemplateFileName=shared, customName=title, forceNoTrade=true,
    }
    ObjectTemplates:addClientTemplate(item,shared)
    ObjectTemplates:addTemplate(item:new{},directory..key..".iff")
    if index >= 3 then
        local sharedDraft = drafts.."shared_"..key..".iff"
        local draft = object_draft_schematic_weapon_lightsaber_lightsaber_refined_crystal_pack:new {
            clientTemplateFileName=sharedDraft, customObjectName=title,
            targetTemplate=directory..key..".iff", factoryCrateSize=0, complexity=12+index*2,
            ingredientTemplateNames={"vlu_jedi_crystals","craft_weapon_ingredients_n"},
            ingredientTitleNames={"resonant_ore","conductive_circuits"},
            ingredientSlotType={1,0}, resourceTypes={directory.."shared_resonant_ore.iff","copper"},
            resourceQuantities={index-2,10*index}, contribution={100,100},
        }
        ObjectTemplates:addClientTemplate(draft, sharedDraft)
        ObjectTemplates:addTemplate(draft:new{}, drafts..key..".iff")
    end
end
