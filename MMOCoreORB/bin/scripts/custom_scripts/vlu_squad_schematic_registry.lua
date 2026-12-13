-- Camp-tab field equipment: template definitions alone do not populate the
-- crafting manager. Register every catalogue draft before it builds skill groups.
dofile("scripts/screenplays/vlu_squad_catalogue.lua")

local known = {}
for _,entry in ipairs(schematics) do known[entry.path] = true end

local function register(row)
    local path = VluSquadCatalogue:draft(row.id)
    if not known[path] then
        table.insert(schematics, {path=path})
        known[path] = true
    end
end

for _,row in ipairs(VluSquadCatalogue.bases) do register(row) end
register(VluSquadCatalogue.supply)
