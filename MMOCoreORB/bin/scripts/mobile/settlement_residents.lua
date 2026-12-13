local function resident(key, name, model)
    CreatureTemplates:addCreatureTemplate(commoner:new {
        customName = name, randomNameType = 0, randomNameTag = false,
        templates = {model}, pvpBitmask = NONE, creatureBitmask = NONE,
        optionsBitmask = INVULNERABLE + CONVERSABLE + INTERESTING,
        conversationTemplate = "vlu_settlement_" .. key
    }, "vlu_settlement_" .. key)
end

resident("jo", "Surveyor Jo Kelsev", "object/mobile/som/miner_hens.iff")
resident("ortha", "Ortha Ledox", "object/mobile/ep3/ep3_ortha_ledox.iff")
resident("ikvizi", "Ikvizi", "object/mobile/ep3/ep3_clone_relics_geonosian_ikvizi.iff")
resident("ovarra", "Elder Ovarra", "object/mobile/ep3/ep3_clone_relics_ovarra.iff")
resident("chewbacca", "Chewbacca", "object/mobile/chewbacca.iff")
resident("vryyyr", "Vryyyr", "object/mobile/ep3/ep3_carl_mosik.iff")
resident("shaey", "Shaey Kayr", "object/mobile/dressed_ep3_forest_npc_greeter.iff")
resident("chief", "Chief Kerritamba", "object/mobile/dressed_chief_kerritamba.iff")
resident("servant", "Lorn's Servant", "object/mobile/battle_droid.iff")
resident("lorn", "Treun Lorn", "object/mobile/dressed_treun_lorn.iff")

for i=1,4 do
    resident("lift"..i, "Wookiee tree guide", "object/mobile/ep3/ep3_forlorn_wookiee_01.iff")
end

includeFile("settlement_population/blackguard.lua")
includeFile("settlement_population/blackguard_elite.lua")
includeFile("settlement_population/blackguard_wilder.lua")
includeFile("settlement_population/boss_uruli.lua")
includeFile("settlement_population/col_narl.lua")
includeFile("settlement_population/coyn_captain.lua")
includeFile("settlement_population/coyn_commander.lua")
includeFile("settlement_population/coyn_commando.lua")
includeFile("settlement_population/coyn_shock.lua")
includeFile("settlement_population/coyn_trooper.lua")
includeFile("settlement_population/deathsting.lua")
includeFile("settlement_population/foreman_nurfa.lua")
includeFile("settlement_population/lislot_bloodscar.lua")
includeFile("settlement_population/miner_foreman_on_strike.lua")
includeFile("settlement_population/miner_on_strike.lua")
includeFile("settlement_population/must_salvage_bandit_01.lua")
includeFile("settlement_population/mustafarian_m_01.lua")
includeFile("settlement_population/sansii.lua")
includeFile("settlement_population/scavenger.lua")
includeFile("settlement_population/som_mustafarian_phantom_bandit.lua")
includeFile("settlement_population/storm_lord.lua")
includeFile("settlement_population/storm_lord_guard.lua")
includeFile("settlement_population/storm_lord_minion.lua")
includeFile("settlement_population/storm_lord_zealot.lua")
includeFile("settlement_population/treasure_hunter_guard.lua")
includeFile("settlement_population/treasure_hunter_merc.lua")
includeFile("settlement_population/treasure_hunter_protector.lua")
includeFile("settlement_population/vansk_blackguard.lua")
