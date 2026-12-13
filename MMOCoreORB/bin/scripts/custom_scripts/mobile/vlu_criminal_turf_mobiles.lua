-- Dedicated event variants. Never mutate their ordinary-world parents.
for _,row in ipairs({
    {'aakuan',"Aa'kuan",aakuan_champion},
    {'binayre','Binayre Pirate',binayre_pirate},
    {'hutt','Hutt Cartel',hutt_expeditonary_force_leader},
    {'sennex','Sennex',sennex_slavemaster},
    {'rorgungan','Rorgungan',rorgungan_warchief},
}) do
    assert(row[3], 'Missing turf mobile parent: '..row[1])
    for _,boss in ipairs({false,true}) do
        CreatureTemplates:addCreatureTemplate(row[3]:new {
            customName=row[2]..(boss and ' Turf Commander' or ' Turf Enforcer'),
            randomNameType=0,randomNameTag=false,level=350,armor=3,
            baseHAM=boss and 2000000 or 750000,baseHAMmax=boss and 2000000 or 750000,
            damageMin=boss and 12000 or 6000,damageMax=boss and 18000 or 9000,
            chanceHit=15,resists={75,75,75,75,75,75,75,75,75},
            faction='',socialGroup='',pvpBitmask=ATTACKABLE,creatureBitmask=NONE,
            optionsBitmask=AIENABLED,baseXp=0,lootGroups={},tamingChance=0,
            conversationTemplate='',
        },'vlu_turf_'..row[1]..(boss and '_commander' or '_enforcer'))
    end
end
