-- Add the Laser Eraser draft to the native schematic map without duplicating it.
local path = "object/draft_schematic/weapon/vlu_laser_eraser.iff"
local present = false
for _, row in ipairs(schematics) do
	if (row.path == path) then present = true break end
end
if (not present) then table.insert(schematics, {path=path}) end
