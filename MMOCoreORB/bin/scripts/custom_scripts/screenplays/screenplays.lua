-- The custom unlock is loaded before the Village compatibility facade so every
-- Jedi manager callback resolves to the centralized state machine.
includeFile("../custom_scripts/screenplays/custom_jedi_unlock_config.lua")
includeFile("../custom_scripts/screenplays/custom_jedi_unlock.lua")
includeFile("../custom_scripts/screenplays/custom_jedi_unlock_world.lua")
includeFile("../custom_scripts/screenplays/glowing.lua")
includeFile("../custom_scripts/screenplays/dungeon/dath_bunker/dath_bunker.lua")
includeFile("../custom_scripts/screenplays/deathBounty.lua")
includeFile("../custom_scripts/screenplays/give_vlu_rifle.lua")
-- StarportWorldBossesScreenPlay intentionally disabled: hostile custom spawns
-- must not be present in cities, starports, or shuttleport areas.
includeFile("../custom_scripts/screenplays/planet_faction_war.lua")
includeFile("../custom_scripts/screenplays/planet_travel_hubs.lua")
includeFile("../custom_scripts/screenplays/poi_hunting_hubs.lua")
-- Nasty House War Zone: ~1000 layered elite/imperial/boss defenders around
-- the Jedi resident's house at 764, 29, -1668 on Lok.
includeFile("../custom_scripts/screenplays/lok_house_war_zone.lua")
