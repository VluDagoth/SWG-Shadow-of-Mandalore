-- New hunt variants use established creature rigs and control devices.
-- Existing creatures and world bosses are not changed or made tameable.
for _,row in ipairs({
    {"rancor",rancor,"Scarred Rancor",1.15},
    {"gurreck",gurreck,"Silvercrest Gurreck",1.05},
    {"dewback",mountain_dewback,"Ironhide Dewback",1.1},
    {"peko",peko_peko,"Stormwing Peko Peko",1.05},
}) do
    assert(row[2],"Hunt species parent missing: "..row[1])
    CreatureTemplates:addCreatureTemplate(row[2]:new {
        customName=row[3].." Den Guardian",level=300,chanceHit=2,
        baseHAM=1500000,baseHAMmax=1500000,damageMin=7000,damageMax=12000,
        armor=3,resists={75,75,75,75,75,75,75,75,75},
        tamingChance=0,scale=row[4],lootGroups={},baseXp=0,
        pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_beast_hunt_trial_"..row[1])
    CreatureTemplates:addCreatureTemplate(row[2]:new {
        customName=row[3],level=60,tamingChance=1,scale=row[4],
        baseHAM=25000,baseHAMmax=25000,damageMin=500,damageMax=800,
        armor=1,resists={50,50,50,50,50,50,50,50,50},
        pvpBitmask=ATTACKABLE,creatureBitmask=PACK,ferocity=0,
        lootGroups={},baseXp=0,meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_beast_hunt_young_"..row[1])
end
