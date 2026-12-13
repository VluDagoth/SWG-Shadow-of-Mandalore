-- Additive native schematic map registration; not a player grant.
local paths = {
    "object/draft_schematic/weapon/vlu_p21_emberwheel.iff",
    "object/draft_schematic/weapon/vlu_r31_ironstorm.iff",
    "object/draft_schematic/weapon/vlu_c21_copperhead.iff",
    "object/draft_schematic/weapon/vlu_r32_verdant.iff",
    "object/draft_schematic/weapon/vlu_r33_horizon.iff",
    "object/draft_schematic/weapon/vlu_c22_deepcurrent.iff",
    "object/draft_schematic/weapon/vlu_r34_aeon.iff",
    "object/draft_schematic/weapon/vlu_c23_forgeguard.iff",
    "object/draft_schematic/weapon/vlu_p22_arclight.iff",
    "object/draft_schematic/weapon/vlu_p23_amberfall.iff",
    "object/draft_schematic/weapon/vlu_p24_ashlock.iff",
    "object/draft_schematic/weapon/vlu_c24_rampart.iff",
    "object/draft_schematic/weapon/vlu_p25_ioncrest.iff",
    "object/draft_schematic/weapon/vlu_p26_gildedstar.iff",
    "object/draft_schematic/weapon/vlu_r35_nighttide.iff",
}
local present = {}
for _, row in ipairs(schematics) do present[row.path] = true end
for _, path in ipairs(paths) do
    if not present[path] then table.insert(schematics, {path=path}); present[path]=true end
end
