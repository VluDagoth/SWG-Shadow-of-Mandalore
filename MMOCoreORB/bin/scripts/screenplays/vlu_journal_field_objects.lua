-- These are stock client appearances. Only the encounter-owned instance receives
-- the activity radial. Entries follow the persisted stage numbers in the catalogue.
local shapes = {
    radio = "furniture/decorative/radio",
    crate = "camp/camp_crate_s1",
    tools = "furniture/all/frn_all_toolchest_med_s01",
    stove = "furniture/decorative/portable_stove",
    lantern = "camp/camp_lantern_s1",
    map = "furniture/all/frn_all_desk_map_table",
    cage = "loot/misc/cage_s01",
    bones = "loot/misc/loot_skull_bol",
    skull = "loot/misc/loot_skull_krayt1",
    ashes = "camp/campfire_logs_burnt",
    cot = "camp/camp_cot_s1",
    relic = "loot/misc/artifact_rare_s01",
    ledger = "loot/misc/damaged_datapad",
    chest = "furniture/technical/chest_s01",
    cabinet = "furniture/technical/cabinet_s01",
    battery = "loot/simple_kit/battery_cheap_copper",
    medkit = "loot/creature_loot/generic/heroic_tusken_medic_kit",
    hatch = "ship/interior_components/escape_pod_hatch",
}

local function prop(shape, name, nearby)
    return {template = "object/tangible/" .. assert(shapes[shape]) .. ".iff", name = name, nearby = nearby}
end

local function actor(key, name)
    return {actor = key, name = name}
end

return {
    excavation = {
        prop("radio", "Buried Signal Receiver"), prop("tools", "Excavation Tools", true),
        prop("crate", "Exposed Burial Cache"), prop("relic", "Fractured Relic", true),
        prop("chest", "Artifact Transport Case"),
    },
    hunt = {
        prop("bones", "Freshly Gnawed Bones"), prop("bones", "Weathered Kill Remains"),
        prop("skull", "Bones at the Nest"), prop("bones", "Beast's Feeding Ground"),
        prop("skull", "Great Hunt Trophy"),
    },
    hoth = {
        prop("crate", "Cold Weather Supplies"), prop("radio", "Stranded Convoy Beacon"),
        prop("stove", "Field Heater"), prop("cot", "Evacuation Stretcher"),
        prop("radio", "Rescue Transmitter"),
    },
    salvage = {
        prop("radio", "Crash Beacon"), prop("battery", "Exposed Walker Power Cell"),
        actor("engineer", "Battlefield Salvage Engineer"), prop("chest", "Recovered Drive Assembly"),
    },
    guild = {
        prop("map", "Guild Muster Map"), prop("crate", "Stranded Convoy Supplies"),
        prop("lantern", "Perimeter Watch Light"), prop("chest", "Camp Supply Locker"),
    },
    nemesis = {
        prop("ledger", "Courier Dispatch"), prop("map", "Commander's Route Map"),
        prop("radio", "Field Command Uplink"), prop("chest", "Commander's Strongbox"),
    },
    cantina_hunt = {
        prop("ashes", "Rendezvous Campfire"), prop("radio", "Quarry's Field Receiver"),
        prop("chest", "Concealed Cache", true),
    },
    walker_boarding = {
        prop("tools", "Walker Recovery Tools"), actor("shell", "Disabled Walker"),
        prop("crate", "Jettisoned Crew Supplies"), prop("ledger", "Walker's Sealed Orders"),
    },
    convoy_escort = {prop("crate", "Convoy Freight")},
    convoy_raid = {prop("chest", "Smuggled Cargo Cache")},
    beast_experiment = {
        prop("cage", "Broken Specimen Cage"), prop("bones", "Gnawed Bait"),
        actor("captive", "Escaped Experiment"), actor("captive", "Escaped Experiment"),
    },
    beast_rescue = {
        prop("ashes", "Poacher Camp Remains"), prop("crate", "Poacher Supplies"),
        actor("captive", "Captive Creature"), prop("cage", "Rescue Transport Carrier"),
    },
    beast_pack = {prop("bones", "Territory Markings"), prop("skull", "Pack Kill"), prop("bones", "Den Entrance Remains")},
    beast_trial = {prop("stove", "Storm Shelter Heater"), prop("lantern", "Trail Lantern"), prop("cot", "Recovery Cot")},
    boarding = {prop("battery", "Defense Relay Power Cell"), prop("cabinet", "Armory Locker"),
        prop("ledger", "Shipment Manifest"), prop("hatch", "Escape Shuttle Hatch")},
    heist = {prop("chest", "Vault Lock"), prop("cabinet", "Security Weapons Locker"),
        prop("crate", "Cipher Shipment"), prop("hatch", "Service Escape Hatch")},
    challenge = {prop("relic", "Trapped Entry Stone"), prop("cot", "Expedition Stretcher"),
        prop("skull", "Guardian Effigy"), prop("chest", "Expedition Archive")},
    finale = {prop("ledger", "Encoded Bill of Lading"), prop("relic", "Sealed Clan Keystone"),
        prop("skull", "Guardian Shrine"), prop("chest", "Clan Archive")},
    prison_ship = {prop("battery", "Emergency Power Cell"), prop("cage", "Transport Restraints"),
        prop("cabinet", "Security Armory"), prop("medkit", "Prisoner Triage Kit"),
        prop("ledger", "Warden's Orders"), prop("hatch", "Command Shuttle Hatch")},
    siege_foundry = {prop("tools", "Walker Servicing Rig"), prop("battery", "Production Relay"),
        prop("tools", "Fabrication Tools"), prop("cabinet", "Assembly Line Breakers"),
        prop("map", "Commander's Battle Map"), prop("ledger", "Siege Production Archive")},
    treasury_vault = {prop("chest", "Treasury Lock"), prop("cabinet", "Treasury Guard Locker"),
        prop("ledger", "Audit Cipher"), prop("crate", "Lockdown Supplies"),
        prop("chest", "Custodian's Strongbox"), prop("ledger", "Treasury Ledger")},
    subglacial_station = {prop("hatch", "Breached Pressure Hatch"), prop("stove", "Emergency Heater"),
        prop("cage", "Breached Specimen Cage"), prop("ledger", "Frozen Research Logs"),
        prop("cage", "Apex Containment Pen"), prop("radio", "Surface Rescue Transmitter")},
    slaver_citadel = {prop("radio", "Slaver Alarm Relay"), prop("chest", "Enforcers' Pay Chest"),
        prop("cage", "Captive Holding Cage"), prop("cot", "Refuge Stretcher"),
        prop("skull", "Champion's Trophy"), prop("ledger", "Slaver Ledger")},
}
