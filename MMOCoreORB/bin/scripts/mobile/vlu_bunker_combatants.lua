addWeapon("vlu_beskar_breaker",{"object/weapon/melee/2h_sword/2h_sword_maul.iff"})
for planet,site in pairs(dofile("scripts/screenplays/vlu_bunker_sites.lua")) do
    for role,actor in ipairs(site.cast) do
        local boss=role==5
        local ham=boss and 24500000 or 650000+175000*role
        local parent=assert(_G[actor[2]],actor[2])
        local fields={customName=actor[1],randomNameTag=false,level=boss and 600 or 385+role*15,
            baseHAM=ham,baseHAMmax=ham,armor=3,resists={75,75,75,75,75,75,75,75,65},chanceHit=boss and 18 or 12,
            damageMin=boss and 18000 or 4000+role*650,damageMax=boss and 33000 or 7500+role*850,
            socialGroup="",faction="",pvpBitmask=ATTACKABLE+AGGRESSIVE,creatureBitmask=KILLER,optionsBitmask=AIENABLED,
            tamingChance=0,lootGroups=boss and {{groups={{group="vlu_bunker_"..planet,chance=10000000}},lootChance=10000000}} or parent.lootGroups}
        if planet=="moraband" and (role==5 or role==3 or role==2) then fields.templates={"object/mobile/dressed_dark_jedi_human_male_01.iff"} end
        if role==6 and planet=="mandalore" then fields.templates={"object/mobile/vlu_bunker_basilisk.iff"} end
        if boss and planet=="mandalore" then fields.weapons={"vlu_beskar_breaker"};fields.attacks=merge(swordsmanmaster,brawlermaster) end
        if boss and planet=="hutta" then fields.templates={"object/mobile/dressed_criminal_thug_trandoshan_male_01.iff"} end
        CreatureTemplates:addCreatureTemplate(parent:new(fields),"vlu_bunker_"..planet.."_"..role)
    end
end

CreatureTemplates:addCreatureTemplate(pirate_captain:new{
    customName="Xevran Vossk, the Gilded Prince",randomNameTag=false,templates={"object/mobile/dressed_criminal_thug_trandoshan_male_01.iff"},
    level=410,baseHAM=150000,baseHAMmax=150000,damageMin=2500,damageMax=4900,armor=1,
    faction="",socialGroup="",pvpBitmask=ATTACKABLE+AGGRESSIVE,optionsBitmask=AIENABLED,lootGroups={}
},"vlu_bunker_hutta_mirror")
