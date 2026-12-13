-- Compatibility identities for supply-crate pools. Each uses an existing Vlu
-- definition with identical non-label loot fields. No extra drop weights.
local aliases = {
    {"goggles_g01", "vlu_exar_goggles_s01"},
    {"goggles_g02", "vlu_exar_goggles_s02"},
    {"goggles_g03", "vlu_exar_goggles_s03"},
    {"goggles_g04", "vlu_exar_goggles_s04"},
    {"goggles_g05", "vlu_exar_goggles_s05"},
    {"goggles_g06", "vlu_exar_goggles_s06"},
    {"decorative_bas_relief", "vlu_tarkin_decorative_bas_relief"},
    {"decorative_chon_bust", "vlu_tarkin_decorative_chon_bust"},
    {"decorative_computer_console_01", "vlu_tarkin_decorative_computer_console_01"},
    {"decorative_display_case_01", "vlu_tarkin_decorative_display_case_01"},
    {"decorative_display_case_02", "vlu_tarkin_decorative_display_case_02"},
    {"decorative_dooku_bust", "vlu_tarkin_decorative_dooku_bust"},
    {"vehicle1", "vlu_vehicle_deed_a1_deluxe_floater"},
    {"vehicle3", "vlu_vehicle_deed_barc_speeder_imperial"},
    {"vehicle4", "vlu_vehicle_deed_barc_speeder_rebel"},
    {"vehicle5", "vlu_vehicle_deed_basilisk_war_droid"},
    {"vehicle6", "vlu_vehicle_deed_flare_s_swoop"},
    {"vehicle8", "vlu_vehicle_deed_landspeeder_ab1"},
    {"vehicle9", "vlu_vehicle_deed_landspeeder_desert_skiff"},
    {"vehicle10", "vlu_vehicle_deed_landspeeder_lava_skiff"},
    {"vehicle11", "vlu_vehicle_deed_landspeeder_usv5"},
    {"vehicle12", "vlu_vehicle_deed_landspeeder_v35"},
    {"vehicle19", "vlu_vehicle_deed_tcg_8_air_speeder"},
    {"vehicle20", "vlu_vehicle_deed_mechno_chair"},
    {"rarevehicle1", "vlu_vehicle_deed_podracer_anakin"},
    {"rarevehicle5", "vlu_vehicle_deed_koro2_speeder"},
    {"rarevehicle6", "vlu_vehicle_deed_pod_racer_ipg_longtail"},
    {"rarevehicle7", "vlu_vehicle_deed_swamp_speeder"},
    {"rarevehicle8", "vlu_vehicle_deed_pod_racer_balta_podracer"},
    {"rarevehicle9", "vlu_vehicle_deed_geonosian_speeder"},
    {"rarevehicle10", "vlu_vehicle_deed_senate_pod"},
    {"rarevehicle11", "vlu_vehicle_deed_air2_swoop_speeder"},
    {"rarevehicle12", "vlu_vehicle_deed_fg_8t8_podracer"},
    {"rarevehicle13", "vlu_vehicle_deed_xj6_air_speeder"},
}
local function copy(value)
    if type(value) ~= "table" then return value end
    local result = {}
    for key, field in pairs(value) do result[key] = copy(field) end
    return result
end
local labels = {
    decorative_bas_relief = "Decorative Bas-Relief",
    decorative_chon_bust = "Chon Bust",
    decorative_computer_console_01 = "Decorative Computer Console",
    decorative_display_case_01 = "Display Case: Narrow",
    decorative_display_case_02 = "Display Case: Wide",
    decorative_dooku_bust = "Count Dooku Bust",
}
for _, row in ipairs(aliases) do
    assert(_G[row[1]] == nil, "Catalogue identity already loaded: " .. row[1])
    assert(type(_G[row[2]]) == "table", "Missing Vlu catalogue anchor: " .. row[2])
    local item = copy(_G[row[2]])
    item.customObjectName = labels[row[1]] or item.customObjectName
    assert(type(item.customObjectName) == "string" and item.customObjectName ~= "", "Missing Vlu display label")
    _G[row[1]] = item
    addLootItemTemplate(row[1], item)
end
