-- Additive native schematic-map registration; acquisition is configured separately.
local paths = {
  "object/draft_schematic/weapon/vlu_p41_splitjaw.iff", "object/draft_schematic/weapon/vlu_p42_hexmaw.iff", "object/draft_schematic/weapon/vlu_p43_thunderclap.iff",
  "object/draft_schematic/weapon/vlu_c42_cyclone.iff", "object/draft_schematic/weapon/vlu_c43_rackhound.iff",
  "object/draft_schematic/weapon/vlu_r41_dreadwake.iff", "object/draft_schematic/weapon/vlu_r42_tempest.iff", "object/draft_schematic/weapon/vlu_r43_ironclap.iff",
}
local present = {}
for _, row in ipairs(schematics) do present[row.path] = true end
for _, path in ipairs(paths) do if not present[path] then table.insert(schematics, {path=path}); present[path]=true end end
