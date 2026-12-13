for _,side in ipairs({'imperial','rebel'}) do
    local base=side=='imperial' and vlu_talus_imperial_vanguard or vlu_talus_rebel_vanguard
    CreatureTemplates:addCreatureTemplate(base:new {
        customName = side == 'imperial' and 'Imperial Siege Guard' or 'Rebel Pathfinder Guard',
        level = 400, armor = 3, baseHAM = 1150000, baseHAMmax = 1350000,
        resists = {85,85,85,85,85,85,85,75,75}, chanceHit = 16,
        damageMin = 16000, damageMax = 24000, lootGroups = {},
    }, 'vlu_campaign_'..side..'_guard')
    CreatureTemplates:addCreatureTemplate(base:new {
        customName=(side=='imperial' and 'Imperial' or 'Rebel')..' Armored Supply Courier',
        level=300,baseHAM=500000,baseHAMmax=500000,armor=3,
        resists={80,80,80,80,80,80,80,65,65},lootGroups={},
    },'vlu_campaign_'..side..'_courier')
    CreatureTemplates:addCreatureTemplate(base:new {
        customName=(side=='imperial' and 'Imperial' or 'Rebel')..' Talus Siege Marshal',
        level=350,baseHAM=3000000,baseHAMmax=3000000,armor=3,
        resists={85,85,85,85,85,85,85,75,75},damageMin=18000,damageMax=28000,
        chanceHit=15,lootGroups={},
    },'vlu_campaign_'..side..'_marshal')
end
