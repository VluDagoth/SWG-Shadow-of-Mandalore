-- Private contract encounters; no ordinary loot, XP or resource farming.
assert(bounty_hunter,"Hunter encounter parent must be registered first")
for _,r in ipairs({
    {"informant","Guild Informant",NONE,0,10000,0,0},
    {"escort","Fugitive Escort",ATTACKABLE,350,800000,6000,10000},
    {"quarry","Guild Fugitive",ATTACKABLE,350,1800000,9000,15000},
}) do
    CreatureTemplates:addCreatureTemplate(bounty_hunter:new {
        customName=r[2],randomNameTag=false,level=r[4],baseHAM=r[5],baseHAMmax=r[5],
        damageMin=r[6],damageMax=r[7],chanceHit=2,armor=r[1]=="informant" and 0 or 3,
        resists={75,75,75,75,75,75,75,75,75},
        pvpBitmask=r[3],creatureBitmask=KILLER,baseXp=0,lootGroups={},
        faction="",socialGroup="",conversationTemplate="",tamingChance=0,
        templates={"object/mobile/dressed_criminal_assassin_human_male_01.iff"},
        meatAmount=0,hideAmount=0,boneAmount=0,
    },"vlu_hunter_"..r[1])
end
