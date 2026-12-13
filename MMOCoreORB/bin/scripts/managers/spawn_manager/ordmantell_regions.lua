require("scripts.managers.spawn_manager.regions")

ordmantell_regions = {
    {"landing", 830, -1220, {CIRCLE, 220}, NOSPAWNAREA + NOBUILDZONEAREA},
    {"missing_manifest", 1150, 2020, {CIRCLE, 80}, NOBUILDZONEAREA},
    {"breakers_cut", -2780, 1420, {CIRCLE, 80}, NOBUILDZONEAREA},
    {"rustwater_beacon", 3360, -3040, {CIRCLE, 80}, NOBUILDZONEAREA},
    {"wilderness", 0, 0, {CIRCLE, -1}, SPAWNAREA + WORLDSPAWNAREA, {"vlu_ordmantell_wilds"}, 24},
}
