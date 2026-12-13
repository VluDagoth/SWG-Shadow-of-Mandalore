-- Neutral-hostile copies used only by destroy missions. The shared originals
-- retain their custom factions for wilderness faction-war camps and other uses.

mission_black_sun_assassin = black_sun_assassin:new { faction = "" }
mission_black_sun_guard = black_sun_guard:new { faction = "" }
mission_black_sun_henchman = black_sun_henchman:new { faction = "" }
mission_black_sun_thug = black_sun_thug:new { faction = "" }

mission_death_watch_bloodguard = death_watch_bloodguard:new { faction = "" }
mission_death_watch_ghost = death_watch_ghost:new { faction = "" }
mission_death_watch_wraith = death_watch_wraith:new { faction = "" }
mission_death_watch_s_battle_droid = death_watch_s_battle_droid:new { faction = "" }

CreatureTemplates:addCreatureTemplate(mission_black_sun_assassin, "mission_black_sun_assassin")
CreatureTemplates:addCreatureTemplate(mission_black_sun_guard, "mission_black_sun_guard")
CreatureTemplates:addCreatureTemplate(mission_black_sun_henchman, "mission_black_sun_henchman")
CreatureTemplates:addCreatureTemplate(mission_black_sun_thug, "mission_black_sun_thug")

CreatureTemplates:addCreatureTemplate(mission_death_watch_bloodguard, "mission_death_watch_bloodguard")
CreatureTemplates:addCreatureTemplate(mission_death_watch_ghost, "mission_death_watch_ghost")
CreatureTemplates:addCreatureTemplate(mission_death_watch_wraith, "mission_death_watch_wraith")
CreatureTemplates:addCreatureTemplate(mission_death_watch_s_battle_droid, "mission_death_watch_s_battle_droid")
