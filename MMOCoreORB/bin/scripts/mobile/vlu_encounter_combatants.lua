local sites=dofile("scripts/screenplays/vlu_encounter_sites.lua")
for planet,site in pairs(dofile("scripts/screenplays/vlu_frontier_sites.lua")) do sites[planet]=site end
for planet,site in pairs(sites) do
    for _,role in ipairs({"boss","guard"}) do
        local boss=role=="boss"
        local parentName=boss and site.parent or site.guard
        local parent=assert(_G[parentName],"Missing encounter mobile parent: "..parentName)
        local ham=boss and 18000000 or 850000
        CreatureTemplates:addCreatureTemplate(parent:new{
            templates=planet=="kashyyyk" and {"object/mobile/dressed_criminal_thug_trandoshan_male_01.iff","object/mobile/dressed_criminal_thug_trandoshan_female_01.iff"} or planet=="moraband" and boss and {"object/mobile/dressed_dark_jedi_human_male_01.iff"} or nil,
            customName=boss and site.boss or nil,randomNameTag=false,level=boss and 550 or 350,
            baseHAM=ham,baseHAMmax=ham,armor=3,resists={75,75,75,75,75,75,75,75,65},
            damageMin=boss and 14000 or 4400,damageMax=boss and 26000 or 7900,
            faction="",socialGroup="",pvpBitmask=(planet=="dathomir" or (planet=="hoth" and boss)) and ATTACKABLE or ATTACKABLE+AGGRESSIVE,
            creatureBitmask=KILLER,optionsBitmask=AIENABLED,tamingChance=0,lootGroups={}
        },"vlu_encounter_"..planet.."_"..role)
    end
end
CreatureTemplates:addCreatureTemplate(dark_jedi_knight:new{
    templates={"object/mobile/dressed_dark_jedi_human_male_01.iff"},customName="Borrowed Name",level=350,faction="",socialGroup="",baseHAM=950000,baseHAMmax=950000,
    damageMin=7500,damageMax=12000,pvpBitmask=ATTACKABLE,creatureBitmask=KILLER,lootGroups={},tamingChance=0
},"vlu_reliquary_echo")
CreatureTemplates:addCreatureTemplate(gualama:new{
    customName="Freed Marsh Gualama",level=350,baseHAM=750000,baseHAMmax=750000,
    damageMin=5000,damageMax=7800,pvpBitmask=ATTACKABLE,creatureBitmask=0,lootGroups={},tamingChance=0
},"vlu_freed_marsh_gualama")

CreatureTemplates:addCreatureTemplate(mercenary:new{templates={"object/mobile/wookiee_male.iff"},pvpBitmask=0,creatureBitmask=0,optionsBitmask=AIENABLED,lootGroups={},customName="Wookiee Captive"},"vlu_chainlift_captive")

CreatureTemplates:addCreatureTemplate(mercenary:new{customName="Relay Operator",baseHAM=1200000,baseHAMmax=1200000,
    level=350,lootGroups={},pvpBitmask=0,optionsBitmask=AIENABLED,creatureBitmask=0},"vlu_relay_operator")
