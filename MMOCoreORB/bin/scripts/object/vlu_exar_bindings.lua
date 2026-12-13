-- Narrow activation of existing encounter bindings; original source/attribution retained.
if ObjectTemplates[crcString("object/mobile/exar_kun.iff")] == nil then
    if object_mobile_shared_exar_kun == nil then
object_mobile_shared_exar_kun = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun, "object/mobile/shared_exar_kun.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun.lua")
end

if ObjectTemplates[crcString("object/mobile/exar_kun_caretaker.iff")] == nil then
    if object_mobile_shared_exar_kun_caretaker == nil then
object_mobile_shared_exar_kun_caretaker = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun_caretaker.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun_caretaker, "object/mobile/shared_exar_kun_caretaker.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun_caretaker.lua")
end

if ObjectTemplates[crcString("object/mobile/exar_kun_cultist.iff")] == nil then
    if object_mobile_shared_exar_kun_cultist == nil then
object_mobile_shared_exar_kun_cultist = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun_cultist.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun_cultist, "object/mobile/shared_exar_kun_cultist.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun_cultist.lua")
end

if ObjectTemplates[crcString("object/mobile/exar_kun_fist_of_hate.iff")] == nil then
    if object_mobile_shared_exar_kun_fist_of_hate == nil then
object_mobile_shared_exar_kun_fist_of_hate = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun_fist_of_hate.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun_fist_of_hate, "object/mobile/shared_exar_kun_fist_of_hate.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun_fist_of_hate.lua")
end

if ObjectTemplates[crcString("object/mobile/exar_kun_minder.iff")] == nil then
    if object_mobile_shared_exar_kun_minder == nil then
object_mobile_shared_exar_kun_minder = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun_minder.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun_minder, "object/mobile/shared_exar_kun_minder.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun_minder.lua")
end

if ObjectTemplates[crcString("object/mobile/exar_kun_open_hand.iff")] == nil then
    if object_mobile_shared_exar_kun_open_hand == nil then
object_mobile_shared_exar_kun_open_hand = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun_open_hand.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun_open_hand, "object/mobile/shared_exar_kun_open_hand.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun_open_hand.lua")
end

if ObjectTemplates[crcString("object/mobile/exar_kun_warrior.iff")] == nil then
    if object_mobile_shared_exar_kun_warrior == nil then
object_mobile_shared_exar_kun_warrior = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun_warrior.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun_warrior, "object/mobile/shared_exar_kun_warrior.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun_warrior.lua")
end

if ObjectTemplates[crcString("object/mobile/exar_kun_warrior_f.iff")] == nil then
    if object_mobile_shared_exar_kun_warrior_f == nil then
object_mobile_shared_exar_kun_warrior_f = SharedCreatureObjectTemplate:new {
	clientTemplateFileName = "object/mobile/shared_exar_kun_warrior_f.iff"
}
ObjectTemplates:addClientTemplate(object_mobile_shared_exar_kun_warrior_f, "object/mobile/shared_exar_kun_warrior_f.iff")
    end
    includeFile("custom_content/mobile/vf_Done/exar_kun_warrior_f.lua")
end

if ObjectTemplates[crcString("object/tangible/collection/reward/col_reward_hoth_meteorite_geode.iff")] == nil then
    if object_tangible_collection_reward_shared_col_reward_hoth_meteorite_geode == nil then
object_tangible_collection_reward_shared_col_reward_hoth_meteorite_geode = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/collection/reward/shared_col_reward_hoth_meteorite_geode.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_collection_reward_shared_col_reward_hoth_meteorite_geode, "object/tangible/collection/reward/shared_col_reward_hoth_meteorite_geode.iff")
    end
    includeFile("custom_content/tangible/collection/reward/col_reward_hoth_meteorite_geode.lua")
end

if ObjectTemplates[crcString("object/tangible/collection/reward/target_reticule_goggles.iff")] == nil then
    if object_tangible_collection_reward_shared_target_reticule_goggles == nil then
object_tangible_collection_reward_shared_target_reticule_goggles = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/collection/reward/shared_target_reticule_goggles.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_collection_reward_shared_target_reticule_goggles, "object/tangible/collection/reward/shared_target_reticule_goggles.iff")
    end
    includeFile("custom_content/tangible/collection/reward/target_reticule_goggles.lua")
end

if ObjectTemplates[crcString("object/tangible/door/exar_kun_door_s1.iff")] == nil then
    if object_tangible_door_shared_exar_kun_door_s1 == nil then
object_tangible_door_shared_exar_kun_door_s1 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/door/shared_exar_kun_door_s1.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_door_shared_exar_kun_door_s1, "object/tangible/door/shared_exar_kun_door_s1.iff")
    end
    includeFile("custom_content/tangible/door/exar_kun_door_s1.lua")
end

if ObjectTemplates[crcString("object/tangible/furniture/tatooine/uber_aurila_crystal.iff")] == nil then
    if object_tangible_furniture_tatooine_shared_uber_aurila_crystal == nil then
object_tangible_furniture_tatooine_shared_uber_aurila_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/furniture/tatooine/shared_uber_aurila_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_furniture_tatooine_shared_uber_aurila_crystal, "object/tangible/furniture/tatooine/shared_uber_aurila_crystal.iff")
    end
    includeFile("custom_content/tangible/furniture/tatooine/uber_aurila_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/furniture/tatooine/uber_aurilia_obelisk.iff")] == nil then
    if object_tangible_furniture_tatooine_shared_uber_aurilia_obelisk == nil then
object_tangible_furniture_tatooine_shared_uber_aurilia_obelisk = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/furniture/tatooine/shared_uber_aurilia_obelisk.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_furniture_tatooine_shared_uber_aurilia_obelisk, "object/tangible/furniture/tatooine/shared_uber_aurilia_obelisk.iff")
    end
    includeFile("custom_content/tangible/furniture/tatooine/uber_aurilia_obelisk.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/bondar_crystal.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_bondar_crystal == nil then
object_tangible_loot_creature_loot_collections_shared_bondar_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_bondar_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_bondar_crystal, "object/tangible/loot/creature_loot/collections/shared_bondar_crystal.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/bondar_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_001.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_001 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_001 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_001.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_001, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_001.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_001.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_002.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_002 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_002 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_002.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_002, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_002.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_002.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_003.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_003 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_003 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_003.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_003, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_003.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_003.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_004.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_004 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_004 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_004.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_004, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_004.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_004.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_005.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_005 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_005 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_005.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_005, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_005.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_005.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_006.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_006 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_006 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_006.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_006, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_006.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_006.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_007.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_007 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_007 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_007.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_007, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_007.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_007.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_008.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_008 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_008 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_008.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_008, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_008.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_008.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_009.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_009 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_009 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_009.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_009, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_009.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_009.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_010.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_010 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_010 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_010.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_010, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_010.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_010.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_011.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_011 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_011 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_011.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_011, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_011.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_011.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_012.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_012 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_012 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_012.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_012, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_012.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_012.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_013.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_013 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_013 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_013.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_013, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_013.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_013.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_014.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_014 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_014 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_014.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_014, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_014.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_014.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/broken_lightsaber_hilt_015.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_015 == nil then
object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_015 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_015.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_broken_lightsaber_hilt_015, "object/tangible/loot/creature_loot/collections/shared_broken_lightsaber_hilt_015.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/broken_lightsaber_hilt_015.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/damind_crystal.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_damind_crystal == nil then
object_tangible_loot_creature_loot_collections_shared_damind_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_damind_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_damind_crystal, "object/tangible/loot/creature_loot/collections/shared_damind_crystal.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/damind_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/eralam_crystal.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_eralam_crystal == nil then
object_tangible_loot_creature_loot_collections_shared_eralam_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_eralam_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_eralam_crystal, "object/tangible/loot/creature_loot/collections/shared_eralam_crystal.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/eralam_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/kasha_crystal.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_kasha_crystal == nil then
object_tangible_loot_creature_loot_collections_shared_kasha_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_kasha_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_kasha_crystal, "object/tangible/loot/creature_loot/collections/shared_kasha_crystal.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/kasha_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/luxum_crystal.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_luxum_crystal == nil then
object_tangible_loot_creature_loot_collections_shared_luxum_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_luxum_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_luxum_crystal, "object/tangible/loot/creature_loot/collections/shared_luxum_crystal.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/luxum_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/treasure_hunter_sith_mask.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_treasure_hunter_sith_mask == nil then
object_tangible_loot_creature_loot_collections_shared_treasure_hunter_sith_mask = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_treasure_hunter_sith_mask.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_treasure_hunter_sith_mask, "object/tangible/loot/creature_loot/collections/shared_treasure_hunter_sith_mask.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/treasure_hunter_sith_mask.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/creature/loot/collections/unknown_shattered_shard_fragment.iff")] == nil then
    if object_tangible_loot_creature_loot_collections_shared_unknown_shattered_shard_fragment == nil then
object_tangible_loot_creature_loot_collections_shared_unknown_shattered_shard_fragment = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/creature_loot/collections/shared_unknown_shattered_shard_fragment.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_creature_loot_collections_shared_unknown_shattered_shard_fragment, "object/tangible/loot/creature_loot/collections/shared_unknown_shattered_shard_fragment.iff")
    end
    includeFile("custom_content/tangible/loot/creature_loot/collections/unknown_shattered_shard_fragment.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/jedi_house_loot_schem.iff")] == nil then
    if object_tangible_loot_loot_schematic_shared_jedi_house_loot_schem == nil then
object_tangible_loot_loot_schematic_shared_jedi_house_loot_schem = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_jedi_house_loot_schem.iff" }
ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_shared_jedi_house_loot_schem, "object/tangible/loot/loot_schematic/shared_jedi_house_loot_schem.iff")
    end
    includeFile("tangible/loot/loot_schematic/jedi_house_loot_schem.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/sith_house_loot_schem.iff")] == nil then
    if object_tangible_loot_loot_schematic_shared_sith_house_loot_schem == nil then
object_tangible_loot_loot_schematic_shared_sith_house_loot_schem = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/loot/loot_schematic/shared_sith_house_loot_schem.iff" }
ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_shared_sith_house_loot_schem, "object/tangible/loot/loot_schematic/shared_sith_house_loot_schem.iff")
    end
    includeFile("tangible/loot/loot_schematic/sith_house_loot_schem.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/mustafar/jedi_relic_01.iff")] == nil then
    if object_tangible_loot_mustafar_shared_jedi_relic_01 == nil then
object_tangible_loot_mustafar_shared_jedi_relic_01 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/mustafar/shared_jedi_relic_01.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_loot_mustafar_shared_jedi_relic_01, "object/tangible/loot/mustafar/shared_jedi_relic_01.iff")
    end
    includeFile("custom_content/tangible/loot/mustafar/jedi_relic_01.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/mustafar/jedi_relic_02.iff")] == nil then
    if object_tangible_loot_mustafar_shared_jedi_relic_02 == nil then
object_tangible_loot_mustafar_shared_jedi_relic_02 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/mustafar/shared_jedi_relic_02.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_loot_mustafar_shared_jedi_relic_02, "object/tangible/loot/mustafar/shared_jedi_relic_02.iff")
    end
    includeFile("custom_content/tangible/loot/mustafar/jedi_relic_02.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/mustafar/jedi_relic_03.iff")] == nil then
    if object_tangible_loot_mustafar_shared_jedi_relic_03 == nil then
object_tangible_loot_mustafar_shared_jedi_relic_03 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/mustafar/shared_jedi_relic_03.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_loot_mustafar_shared_jedi_relic_03, "object/tangible/loot/mustafar/shared_jedi_relic_03.iff")
    end
    includeFile("custom_content/tangible/loot/mustafar/jedi_relic_03.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/mustafar/jedi_statue.iff")] == nil then
    if object_tangible_loot_mustafar_shared_jedi_statue == nil then
object_tangible_loot_mustafar_shared_jedi_statue = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/mustafar/shared_jedi_statue.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_mustafar_shared_jedi_statue, "object/tangible/loot/mustafar/shared_jedi_statue.iff")
    end
    includeFile("custom_content/tangible/loot/mustafar/jedi_statue.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/mustafar/lava_geode.iff")] == nil then
    if object_tangible_loot_mustafar_shared_lava_geode == nil then
object_tangible_loot_mustafar_shared_lava_geode = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/mustafar/shared_lava_geode.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_mustafar_shared_lava_geode, "object/tangible/loot/mustafar/shared_lava_geode.iff")
    end
    includeFile("custom_content/tangible/loot/mustafar/lava_geode.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/mustafar/sith_relic_01.iff")] == nil then
    if object_tangible_loot_mustafar_shared_sith_relic_01 == nil then
object_tangible_loot_mustafar_shared_sith_relic_01 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/mustafar/shared_sith_relic_01.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_mustafar_shared_sith_relic_01, "object/tangible/loot/mustafar/shared_sith_relic_01.iff")
    end
    includeFile("custom_content/tangible/loot/mustafar/sith_relic_01.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/npc/loot/heroic_axkva_min_crystal_s01.iff")] == nil then
    if object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s01 == nil then
object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s01 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/npc_loot/shared_heroic_axkva_min_crystal_s01.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s01, "object/tangible/loot/npc_loot/shared_heroic_axkva_min_crystal_s01.iff")
    end
    includeFile("custom_content/tangible/loot/npc_loot/heroic_axkva_min_crystal_s01.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/npc/loot/heroic_axkva_min_crystal_s02.iff")] == nil then
    if object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s02 == nil then
object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s02 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/npc_loot/shared_heroic_axkva_min_crystal_s02.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s02, "object/tangible/loot/npc_loot/shared_heroic_axkva_min_crystal_s02.iff")
    end
    includeFile("custom_content/tangible/loot/npc_loot/heroic_axkva_min_crystal_s02.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/npc/loot/heroic_axkva_min_crystal_s03.iff")] == nil then
    if object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s03 == nil then
object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s03 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/loot/npc_loot/shared_heroic_axkva_min_crystal_s03.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_loot_npc_loot_shared_heroic_axkva_min_crystal_s03, "object/tangible/loot/npc_loot/shared_heroic_axkva_min_crystal_s03.iff")
    end
    includeFile("custom_content/tangible/loot/npc_loot/heroic_axkva_min_crystal_s03.lua")
end

if ObjectTemplates[crcString("object/tangible/quest/naktra_crystals.iff")] == nil then
    if object_tangible_quest_shared_naktra_crystals == nil then
object_tangible_quest_shared_naktra_crystals = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/quest/shared_naktra_crystals.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_quest_shared_naktra_crystals, "object/tangible/quest/shared_naktra_crystals.iff")
    end
    includeFile("custom_content/tangible/quest/naktra_crystals.lua")
end

if ObjectTemplates[crcString("object/tangible/quest/prof_force_sensitive_crystal.iff")] == nil then
    if object_tangible_quest_shared_prof_force_sensitive_crystal == nil then
object_tangible_quest_shared_prof_force_sensitive_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/quest/shared_prof_force_sensitive_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_quest_shared_prof_force_sensitive_crystal, "object/tangible/quest/shared_prof_force_sensitive_crystal.iff")
    end
    includeFile("custom_content/tangible/quest/prof_force_sensitive_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/quest/r_naktra_crystals.iff")] == nil then
    if object_tangible_quest_shared_r_naktra_crystals == nil then
object_tangible_quest_shared_r_naktra_crystals = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/quest/shared_r_naktra_crystals.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_quest_shared_r_naktra_crystals, "object/tangible/quest/shared_r_naktra_crystals.iff")
    end
    includeFile("custom_content/tangible/quest/r_naktra_crystals.lua")
end

if ObjectTemplates[crcString("object/tangible/quest/som_kenobi_final_force_crystal.iff")] == nil then
    if object_tangible_quest_shared_som_kenobi_final_force_crystal == nil then
object_tangible_quest_shared_som_kenobi_final_force_crystal = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/quest/shared_som_kenobi_final_force_crystal.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_quest_shared_som_kenobi_final_force_crystal, "object/tangible/quest/shared_som_kenobi_final_force_crystal.iff")
    end
    includeFile("custom_content/tangible/quest/som_kenobi_final_force_crystal.lua")
end

if ObjectTemplates[crcString("object/tangible/tcg/series1/vehicle_deed_sith_speeder.iff")] == nil then
    if object_tangible_tcg_series1_shared_vehicle_deed_sith_speeder == nil then
object_tangible_tcg_series1_shared_vehicle_deed_sith_speeder = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/tcg/series1/shared_vehicle_deed_sith_speeder.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_tcg_series1_shared_vehicle_deed_sith_speeder, "object/tangible/tcg/series1/shared_vehicle_deed_sith_speeder.iff")
    end
    includeFile("custom_content/tangible/tcg/series1/vehicle_deed_sith_speeder.lua")
end

if ObjectTemplates[crcString("object/tangible/veteran_reward/emperors_day_goggles.iff")] == nil then
    if object_tangible_veteran_reward_shared_emperors_day_goggles == nil then
object_tangible_veteran_reward_shared_emperors_day_goggles = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/veteran_reward/shared_emperors_day_goggles.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_veteran_reward_shared_emperors_day_goggles, "object/tangible/veteran_reward/shared_emperors_day_goggles.iff")
    end
    includeFile("custom_content/tangible/veteran_reward/emperors_day_goggles.lua")
end
if ObjectTemplates[crcString("object/tangible/component/weapon/lightsaber/lightsaber_unstable_crystal_pack.iff")] == nil then
    if object_tangible_component_weapon_lightsaber_shared_lightsaber_unstable_crystal_pack == nil then
object_tangible_component_weapon_lightsaber_shared_lightsaber_unstable_crystal_pack = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/component/weapon/lightsaber/shared_lightsaber_unstable_crystal_pack.iff" }
ObjectTemplates:addClientTemplate(object_tangible_component_weapon_lightsaber_shared_lightsaber_unstable_crystal_pack, "object/tangible/component/weapon/lightsaber/shared_lightsaber_unstable_crystal_pack.iff")
    end
    includeFile("tangible/component/weapon/lightsaber/lightsaber_unstable_crystal_pack.lua")
end

if ObjectTemplates[crcString("object/tangible/deed/player_house_deed/jedi_house_deed.iff")] == nil then
    if object_tangible_deed_player_house_deed_shared_jedi_house_deed == nil then
object_tangible_deed_player_house_deed_shared_jedi_house_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/player_house_deed/shared_jedi_house_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_player_house_deed_shared_jedi_house_deed, "object/tangible/deed/player_house_deed/shared_jedi_house_deed.iff")
    end
    includeFile("tangible/deed/player_house_deed/jedi_house_deed.lua")
end

if ObjectTemplates[crcString("object/tangible/deed/player_house_deed/sith_house_deed.iff")] == nil then
    if object_tangible_deed_player_house_deed_shared_sith_house_deed == nil then
object_tangible_deed_player_house_deed_shared_sith_house_deed = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/deed/player_house_deed/shared_sith_house_deed.iff" }
ObjectTemplates:addClientTemplate(object_tangible_deed_player_house_deed_shared_sith_house_deed, "object/tangible/deed/player_house_deed/shared_sith_house_deed.iff")
    end
    includeFile("tangible/deed/player_house_deed/sith_house_deed.lua")
end

if ObjectTemplates[crcString("object/tangible/furniture/all/frn_all_heroic_exar_brazier_01.iff")] == nil then
    if object_tangible_furniture_all_shared_frn_all_heroic_exar_brazier_01 == nil then
object_tangible_furniture_all_shared_frn_all_heroic_exar_brazier_01 = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/furniture/all/frn_all_heroic_exar_brazier_01.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_furniture_all_shared_frn_all_heroic_exar_brazier_01, "object/tangible/furniture/all/frn_all_heroic_exar_brazier_01.iff")
    end
    includeFile("custom_content/tangible/furniture/all/frn_all_heroic_exar_brazier_01.lua")
end

if ObjectTemplates[crcString("object/tangible/furniture/all/frn_all_heroic_exar_coffee_table.iff")] == nil then
    if object_tangible_furniture_all_shared_frn_all_heroic_exar_coffee_table == nil then
object_tangible_furniture_all_shared_frn_all_heroic_exar_coffee_table = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/furniture/all/frn_all_heroic_exar_coffee_table.iff"
}

ObjectTemplates:addClientTemplate(object_tangible_furniture_all_shared_frn_all_heroic_exar_coffee_table, "object/tangible/furniture/all/frn_all_heroic_exar_coffee_table.iff")
    end
    includeFile("custom_content/tangible/furniture/all/frn_all_heroic_exar_coffee_table.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/structure/jedi_house_schem.iff")] == nil then
    if object_draft_schematic_structure_shared_jedi_house_schem == nil then
object_draft_schematic_structure_shared_jedi_house_schem = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/structure/shared_jedi_house_schem.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_structure_shared_jedi_house_schem, "object/draft_schematic/structure/shared_jedi_house_schem.iff")
    end
    includeFile("draft_schematic/structure/jedi_house_schem.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/lightsaber/lightsaber_one_hand_unstable_gen3_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_one_hand_unstable_gen3_schematic == nil then
object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_one_hand_unstable_gen3_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_one_hand_unstable_gen3_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_one_hand_unstable_gen3_schematic, "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_one_hand_unstable_gen3_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/lightsaber/lightsaber_one_hand_unstable_gen3_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/lightsaber/lightsaber_one_hand_unstable_gen4_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_one_hand_unstable_gen4_schematic == nil then
object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_one_hand_unstable_gen4_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_one_hand_unstable_gen4_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_one_hand_unstable_gen4_schematic, "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_one_hand_unstable_gen4_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/lightsaber/lightsaber_one_hand_unstable_gen4_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/lightsaber/lightsaber_polearm_unstable_gen3_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_polearm_unstable_gen3_schematic == nil then
object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_polearm_unstable_gen3_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_polearm_unstable_gen3_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_polearm_unstable_gen3_schematic, "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_polearm_unstable_gen3_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/lightsaber/lightsaber_polearm_unstable_gen3_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/lightsaber/lightsaber_polearm_unstable_gen4_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_polearm_unstable_gen4_schematic == nil then
object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_polearm_unstable_gen4_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_polearm_unstable_gen4_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_polearm_unstable_gen4_schematic, "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_polearm_unstable_gen4_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/lightsaber/lightsaber_polearm_unstable_gen4_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/lightsaber/lightsaber_two_hand_unstable_gen3_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_two_hand_unstable_gen3_schematic == nil then
object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_two_hand_unstable_gen3_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_two_hand_unstable_gen3_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_two_hand_unstable_gen3_schematic, "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_two_hand_unstable_gen3_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/lightsaber/lightsaber_two_hand_unstable_gen3_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/lightsaber/lightsaber_two_hand_unstable_gen4_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_two_hand_unstable_gen4_schematic == nil then
object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_two_hand_unstable_gen4_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_two_hand_unstable_gen4_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_lightsaber_shared_lightsaber_two_hand_unstable_gen4_schematic, "object/tangible/loot/loot_schematic/lightsaber/shared_lightsaber_two_hand_unstable_gen4_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/lightsaber/lightsaber_two_hand_unstable_gen4_schematic.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/structure/sith_house_schem.iff")] == nil then
    if object_draft_schematic_structure_shared_sith_house_schem == nil then
object_draft_schematic_structure_shared_sith_house_schem = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/structure/shared_sith_house_schem.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_structure_shared_sith_house_schem, "object/draft_schematic/structure/shared_sith_house_schem.iff")
    end
    includeFile("draft_schematic/structure/sith_house_schem.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/weapon_schematic/carbine_kun_massassi_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_weapon_schematic_shared_carbine_kun_massassi_schematic == nil then
object_tangible_loot_loot_schematic_weapon_schematic_shared_carbine_kun_massassi_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/weapon_schematic/shared_carbine_kun_massassi_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_weapon_schematic_shared_carbine_kun_massassi_schematic, "object/tangible/loot/loot_schematic/weapon_schematic/shared_carbine_kun_massassi_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/weapon_schematic/carbine_kun_massassi_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/weapon_schematic/polearm_lance_massassi_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_weapon_schematic_shared_polearm_lance_massassi_schematic == nil then
object_tangible_loot_loot_schematic_weapon_schematic_shared_polearm_lance_massassi_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/weapon_schematic/shared_polearm_lance_massassi_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_weapon_schematic_shared_polearm_lance_massassi_schematic, "object/tangible/loot/loot_schematic/weapon_schematic/shared_polearm_lance_massassi_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/weapon_schematic/polearm_lance_massassi_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/weapon_schematic/rifle_massassi_ink_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_weapon_schematic_shared_rifle_massassi_ink_schematic == nil then
object_tangible_loot_loot_schematic_weapon_schematic_shared_rifle_massassi_ink_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/weapon_schematic/shared_rifle_massassi_ink_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_weapon_schematic_shared_rifle_massassi_ink_schematic, "object/tangible/loot/loot_schematic/weapon_schematic/shared_rifle_massassi_ink_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/weapon_schematic/rifle_massassi_ink_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/weapon_schematic/sword_massassi_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_weapon_schematic_shared_sword_massassi_schematic == nil then
object_tangible_loot_loot_schematic_weapon_schematic_shared_sword_massassi_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/weapon_schematic/shared_sword_massassi_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_weapon_schematic_shared_sword_massassi_schematic, "object/tangible/loot/loot_schematic/weapon_schematic/shared_sword_massassi_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/weapon_schematic/sword_massassi_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/weapon_schematic/two_handed_sword_kun_massassi_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_weapon_schematic_shared_two_handed_sword_kun_massassi_schematic == nil then
object_tangible_loot_loot_schematic_weapon_schematic_shared_two_handed_sword_kun_massassi_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/weapon_schematic/shared_two_handed_sword_kun_massassi_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_weapon_schematic_shared_two_handed_sword_kun_massassi_schematic, "object/tangible/loot/loot_schematic/weapon_schematic/shared_two_handed_sword_kun_massassi_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/weapon_schematic/two_handed_sword_kun_massassi_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/loot/loot_schematic/weapon_schematic/two_handed_sword_sith_schematic.iff")] == nil then
    if object_tangible_loot_loot_schematic_weapon_schematic_shared_two_handed_sword_sith_schematic == nil then
object_tangible_loot_loot_schematic_weapon_schematic_shared_two_handed_sword_sith_schematic = SharedTangibleObjectTemplate:new {
  clientTemplateFileName = "object/tangible/loot/loot_schematic/weapon_schematic/shared_two_handed_sword_sith_schematic.iff"
  
}

ObjectTemplates:addClientTemplate(object_tangible_loot_loot_schematic_weapon_schematic_shared_two_handed_sword_sith_schematic, "object/tangible/loot/loot_schematic/weapon_schematic/shared_two_handed_sword_sith_schematic.iff")
    end
    includeFile("tangible/loot/loot_schematic/weapon_schematic/two_handed_sword_sith_schematic.lua")
end

if ObjectTemplates[crcString("object/tangible/painting/painting_heroic_exar_kun_ultra_rare.iff")] == nil then
    if object_tangible_painting_shared_painting_heroic_exar_kun_ultra_rare == nil then
object_tangible_painting_shared_painting_heroic_exar_kun_ultra_rare = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/painting/shared_painting_heroic_exar_kun_ultra_rare.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_painting_shared_painting_heroic_exar_kun_ultra_rare, "object/tangible/painting/shared_painting_heroic_exar_kun_ultra_rare.iff")
    end
    includeFile("custom_content/tangible/painting/painting_heroic_exar_kun_ultra_rare.lua")
end

if ObjectTemplates[crcString("object/tangible/painting/painting_loot_heroic_exar_kun.iff")] == nil then
    if object_tangible_painting_shared_painting_loot_heroic_exar_kun == nil then
object_tangible_painting_shared_painting_loot_heroic_exar_kun = SharedTangibleObjectTemplate:new {
	clientTemplateFileName = "object/tangible/painting/shared_painting_loot_heroic_exar_kun.iff"
}
ObjectTemplates:addClientTemplate(object_tangible_painting_shared_painting_loot_heroic_exar_kun, "object/tangible/painting/shared_painting_loot_heroic_exar_kun.iff")
    end
    includeFile("custom_content/tangible/painting/painting_loot_heroic_exar_kun.lua")
end

if ObjectTemplates[crcString("object/tangible/wearables/robe/robe_s32.iff")] == nil then
    if object_tangible_wearables_robe_shared_robe_s32 == nil then
object_tangible_wearables_robe_shared_robe_s32 = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/wearables/robe/shared_robe_s32.iff" }
ObjectTemplates:addClientTemplate(object_tangible_wearables_robe_shared_robe_s32, "object/tangible/wearables/robe/shared_robe_s32.iff")
    end
    includeFile("tangible/wearables/robe/robe_s32.lua")
end

if ObjectTemplates[crcString("object/tangible/wearables/robe/robe_s32_h1.iff")] == nil then
    if object_tangible_wearables_robe_shared_robe_s32_h1 == nil then
object_tangible_wearables_robe_shared_robe_s32_h1 = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/wearables/robe/shared_robe_s32_h1.iff" }
ObjectTemplates:addClientTemplate(object_tangible_wearables_robe_shared_robe_s32_h1, "object/tangible/wearables/robe/shared_robe_s32_h1.iff")
    end
    includeFile("tangible/wearables/robe/robe_s32_h1.lua")
end

if ObjectTemplates[crcString("object/tangible/wearables/robe/robe_s33.iff")] == nil then
    if object_tangible_wearables_robe_shared_robe_s33 == nil then
object_tangible_wearables_robe_shared_robe_s33 = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/wearables/robe/shared_robe_s33.iff" }
ObjectTemplates:addClientTemplate(object_tangible_wearables_robe_shared_robe_s33, "object/tangible/wearables/robe/shared_robe_s33.iff")
    end
    includeFile("tangible/wearables/robe/robe_s33.lua")
end

if ObjectTemplates[crcString("object/tangible/wearables/robe/robe_s33_h1.iff")] == nil then
    if object_tangible_wearables_robe_shared_robe_s33_h1 == nil then
object_tangible_wearables_robe_shared_robe_s33_h1 = SharedTangibleObjectTemplate:new { clientTemplateFileName = "object/tangible/wearables/robe/shared_robe_s33_h1.iff" }
ObjectTemplates:addClientTemplate(object_tangible_wearables_robe_shared_robe_s33_h1, "object/tangible/wearables/robe/shared_robe_s33_h1.iff")
    end
    includeFile("tangible/wearables/robe/robe_s33_h1.lua")
end
if ObjectTemplates[crcString("object/building/player/jedi_house.iff")] == nil then
    if object_building_player_shared_jedi_house == nil then
object_building_player_shared_jedi_house = SharedBuildingObjectTemplate:new {
	clientTemplateFileName = "object/building/player/shared_jedi_house.iff"
}
ObjectTemplates:addClientTemplate(object_building_player_shared_jedi_house, "object/building/player/shared_jedi_house.iff")
    end
    includeFile("custom_content/building/player/jedi_house.lua")
end

if ObjectTemplates[crcString("object/building/player/sith_house.iff")] == nil then
    if object_building_player_shared_sith_house == nil then
object_building_player_shared_sith_house = SharedBuildingObjectTemplate:new {
	clientTemplateFileName = "object/building/player/shared_sith_house.iff"
}
ObjectTemplates:addClientTemplate(object_building_player_shared_sith_house, "object/building/player/shared_sith_house.iff")
    end
    includeFile("custom_content/building/player/sith_house.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/weapon/lightsaber/lightsaber_one_hand_unstable_gen3.iff")] == nil then
    if object_draft_schematic_weapon_lightsaber_shared_lightsaber_one_hand_unstable_gen3 == nil then
object_draft_schematic_weapon_lightsaber_shared_lightsaber_one_hand_unstable_gen3 = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/weapon/lightsaber/shared_lightsaber_one_hand_unstable_gen3.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_lightsaber_shared_lightsaber_one_hand_unstable_gen3, "object/draft_schematic/weapon/lightsaber/shared_lightsaber_one_hand_unstable_gen3.iff")
    end
    includeFile("draft_schematic/weapon/lightsaber/lightsaber_one_hand_unstable_gen3.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/weapon/lightsaber/lightsaber_one_hand_unstable_gen4.iff")] == nil then
    if object_draft_schematic_weapon_lightsaber_shared_lightsaber_one_hand_unstable_gen4 == nil then
object_draft_schematic_weapon_lightsaber_shared_lightsaber_one_hand_unstable_gen4 = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/weapon/lightsaber/shared_lightsaber_one_hand_unstable_gen4.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_lightsaber_shared_lightsaber_one_hand_unstable_gen4, "object/draft_schematic/weapon/lightsaber/shared_lightsaber_one_hand_unstable_gen4.iff")
    end
    includeFile("draft_schematic/weapon/lightsaber/lightsaber_one_hand_unstable_gen4.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/weapon/lightsaber/lightsaber_polearm_unstable_gen3.iff")] == nil then
    if object_draft_schematic_weapon_lightsaber_shared_lightsaber_polearm_unstable_gen3 == nil then
object_draft_schematic_weapon_lightsaber_shared_lightsaber_polearm_unstable_gen3 = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/weapon/lightsaber/shared_lightsaber_polearm_unstable_gen3.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_lightsaber_shared_lightsaber_polearm_unstable_gen3, "object/draft_schematic/weapon/lightsaber/shared_lightsaber_polearm_unstable_gen3.iff")
    end
    includeFile("draft_schematic/weapon/lightsaber/lightsaber_polearm_unstable_gen3.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/weapon/lightsaber/lightsaber_polearm_unstable_gen4.iff")] == nil then
    if object_draft_schematic_weapon_lightsaber_shared_lightsaber_polearm_unstable_gen4 == nil then
object_draft_schematic_weapon_lightsaber_shared_lightsaber_polearm_unstable_gen4 = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/weapon/lightsaber/shared_lightsaber_polearm_unstable_gen4.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_lightsaber_shared_lightsaber_polearm_unstable_gen4, "object/draft_schematic/weapon/lightsaber/shared_lightsaber_polearm_unstable_gen4.iff")
    end
    includeFile("draft_schematic/weapon/lightsaber/lightsaber_polearm_unstable_gen4.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/weapon/lightsaber/lightsaber_two_hand_unstable_gen3.iff")] == nil then
    if object_draft_schematic_weapon_lightsaber_shared_lightsaber_two_hand_unstable_gen3 == nil then
object_draft_schematic_weapon_lightsaber_shared_lightsaber_two_hand_unstable_gen3 = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/weapon/lightsaber/shared_lightsaber_two_hand_unstable_gen3.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_lightsaber_shared_lightsaber_two_hand_unstable_gen3, "object/draft_schematic/weapon/lightsaber/shared_lightsaber_two_hand_unstable_gen3.iff")
    end
    includeFile("draft_schematic/weapon/lightsaber/lightsaber_two_hand_unstable_gen3.lua")
end

if ObjectTemplates[crcString("object/draft_schematic/weapon/lightsaber/lightsaber_two_hand_unstable_gen4.iff")] == nil then
    if object_draft_schematic_weapon_lightsaber_shared_lightsaber_two_hand_unstable_gen4 == nil then
object_draft_schematic_weapon_lightsaber_shared_lightsaber_two_hand_unstable_gen4 = SharedDraftSchematicObjectTemplate:new { clientTemplateFileName = "object/draft_schematic/weapon/lightsaber/shared_lightsaber_two_hand_unstable_gen4.iff" }
ObjectTemplates:addClientTemplate(object_draft_schematic_weapon_lightsaber_shared_lightsaber_two_hand_unstable_gen4, "object/draft_schematic/weapon/lightsaber/shared_lightsaber_two_hand_unstable_gen4.iff")
    end
    includeFile("draft_schematic/weapon/lightsaber/lightsaber_two_hand_unstable_gen4.lua")
end
if ObjectTemplates[crcString("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_unstable_gen3.iff")] == nil then
    if object_weapon_melee_sword_crafted_saber_shared_sword_lightsaber_one_handed_unstable_gen3 == nil then
object_weapon_melee_sword_crafted_saber_shared_sword_lightsaber_one_handed_unstable_gen3 = SharedWeaponObjectTemplate:new { clientTemplateFileName = "object/weapon/melee/sword/crafted_saber/shared_sword_lightsaber_one_handed_unstable_gen3.iff" }
ObjectTemplates:addClientTemplate(object_weapon_melee_sword_crafted_saber_shared_sword_lightsaber_one_handed_unstable_gen3, "object/weapon/melee/sword/crafted_saber/shared_sword_lightsaber_one_handed_unstable_gen3.iff")
    end
    includeFile("weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_unstable_gen3.lua")
end

if ObjectTemplates[crcString("object/weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_unstable_gen4.iff")] == nil then
    if object_weapon_melee_sword_crafted_saber_shared_sword_lightsaber_one_handed_unstable_gen4 == nil then
object_weapon_melee_sword_crafted_saber_shared_sword_lightsaber_one_handed_unstable_gen4 = SharedWeaponObjectTemplate:new { clientTemplateFileName = "object/weapon/melee/sword/crafted_saber/shared_sword_lightsaber_one_handed_unstable_gen4.iff" }
ObjectTemplates:addClientTemplate(object_weapon_melee_sword_crafted_saber_shared_sword_lightsaber_one_handed_unstable_gen4, "object/weapon/melee/sword/crafted_saber/shared_sword_lightsaber_one_handed_unstable_gen4.iff")
    end
    includeFile("weapon/melee/sword/crafted_saber/sword_lightsaber_one_handed_unstable_gen4.lua")
end

if ObjectTemplates[crcString("object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_unstable_gen3.iff")] == nil then
    if object_weapon_melee_polearm_crafted_saber_shared_sword_lightsaber_polearm_unstable_gen3 == nil then
object_weapon_melee_polearm_crafted_saber_shared_sword_lightsaber_polearm_unstable_gen3 = SharedWeaponObjectTemplate:new { clientTemplateFileName = "object/weapon/melee/polearm/crafted_saber/shared_sword_lightsaber_polearm_unstable_gen3.iff" }
ObjectTemplates:addClientTemplate(object_weapon_melee_polearm_crafted_saber_shared_sword_lightsaber_polearm_unstable_gen3, "object/weapon/melee/polearm/crafted_saber/shared_sword_lightsaber_polearm_unstable_gen3.iff")
    end
    includeFile("weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_unstable_gen3.lua")
end

if ObjectTemplates[crcString("object/weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_unstable_gen4.iff")] == nil then
    if object_weapon_melee_polearm_crafted_saber_shared_sword_lightsaber_polearm_unstable_gen4 == nil then
object_weapon_melee_polearm_crafted_saber_shared_sword_lightsaber_polearm_unstable_gen4 = SharedWeaponObjectTemplate:new { clientTemplateFileName = "object/weapon/melee/polearm/crafted_saber/shared_sword_lightsaber_polearm_unstable_gen4.iff" }
ObjectTemplates:addClientTemplate(object_weapon_melee_polearm_crafted_saber_shared_sword_lightsaber_polearm_unstable_gen4, "object/weapon/melee/polearm/crafted_saber/shared_sword_lightsaber_polearm_unstable_gen4.iff")
    end
    includeFile("weapon/melee/polearm/crafted_saber/sword_lightsaber_polearm_unstable_gen4.lua")
end

if ObjectTemplates[crcString("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_unstable_gen3.iff")] == nil then
    if object_weapon_melee_2h_sword_crafted_saber_shared_sword_lightsaber_two_handed_unstable_gen3 == nil then
object_weapon_melee_2h_sword_crafted_saber_shared_sword_lightsaber_two_handed_unstable_gen3 = SharedWeaponObjectTemplate:new { clientTemplateFileName = "object/weapon/melee/2h_sword/crafted_saber/shared_sword_lightsaber_two_handed_unstable_gen3.iff" }
ObjectTemplates:addClientTemplate(object_weapon_melee_2h_sword_crafted_saber_shared_sword_lightsaber_two_handed_unstable_gen3, "object/weapon/melee/2h_sword/crafted_saber/shared_sword_lightsaber_two_handed_unstable_gen3.iff")
    end
    includeFile("weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_unstable_gen3.lua")
end

if ObjectTemplates[crcString("object/weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_unstable_gen4.iff")] == nil then
    if object_weapon_melee_2h_sword_crafted_saber_shared_sword_lightsaber_two_handed_unstable_gen4 == nil then
object_weapon_melee_2h_sword_crafted_saber_shared_sword_lightsaber_two_handed_unstable_gen4 = SharedWeaponObjectTemplate:new { clientTemplateFileName = "object/weapon/melee/2h_sword/crafted_saber/shared_sword_lightsaber_two_handed_unstable_gen4.iff" }
ObjectTemplates:addClientTemplate(object_weapon_melee_2h_sword_crafted_saber_shared_sword_lightsaber_two_handed_unstable_gen4, "object/weapon/melee/2h_sword/crafted_saber/shared_sword_lightsaber_two_handed_unstable_gen4.iff")
    end
    includeFile("weapon/melee/2h_sword/crafted_saber/sword_lightsaber_two_handed_unstable_gen4.lua")
end
