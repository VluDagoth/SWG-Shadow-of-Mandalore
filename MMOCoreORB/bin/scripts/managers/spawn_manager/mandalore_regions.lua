-- Mandalore region definitions. City and travel areas are protected from
-- dynamic hostile spawns. Death Watch has a separate 24-pack wilderness pool;
-- the existing Hutt-war and rare pool remains unchanged.
require("scripts.managers.spawn_manager.regions")

mandalore_regions = {
	{"bralsin", -5689, -5034, {CIRCLE, 450}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"keldabe", 1568, -6415, {CIRCLE, 600}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"sundari", 6275, -6211, {CIRCLE, 600}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"norg_bral", -6648, 5583, {CIRCLE, 600}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"enceri", 4713, 7154, {CIRCLE, 500}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"shuror", 1068, 2733, {CIRCLE, 500}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"mythosaur_area", 1857, -1124, {CIRCLE, 800}, NOSPAWNAREA + NOBUILDZONEAREA},
	{"hutt_war_world_spawner", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"mandalore_hutt_war", "global_rare_mobs"}, 64},
	{"death_watch_wilderness", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"mandalore_death_watch_wilderness"}, 24},
	{"frontier_wildlife", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"vlu_mandalore_wildlife"}, 12},
	{"frontier_people", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"vlu_mandalore_people"}, 6},
	{"frontier_rare", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"vlu_mandalore_rare"}, 2},
}
