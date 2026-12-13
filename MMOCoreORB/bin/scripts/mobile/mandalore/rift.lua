-- Local variants keep the original animation, equipment and loot definitions.
local function variant(key, name, parent, leader)
    local health = leader and 3200000 or 1250000
    local actor = parent:new {
        objectName="", customName=name, randomNameTag=false, conversationTemplate="",
        socialGroup="", faction="", tamingChance=0, level=leader and 400 or 350,
        baseHAM=health, baseHAMmax=health, chanceHit=4, armor=3,
        damageMin=leader and 11000 or 6500, damageMax=leader and 16500 or 9500,
        resists={75,75,75,65,75,70,70,75,65}, baseXp=leader and 28000 or 20000,
        pvpBitmask=ATTACKABLE, optionsBitmask=AIENABLED, creatureBitmask=KILLER,
    }
    CreatureTemplates:addCreatureTemplate(actor, "vlu_rift_"..key)
end

variant("bralor", "Bralor Claim Marshal", death_watch_bloodguard, true)
variant("pyke", "Pyke Ore Runner", spice_collective_heavy_guard)
variant("drill_droid", "Reclaimed Pit Sentry", death_watch_s_battle_droid)
variant("carid", "Carid Signal Keeper", death_watch_ghost, true)
variant("scout", "Carid Ridge Scout", mercenary_aggro)
variant("mythosaur", "Chalkjaw, the False Mythosaur", giant_kimogila, true)
variant("graul", "Scree Graul", graul_mauler)
variant("narglatch", "Ridge Narglatch", narglatch_hunter)
variant("baz", "Marrow Baz Nitch", giant_baz_nitch)
variant("taung", "Keeper of the Taung Oaths", death_watch_overlord, true)
variant("warden", "Taung Shrine Warden", death_watch_wraith)
variant("dexton", "Dexton Skull Hunter", bounty_hunter)
variant("collector", "Shadow Collective Wreckmaster", spice_collective_foreman, true)
variant("slicer", "Shadow Collective Code Thief", brigand_assassin)
variant("rancor", "Chain-Scarred Rancor", rancor)
variant("vizsla", "Vizsla Iron Factor", death_watch_overlord, true)
variant("loyalist", "Vizsla Foundry Loyalist", death_watch_bloodguard)
