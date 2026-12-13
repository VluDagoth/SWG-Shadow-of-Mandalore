-- Ship only with the paired Vlu resource-recovery archive. Original geometry,
-- lots, placement restrictions, crafting costs and Master Architect requirement
-- are preserved. Existing buildings and deeds are not rewritten.
for _, identity in ipairs({"jedi_house_loot_deed", "sith_house_loot_deed"}) do
    assert(_G[identity] == nil, "House reward identity already loaded: " .. identity)
    includeFile("custom_loot/items/player_house_deeds/" .. identity .. ".lua")
end
