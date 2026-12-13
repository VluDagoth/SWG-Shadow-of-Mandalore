-- Named wild populations use native creature skills, loot and harvest rules.
local function resident(id, name, parent, model, level, health, aggressive)
    CreatureTemplates:addCreatureTemplate(parent:new {
        customName=name, randomNameTag=false, templates={model}, conversationTemplate="",
        level=level, baseHAM=health, baseHAMmax=math.floor(health*1.2),
        damageMin=level*7, damageMax=level*12, chanceHit=2.5,
        faction="", pvpFaction="", socialGroup="", optionsBitmask=AIENABLED,
        pvpBitmask=aggressive and ATTACKABLE + AGGRESSIVE or ATTACKABLE,
        lootGroups={{groups={{group="weapons_all", chance=10000000}}, lootChance=700000}},
    }, "vlu_frontier_" .. id)
end

resident("katarn","Shadowlands katarn",boar_wolf,"object/mobile/katarn.iff",180,75000,true)
resident("webweaver","Deepwood webweaver",gaping_spider,"object/mobile/gaping_spider.iff",230,130000,true)
resident("hunter","Wookiee pathfinder",wookiee_brawler,"object/mobile/wookiee_male.iff",175,98000,false)
resident("slaver","Trandoshan hunting captain",bounty_hunter,"object/mobile/dressed_tatooine_trandoshan_slaver.iff",260,260000,true)
resident("tulrus","Cinderback tulrus",gurnaset,"object/mobile/vlu_frontier_tulrus.iff",210,140000,false)
resident("xandank","Obsidian xandank",boar_wolf,"object/mobile/vlu_frontier_xandank.iff",270,285000,true)
resident("flea","Mensix lava flea",kreetle,"object/mobile/vlu_frontier_flea.iff",140,62000,false)
resident("miner","Mensix prospecting foreman",smuggler,"object/mobile/dressed_kobola_miner_human_male_01.iff",180,94000,false)
resident("rat","Rustwater scavenger rat",scavenger_rat,"object/mobile/womp_rat_hue.iff",90,24000,false)
resident("hound","Scrapyard pack hound",boar_wolf,"object/mobile/corellian_slice_hound.iff",170,65000,true)
resident("breaker","Worlport scrap breaker",smuggler,"object/mobile/dressed_mercenary_warlord_hum_m.iff",160,76000,false)
resident("brigand","Mantellian salvage brigand",bounty_hunter,"object/mobile/dressed_mercenary_warlord_nikto_m.iff",240,195000,true)
