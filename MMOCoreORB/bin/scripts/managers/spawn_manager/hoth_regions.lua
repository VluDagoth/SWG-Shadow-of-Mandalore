-- Hoth's native dynamic placement preserves city, water and collision checks.
require("scripts.managers.spawn_manager.regions")

hoth_regions = {
	{"echo_base", -5100, 5100, {CIRCLE, 2000}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"scavenger_outpost", 0, -2000, {CIRCLE, 400}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"hutt_war_world_spawner", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"hoth_hutt_war", "global_rare_mobs"}, 64},
	{"hoth_wilderness", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"vlu_hoth_wilderness"}, 12},
}
