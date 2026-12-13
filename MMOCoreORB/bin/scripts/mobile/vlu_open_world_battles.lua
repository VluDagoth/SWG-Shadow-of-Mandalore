local function register(key, name, parent, faction, health, boss, appearance, scale)
    local fighters = health >= 900000
    local props = {
        customName=name, randomNameTag=false, level=boss and 550 or 350, scale=scale or 1,
        baseHAM=health, baseHAMmax=health, damageMin=boss and 24000 or 6000,
        damageMax=boss and 42000 or 10000, armor=3, chanceHit=4,
        resists={75,75,75,75,70,75,70,75,70}, faction=faction, socialGroup="",
        pvpBitmask=ATTACKABLE, creatureBitmask=fighters and KILLER or 0,
        optionsBitmask=AIENABLED, conversationTemplate="", lootGroups={}, tamingChance=0
    }
    if appearance then props.templates={appearance} end
    CreatureTemplates:addCreatureTemplate(parent:new(props),"vlu_front_"..key)
end
register("security","Royal Security Rifleman",rsf_security_guard,"",1100000)
register("droid","Remnant Battle Droid",death_watch_battle_droid,"",1200000)
register("corsec","CorSec Convoy Guard",corsec_trooper,"",1100000)
register("raider","Armored Road Raider",pirate,"",1200000)
register("rebel","Evacuation Trooper",rebel_trooper,"rebel",1100000)
register("imperial","Icefield Assault Trooper",imperial_trooper,"imperial",1100000)
register("hunter","Settlement Hunter",corsec_trooper,"",1100000)
register("marauder","Red Canopy Marauder",berserk_marauder,"",1200000)
register("mutineer","Foundry Mutineer",pirate,"",1100000)
register("warden","Foundry Enforcer",pirate_captain,"",1200000)
register("engineer","Royal Security Repair Crew",artisan,"",750000)
register("pilot","Evacuation Flight Crew",rebel_pilot,"rebel",750000)
register("worker","Captive Crane Operator",artisan,"",750000)
register("civilian","Displaced Villager",commoner,"",750000,false,"object/mobile/dressed_commoner_naboo_human_female_02.iff")
register("trapper","Village Trapper",commoner,"",750000,false,"object/mobile/dressed_commoner_naboo_human_male_06.iff")
register("freight","Armored Freight Speeder",corsec_trooper,"",3600000,false,"object/mobile/vlu_battle_freighter.iff")
register("tank","The Viceroy's Fist",death_watch_s_battle_droid,"",22000000,true,"object/mobile/vlu_causeway_tank.iff",1.5)
register("highwayman","The Highwayman",at_st,"",22000000,true)
register("frosthammer","Frosthammer",at_at,"imperial",24000000,true)
register("vale","Commander Vale",rebel_commando,"rebel",20000000,true)
register("lastguard","The Last Guard",rebel_commando,"rebel",2300000)
register("redjaw","Old Redjaw",blood_frenzied_boar_wolf,"",23000000,true,nil,3)
register("krail","Foreman Krail's Industrial Exosuit",cll8_binary_load_lifter,"",23000000,true,nil,2)
CreatureTemplates:addCreatureTemplate(artisan:new {
    customName="Battlefield Liaison",faction="",socialGroup="",pvpBitmask=0,creatureBitmask=0,
    optionsBitmask=AIENABLED,conversationTemplate="",lootGroups={},tamingChance=0
},"vlu_front_liaison")
