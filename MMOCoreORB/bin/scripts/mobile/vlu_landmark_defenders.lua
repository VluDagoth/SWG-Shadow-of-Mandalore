-- Each landmark has two sentries and a tougher leader. Urban crews defend themselves
-- when challenged so that their spawns do not start fights in public service areas.
local function defender(key, name, parent, leader, aggressive)
    CreatureTemplates:addCreatureTemplate(parent:new {
        customName=name, randomNameTag=false, faction="", socialGroup="", conversationTemplate="",
        level=leader and 400 or 350, armor=3, chanceHit=4, tamingChance=0,
        damageMin=leader and 11000 or 6500, damageMax=leader and 16500 or 9500,
        baseHAM=leader and 3200000 or 1250000, baseHAMmax=leader and 3200000 or 1250000,
        resists={75,75,75,65,75,70,70,75,65},
        pvpBitmask=aggressive and (ATTACKABLE + AGGRESSIVE) or ATTACKABLE,
        optionsBitmask=AIENABLED, creatureBitmask=KILLER, baseXp=leader and 28000 or 20000
    },"vlu_landmark_"..key)
end

defender("bone_stalker","Bonefield Stalker",razor_cat_eviscerator,false,true)
defender("bone_matriarch","Bonefield Matriarch",razor_cat_eviscerator,true,true)
defender("market_collector","Green Lantern Extortionist",brigand_assassin,false,false)
defender("market_boss","Green Lantern Racket Boss",brigand_leader,true,false)
defender("stone_poacher","Southern Plains Poacher",mercenary_aggro,false,true)
defender("stone_huntmaster","Monolith Huntmaster",brigand_leader,true,true)
defender("garden_slicer","Blue Garden Slicer",brigand_assassin,false,false)
defender("garden_droid","Hijacked Garden Security Droid",bh_ig_assassin_droid,true,false)
defender("wreck_wampa","Wreckside Wampa",vlu_hoth_wampa,false,true)
defender("wreck_wampa_alpha","Wreckside Wampa Alpha",vlu_hoth_wampa,true,true)
defender("last_light_array_guard", "Silent Perimeter Droid", bh_ig_assassin_droid, false, true)
defender("last_light_array_chief", "Last Light Interdictor", bh_ig_assassin_droid, true, true)
defender("jawa_exchange_guard", "Exchange Cutpurse", jawa_thief, false, false)
defender("jawa_exchange_chief", "Exchange Debt Collector", jawa_warlord, true, false)
defender("wind_harp_guard", "Harpstone Voritor", grassland_voritor_tracker, false, true)
defender("wind_harp_chief", "Grass Sea Broodmother", vexed_voritor_lizard, true, true)
defender("shed_chains_guard", "Nightsister Chain Tracker", nightsister_ranger, false, true)
defender("shed_chains_chief", "Keeper of the Iron Lash", nightsister_elder, true, true)
defender("first_keel_guard", "Keelbreaker Scrapper", mercenary_aggro, false, true)
defender("first_keel_chief", "Keelbreaker Yard Boss", brigand_leader, true, true)
defender("lantern_ferry_guard", "Marsh Toll Enforcer", spice_collective_heavy_guard, false, true)
defender("lantern_ferry_chief", "Lantern Ferry Tollmaster", spice_collective_foreman, true, true)
defender("kettleworks_guard", "Boiler Deck Reaver", nym_pirate_elite, false, true)
defender("kettleworks_chief", "Kettleworks Salvage Foreman", nym_destroyer, true, true)
defender("skyhook_guard", "Dulok Cargo Raider", dulok_outcast_raider, false, true)
defender("skyhook_chief", "Skyhook Blood Marauder", grassland_blood_marauder, true, true)
defender("empty_chair_guard", "Reedbank Narglatch", narglatch_hunter, false, false)
defender("empty_chair_chief", "Reedbank Matriarch", narglatch_matriarch, true, false)
defender("dead_reckoning_guard", "False Beacon Hijacker", brigand_assassin, false, true)
defender("dead_reckoning_chief", "Dead Reckoning Port Captain", pirate_captain, true, true)
