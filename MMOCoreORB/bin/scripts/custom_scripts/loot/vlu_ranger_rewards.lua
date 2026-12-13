-- Existing slot-compatible components, below the signature world-boss rewards.
local rows={
    {id="vlu_ranger_tendon",name="Apex Predator Tendon",
        template="object/tangible/component/weapon/vibro_unit_enhancement_max_damage.iff",
        values={{"mindamage",200,250,1},{"maxdamage",250,325,1},{"woundchance",5,10,10},{"useCount",3,5,0}}},
    {id="vlu_ranger_bile",name="Concentrated Predator Bile",
        template="object/tangible/component/chemistry/rancor_bile.iff",
        values={{"power",350,500,0},{"charges",800,1200,0},{"useCount",30,45,0}}},
}
for _,row in ipairs(rows) do
    addLootItemTemplate(row.id,{minimumLevel=0,maximumLevel=-1,customObjectName=row.name,
        directObjectTemplate=row.template,craftingValues=row.values,
        customizationStringNames={},customizationValues={}})
    addLootGroupTemplate(row.id.."_reward",{description="",minimumLevel=0,maximumLevel=-1,
        lootItems={{itemTemplate=row.id,weight=10000000}}})
end
