-- Mission-only derivatives, loaded after all active stock/faction/dungeon donors.
-- Five genuinely different roles per contract. Never change the donor tables.
-- All research tiers share this noncombat contact. Changing the radial alone
-- does not disable the stock scientist's unrelated escort conversation.
local researchContact = scientist:new {
    customName = "Research Recovery Contact", randomNameType = 0, randomNameTag = false,
    faction = "", socialGroup = "",
    pvpBitmask = NONE, creatureBitmask = NONE,
    optionsBitmask = AIENABLED, conversationTemplate = "",
}
CreatureTemplates:addCreatureTemplate(researchContact, "force_ascendant_research_contact")

local stats = {
    medium = {
        {50,18000,22000,2000,2800,.65,1,25},
        {60,24000,30000,2400,3300,.75,1,30},
        {65,30000,36000,2800,3700,.85,1,30},
        {70,36000,44000,3200,4100,1.0,1,35},
        {80,60000,72000,3600,4800,1.2,2,40},
    },
    high = {
        {120,80000,96000,4800,6400,5,2,45},
        {160,120000,144000,6400,8000,8,2,50},
        {200,180000,216000,8000,10400,12,2,60},
        {250,260000,312000,10400,14400,16,2,70},
        {300,420000,500000,14400,19200,20,2,75},
    },
}
-- faction, then medium/high {donor, visible role} in increasing combat order.
local rosters = {
    yt1300 = {"rebel",
        medium = {{rebel_trooper,"Rebel Freighter Marine"},{rebel_scout,"Rebel Freighter Lookout"},{rebel_commando,"Rebel Boarding Sergeant"},{force_sensitive_renegade,"Rebel Freighter Force Adept"},{rebel_colonel,"Rebel Freighter Colonel"}},
        high = {{fbase_rebel_rifleman_extreme,"Alliance Elite Freighter Marine"},{rebel_scout,"Alliance Recon Marksman"},{rebel_commando,"Alliance Breach Commander"},{light_jedi_knight,"Alliance Freighter Jedi Guardian"},{rebel_high_general,"Alliance Fleet High General"}},
    },
    atat = {"imperial",
        medium = {{stormtrooper,"Imperial Walker Security Trooper"},{stormtrooper_sniper,"Imperial Walker Marksman"},{stormtrooper_commando,"Imperial Walker Assault Sergeant"},{death_watch_s_battle_droid,"Imperial Walker Defense Droid"},{imperial_colonel,"Imperial Walker Colonel"}},
        high = {{fbase_elite_dark_trooper_extreme,"Imperial Walker Dark Trooper"},{stormtrooper_sniper,"Imperial Siege Marksman"},{death_watch_s_battle_droid,"Imperial Siege Super Battle Droid"},{dark_jedi_knight,"Imperial Walker Dark Jedi"},{imperial_high_general,"Imperial Siege High General"}},
    },
    xwing = {"rebel",
        medium = {{rebel_trooper,"Rebel Cargo Guard"},{rebel_scout,"Rebel Pathfinder"},{rebel_commando,"Rebel Veteran Commando"},{force_sensitive_renegade,"Alliance Force Adept"},{rebel_colonel,"Veteran Rebel Flight Colonel"}},
        high = {{fbase_rebel_rifleman_extreme,"Alliance Shock Rifleman"},{rebel_scout,"Alliance Recon Elite"},{rebel_commando,"Alliance Strike Commando"},{light_jedi_knight,"Jedi Cargo Guardian"},{rebel_high_general,"Rebel Flight Marshal"}},
    },
    lambda = {"imperial",
        medium = {{stormtrooper,"Imperial Shuttle Guard"},{stormtrooper_sniper,"Imperial Overwatch Sniper"},{stormtrooper_commando,"Imperial Boarding Commando"},{death_watch_s_battle_droid,"Refitted Shuttle Defense Droid"},{imperial_colonel,"Veteran Imperial Flight Colonel"}},
        high = {{fbase_elite_dark_trooper_extreme,"Imperial Dark Trooper Escort"},{stormtrooper_sniper,"Imperial Executioner Sniper"},{death_watch_s_battle_droid,"Imperial Assault Battle Droid"},{dark_jedi_knight,"Dark Jedi Shuttle Guardian"},{imperial_high_general,"Imperial Flight Marshal"}},
    },
    jawa = {"",
        medium = {{jawa_henchman,"Jawa Cartel Enforcer"},{jawa_thief,"Jawa Scrap Stalker"},{jawa_engineer,"Jawa Combat Mechanic"},{death_watch_s_battle_droid,"Jawa Reclaimed Battle Droid"},{jawa_leader,"Jawa Salvage Baron"}},
        high = {{jawa_avenger,"Jawa War Machine Raider"},{jawa_warlord,"Jawa Siege Engineer"},{death_watch_s_battle_droid,"Jawa War Machine Super Battle Droid"},{force_sensitive_renegade,"Salvage Cult Force Adept"},{jawa_leader,"Jawa Grand Salvagemaster"}},
    },
    guildhall = {"",
        medium = {{valarian_swooper,"Valarian Veteran Swooper"},{valarian_thug,"Valarian Club Enforcer"},{valarian_swooper_leader,"Valarian Road Captain"},{force_sensitive_renegade,"Valarian Force-Sensitive Outrider"},{valarian_swooper_leader,"Valarian Chapter Captain"}},
        high = {{valarian_swooper,"Valarian Warlord Rider"},{valarian_thug,"Valarian Iron Guard"},{death_watch_s_battle_droid,"Valarian Armored Battle Droid"},{dark_jedi_knight,"Valarian Dark Acolyte"},{valarian_swooper_leader,"Valarian Swoop Warlord"}},
    },
    cantina = {"",
        medium = {{mercenary_aggro,"Syndicate Door Enforcer"},{smuggler,"Syndicate Gunslinger"},{black_sun_assassin,"Syndicate Contract Assassin"},{force_sensitive_renegade,"Syndicate Force-Sensitive Fixer"},{crimelord,"Syndicate Cantina Underboss"}},
        high = {{black_sun_thug,"Shadow Council Enforcer"},{black_sun_guard,"Shadow Council Bodyguard"},{death_watch_s_battle_droid,"Shadow Council Security Droid"},{dark_jedi_knight,"Shadow Council Dark Jedi"},{crimelord,"Shadow Council Crime Lord"}},
    },
    research = {"",
        medium = {{mercenary_aggro,"Restricted Research Sentry"},{smuggler,"Research Security Specialist"},{death_watch_s_battle_droid,"Research Containment Droid"},{force_sensitive_renegade,"Experimental Force Adept"},{mercenary_aggro,"Restricted Research Security Chief"}},
        high = {{mercenary_aggro,"Black Project Shock Guard"},{death_watch_s_battle_droid,"Black Project Super Battle Droid"},{black_sun_assassin,"Black Project Eliminator"},{dark_jedi_knight,"Forbidden Research Dark Jedi"},{dark_jedi_knight,"Rogue Research Director"}},
    },
}
for _, kind in ipairs({"xwing","lambda","jawa","guildhall","cantina","research","yt1300","atat"}) do
    local roster = rosters[kind]
    for _, tier in ipairs({"medium","high"}) do
        for role, entry in ipairs(roster[tier]) do
            local donor, name = entry[1], entry[2]
            assert(donor ~= nil, "Missing active mission-tier donor: " .. name)
            local s = stats[tier][role]
            local npc = donor:new {
                customName = name, randomNameType = 0, randomNameTag = false,
                faction = roster[1],
                socialGroup = roster[1] ~= "" and roster[1] or "fa_tier_" .. kind,
                level = s[1], baseHAM = s[2], baseHAMmax = s[3],
                damageMin = s[4], damageMax = s[5], chanceHit = s[6],
                armor = s[7], resists = {s[8],s[8],s[8],s[8],s[8],s[8],s[8],s[8],-1},
                baseXp = s[1] * 80,
                pvpBitmask = roster[1] ~= "" and ATTACKABLE or AGGRESSIVE + ATTACKABLE + ENEMY,
                creatureBitmask = PACK + KILLER, optionsBitmask = AIENABLED,
                conversationTemplate = "",
                -- Ordinary existing combat loot, not donor-specific Jedi,
                -- dungeon or battlefield reward catalogs. Global rolls unchanged.
                lootGroups = mercenary_aggro.lootGroups,
            }
            if donor == death_watch_s_battle_droid then npc.scale = 1.0 end
            local id = "fa_tier_" .. kind .. "_" .. tier .. "_" .. role
            CreatureTemplates:addCreatureTemplate(npc,id)
        end
    end
end
