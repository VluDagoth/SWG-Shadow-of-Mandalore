-- Conversations
includeFile("conversations.lua")

-- Dress Groups - Must be loaded before mobiles
includeFile("dressgroup/serverobjects.lua") 

-- Equipment outfits must also be registered before creature templates can
-- reference them.  This is especially important for faction-base defenders,
-- which can be spawned as soon as their owning building enters a zone.
includeFile("outfits/serverobjects.lua")

-- Creatures
includeFile("corellia/serverobjects.lua")
includeFile("dantooine/serverobjects.lua")
includeFile("dathomir/serverobjects.lua")
includeFile("endor/serverobjects.lua")
includeFile("event/serverobjects.lua")
-- These invasion elites live in the legacy custom-content tree, which is not
-- reached by this repository's active mobile loader.  Register them explicitly
-- alongside the event mobiles so the invasion screenplay receives valid CRCs.
includeFile("custom_content/mobile/outer_rim_black_sun_elite.lua")
includeFile("custom_content/mobile/outer_rim_death_watch_elite.lua")
includeFile("herald/serverobjects.lua")
includeFile("lok/serverobjects.lua")
includeFile("misc/serverobjects.lua")
includeFile("naboo/serverobjects.lua")
includeFile("pet/serverobjects.lua")
includeFile("quest/serverobjects.lua")
includeFile("rori/serverobjects.lua")
includeFile("space/serverobjects.lua")
includeFile("talus/serverobjects.lua")
includeFile("taanab/serverobjects.lua")
includeFile("hutta/vlu_surface.lua")
includeFile("hutta/gardulla_the_hutt.lua")
includeFile("hutta/hutt_battle_droid.lua")
includeFile("hutta/hutt_commoner.lua")
includeFile("hutta/zirta_the_hutt.lua")
includeFile("custom_content/mobile/dengar.lua")
includeFile("tatooine/serverobjects.lua")
includeFile("thug/serverobjects.lua")
includeFile("townsperson/serverobjects.lua")
includeFile("tutorial/serverobjects.lua")
includeFile("yavin4/serverobjects.lua")

includeFile("faction/serverobjects.lua")
includeFile("dungeon/serverobjects.lua")
includeFile("faction_pet/serverobjects.lua")

-- Weapons
includeFile("planet_frontier_mobiles.lua")
includeFile("hoth/vlu_wilderness.lua")
includeFile("spawn/vlu_frontier_data.lua")
includeFile("weapon/serverobjects.lua") 

-- Spawn Groups
includeFile("spawn/serverobjects.lua")

-- Trainer
includeFile("trainer/serverobjects.lua")

-- Mission
includeFile("mission/serverobjects.lua")

-- Lairs
includeFile("lair/serverobjects.lua")

--Aftermath
includeFile("aftermath/serverobjects.lua")

--Merchants
includeFile("merchants/serverobjects.lua")

--World Boss
includeFile("worldboss/serverobjects.lua")

-- Custom content - Loads last to allow for overrides
includeFile("faction/independent_recruiters.lua")
includeFile("../custom_scripts/mobile/serverobjects.lua")
includeFile("vlu_exar_serverobjects.lua")
includeFile("mandalore/death_watch_wilderness.lua")
includeFile("mandalore/rift.lua")
includeFile("vlu_beast_hunts.lua")
includeFile("vlu_hunter_contracts.lua")
includeFile("vlu_adventure_mobiles.lua")
includeFile("vlu_planetary_legends.lua")
includeFile("vlu_open_world_battles.lua")

includeFile("vlu_landmark_defenders.lua")
includeFile("vlu_rare_boss_hunts.lua")
includeFile("vlu_frontier_worlds.lua")
includeFile("spawn/vlu_three_world_packs.lua")
includeFile("moraband/serverobjects.lua")

includeFile("vlu_encounter_combatants.lua")

includeFile("vlu_bunker_combatants.lua")

includeFile("kaas/creatures/chiss_hunter_herald.lua")
includeFile("kaas/creatures/chiss_hunter_herald_cave.lua")
includeFile("kaas/creatures/cyborg_engineer_trigger.lua")
includeFile("kaas/creatures/insane_vitiate_cultist.lua")
includeFile("kaas/creatures/kaas_battle_droid.lua")
includeFile("kaas/creatures/kaas_droideka.lua")
includeFile("kaas/creatures/kaas_gundark.lua")
includeFile("kaas/creatures/kaas_mailoc.lua")
includeFile("kaas/creatures/kaas_s_battle_droid.lua")
includeFile("kaas/creatures/kaas_sleen.lua")
includeFile("kaas/creatures/kaas_vine_cat.lua")
includeFile("kaas/creatures/kaas_ysalamiri.lua")
includeFile("kaas/creatures/kell_dragon.lua")
includeFile("kaas/creatures/nanite_infected_human_cyborg.lua")
includeFile("kaas/creatures/nanite_infected_human_cyborg_alt.lua")
includeFile("kaas/creatures/nanite_reanimated_clone_trooper.lua")
includeFile("kaas/creatures/nk_necrosis.lua")
includeFile("kaas/creatures/sith_ghost.lua")
includeFile("kaas/creatures/vitiate.lua")
includeFile("kaas/prophets/anakin_skywalker.lua")
includeFile("kaas/prophets/at_st_prophets.lua")
includeFile("kaas/prophets/cin_drallig.lua")
includeFile("kaas/prophets/clone_trooper_501st.lua")
includeFile("kaas/prophets/herald_of_the_prophets.lua")
includeFile("kaas/prophets/prophet_cronal.lua")
includeFile("kaas/prophets/prophet_kadann.lua")
includeFile("kaas/prophets/stormtrooper_prophets.lua")
includeFile("lothal/blue.lua")
includeFile("lothal/loth_bat.lua")
includeFile("lothal/loth_cat.lua")
includeFile("lothal/loth_rat.lua")
includeFile("lothal/loth_wolf.lua")
includeFile("lothal/oowroora.lua")
includeFile("lothal/ryder_azadi.lua")
includeFile("lothal/sabercat.lua")
includeFile("lothal/theme_park_lothal_escort.lua")
includeFile("lothal/theme_park_lothal_general.lua")
includeFile("custom-dlswg/borda_the_hutt.lua")
includeFile("custom-dlswg/coruscant_security.lua")
includeFile("custom-dlswg/coruscant_security_weak.lua")
includeFile("custom_content/mobile/ahsoka_tano.lua")
includeFile("dungeon/imperial_palace_onlooker.lua")
includeFile("faction/rebel/coruscant_rebel_insurgent.lua")
includeFile("thug/dark_jedi_voice.lua")
includeFile("townsperson/commoner_child.lua")
includeFile("townsperson/elan_sleazebaggano.lua")
includeFile("townsperson/hera_syndulla.lua")
includeFile("townsperson/hermione_bagwa.lua")
includeFile("townsperson/sabine_wren.lua")
includeFile("trainer/trainer_armorweaver.lua")
includeFile("misc/coruscantracecoordinator.lua")

includeFile("tatooine/hondo_send_teleporter.lua")

includeFile("three_worlds/serverobjects.lua")

includeFile("lothal_field_quests.lua")
includeFile("ground_wilderness/weapons.lua")
includeFile("ground_wilderness/creatures.lua")
includeFile("settlement_residents.lua")
includeFile("vlu_carbine_range.lua")
