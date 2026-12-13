-- Register six prototype recipes in the native schematic map. No grants/groups.
local seen = {}
for _, entry in ipairs(schematics) do seen[entry.path] = true end
for _, name in ipairs({"c7_kestrel", "c12_tideglass", "r9_longwatch",
        "r4_stormline", "p3_cinder", "p8_veil"}) do
    local path = "object/draft_schematic/weapon/vlu_" .. name .. ".iff"
    if not seen[path] then
        table.insert(schematics, {path = path})
        seen[path] = true
    end
end
