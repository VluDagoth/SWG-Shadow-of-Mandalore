-- Three bounded consumables; recipes are learned at Master Bio-Engineer.
local products={
    {"training","Companion Training Supplement"},
    {"recovery","Companion Recovery Treatment"},
    {"conditioning","Companion Conditioning Treatment"},
}
for _,row in ipairs(products) do
    local product="object/tangible/loot/misc/vlu_beast_"..row[1]..".iff"
    ObjectTemplates:addTemplate(object_tangible_loot_misc_shared_briefcase_s01:new {
        customName=row[2],useCount=1,maxCondition=1000,
        objectMenuComponent="VluBeastSupplyMenu",
    },product)
    ObjectTemplates:addTemplate(object_draft_schematic_scout_item_camp_basic:new {
        clientTemplateFileName="object/draft_schematic/bio_engineer/shared_vlu_beast_"..row[1]..".iff",
        customObjectName=row[2],craftingToolTab=128,complexity=15,size=1,factoryCrateSize=0,
        xpType="crafting_bio_engineer_creature",xp=250,
        assemblySkill="bio_engineer_assembly",experimentingSkill="bio_engineer_experimentation",
        customizationOptions={},customizationStringNames={},customizationDefaults={},
        ingredientTemplateNames={"vlu_beast_supplies","vlu_beast_supplies","vlu_beast_supplies"},
        ingredientTitleNames={"chemical","water","organic"},ingredientSlotType={0,0,0},
        resourceTypes={"chemical","water","organic"},resourceQuantities={150,100,150},
        contribution={100,100,100},targetTemplate=product,additionalTemplates={},
    },"object/draft_schematic/bio_engineer/vlu_beast_"..row[1]..".iff")
end
