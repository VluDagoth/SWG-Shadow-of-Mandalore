-- Load the existing Crusader drafts before native schematic groups are built.
-- Permanent grants remain in craftArmorPersonalGroupF; no login reward script.
local seen = {}
for _, entry in ipairs(schematics) do seen[entry.path] = true end
local pieces = {"belt", "bicep_l", "bicep_r", "boots", "bracer_l", "bracer_r",
    "chest_plate", "gloves", "helmet", "leggings"}
for _, variant in ipairs({"rebel", "imperial"}) do
    for _, piece in ipairs(pieces) do
        local path = "object/draft_schematic/armor/armor_appearance_mandalorian_" .. variant .. "_" .. piece .. ".iff"
        if not seen[path] then
            table.insert(schematics, {path = path})
            seen[path] = true
        end
    end
end
