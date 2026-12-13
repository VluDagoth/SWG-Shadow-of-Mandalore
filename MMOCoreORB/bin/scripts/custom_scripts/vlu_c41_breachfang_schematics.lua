-- Native lookup registration only; acquisition remains in the exact Chip-only helper.
local path = "object/draft_schematic/weapon/vlu_c41_breachfang.iff"
local present = false
for _, row in ipairs(schematics) do
    if row.path == path then present = true; break end
end
if not present then table.insert(schematics, {path = path}) end
