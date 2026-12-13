-- Premium but below world-boss motors; existing component slot identities.
local rewards={
    {id="vlu_smuggler_motor",name="Contraband Precision Vibro Motor",
        template="object/tangible/component/weapon/vibro_unit_enhancement_max_damage.iff",
        values={{"mindamage",200,250,1},{"maxdamage",250,325,1},{"woundchance",5,10,10},{"useCount",3,5,0}}},
    {id="vlu_smuggler_power_handler",name="Contraband Blaster Power Handler",
        template="object/tangible/component/weapon/blaster_power_handler_enhancement_krayt.iff",
        values={{"maxdamage",125,200,0},{"attackspeed",-0.5,-1.2,1},{"useCount",5,13,0}}},
    {id="vlu_smuggler_vest",name="Shadow Runner's Vest",
        template="object/tangible/wearables/vest/vest_s01.iff",values={},
        mods={{"pistol_accuracy",15},{"ranged_defense",15},{"dodge",15}}},
}
for _,row in ipairs(rewards) do
    addLootItemTemplate(row.id,{minimumLevel=0,maximumLevel=-1,customObjectName=row.name,
        directObjectTemplate=row.template,craftingValues=row.values,skillMods=row.mods or {},
        customizationStringNames={},customizationValues={}})
    addLootGroupTemplate(row.id.."_reward",{description="",minimumLevel=0,maximumLevel=-1,
        lootItems={{itemTemplate=row.id,weight=10000000}}})
end
