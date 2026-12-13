-- Use the recovered client appearances when a named resident needs a new server factory.
local models = {
    "object/mobile/ep3/ep3_forlorn_wookiee_01.iff",
    "object/mobile/som/miner_hens.iff",
    "object/mobile/ep3/ep3_ortha_ledox.iff",
    "object/mobile/ep3/ep3_clone_relics_geonosian_ikvizi.iff",
    "object/mobile/ep3/ep3_clone_relics_ovarra.iff",
    "object/mobile/chewbacca.iff",
    "object/mobile/ep3/ep3_carl_mosik.iff",
    "object/mobile/dressed_ep3_forest_npc_greeter.iff",
    "object/mobile/dressed_chief_kerritamba.iff",
    "object/mobile/battle_droid.iff",
    "object/mobile/dressed_treun_lorn.iff",
    "object/mobile/dressed_criminal_thug_bothan_female_01.iff",
    "object/mobile/dressed_goon_twk_female_01.iff",
    "object/mobile/dressed_goon_twk_male_01.iff",
    "object/mobile/dressed_mercenary_commander_zab_m.iff",
    "object/mobile/dressed_robber_human_female_01.iff",
    "object/mobile/dressed_robber_twk_female_01.iff",
    "object/mobile/dressed_tatooine_scavenger.iff",
    "object/mobile/dressed_villain_trandoshan_male_01.iff",
    "object/mobile/human_male.iff",
    "object/mobile/som/blackguard.iff",
    "object/mobile/som/blackguard_elite.iff",
    "object/mobile/som/blackguard_wilder.iff",
    "object/mobile/som/col_narl.iff",
    "object/mobile/som/coyn_captain.iff",
    "object/mobile/som/coyn_commander.iff",
    "object/mobile/som/coyn_commando.iff",
    "object/mobile/som/coyn_shock.iff",
    "object/mobile/som/coyn_trooper.iff",
    "object/mobile/som/deathsting.iff",
    "object/mobile/som/lislot_bloodscar.iff",
    "object/mobile/som/must_salvage_bandit_01.iff",
    "object/mobile/som/mustafarian_02.iff",
    "object/mobile/som/mustafarian_m_01.iff",
    "object/mobile/som/mustafarian_m_02.iff",
    "object/mobile/som/sansii.iff",
    "object/mobile/som/som_mustafarian_phantom_bandit.iff",
    "object/mobile/som/storm_lord.iff",
    "object/mobile/som/storm_lord_guard.iff",
    "object/mobile/som/storm_lord_minion.iff",
    "object/mobile/som/storm_lord_touched.iff",
    "object/mobile/som/treasure_hunter_guard.iff",
    "object/mobile/som/treasure_hunter_merc.iff",
    "object/mobile/som/treasure_hunter_protector.iff",
    "object/mobile/som/vansk_blackguard.iff",
}
for _, model in ipairs(models) do
    if not ObjectTemplates[crcString(model)] then
        local client = model:gsub("([^/]+)$", "shared_%1")
        local shared = SharedCreatureObjectTemplate:new {clientTemplateFileName = client}
        ObjectTemplates:addClientTemplate(shared, client)
        ObjectTemplates:addTemplate(shared:new {gameObjectType = 1024}, model)
    end
end

-- The original server paths survive in the encounter tables. Supply the matching
-- native lair and control-device factories when the baseline has no registration.
local function bindVariant(path, parent)
    if ObjectTemplates[crcString(path)] then return end
    local base=assert(ObjectTemplates[crcString(parent)], parent)
    local client=path:gsub("([^/]+)$","shared_%1")
    ObjectTemplates:addTemplate(base:new {clientTemplateFileName=client},path)
end
local lairs={
    blistmok="nest_ground_lg_dark",lava_flea="mound_insect_dark",lava_lizard="nest_ground_lg_dark",
    lava_monster="cave_griffon_dark",mouf="cave_lion_dark",tulrus="nest_ground_lg_dark",
    uller="mound_bramble_light",walluga="mound_bramble_dark",web="nest_tree_lg_dark",xandank="cave_lion_dark"
}
for species,shape in pairs(lairs) do
    local base="object/tangible/lair/base/lair_"
    bindVariant(base..species..".iff",base.."base_"..shape..".iff")
end

-- Field markers use the recovered survey marker models where available.
bindVariant("object/tangible/quest/som_berken_marker_01.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_berken_marker_02.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_berken_marker_03.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_berken_marker_04.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_berken_marker_05.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_burning_marker_01.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_burning_marker_02.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_burning_marker_03.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_burning_marker_04.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_burning_marker_05.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_volcano_marker_01.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_volcano_marker_02.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_volcano_marker_03.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_crystal_marker_01.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_crystal_marker_02.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_crystal_marker_03.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_crystal_marker_04.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_crystal_marker_05.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_mining_marker_01.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_mining_marker_02.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_mining_marker_03.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_mining_marker_04.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_mining_marker_05.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_smoking_marker_01.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_smoking_marker_02.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_smoking_marker_03.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_smoking_marker_04.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_smoking_marker_05.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_tulrus_marker_01.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_tulrus_marker_02.iff","object/tangible/loot/tool/datapad_broken.iff")
bindVariant("object/tangible/quest/som_tulrus_marker_03.iff","object/tangible/loot/tool/datapad_broken.iff")
