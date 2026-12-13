#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include "VluLootResourcePolicy.h"

namespace VluLootCratePolicy {
struct Reward { const char* group; int level; };
constexpr std::size_t maximumRewards = 13;
// Server-owned reward plans, preserving existing crate rewards/levels. A client
// supplies only the owned item pointer, never groups, levels or reward counts.
inline std::vector<Reward> rewards(const std::string& path) {
    if (path == "object/tangible/item/loot_crates/base_crate.iff")
        return {{"artifactreward",300}};
    if (path == "object/tangible/item/loot_crates/base_crate_02.iff")
        return {{"lootcollectiontierdiamond",300},{"lootcollectiontierdiamond",300},
            {"lootcollectiontierdiamond",300},{"lootcollectiontierdiamond",300},
            {"lootcollectiontierdiamond",300},{"lootcollectiontierdiamond",300},
            {"clothing_attachments",300},{"armor_attachments",300},
            {"krayt_pearls_flawless",300},{"mokk_elites",300},{"tierthree",300},
            {"rarelootsystem",300},{"tierdiamond",300}};
    if (path == "object/tangible/item/loot_crates/base_crate_03.iff")
        return {{"tiertwo",300},{"tierthree",300},{"tierone",300},{"tierdiamond",300}};
    if (path == "object/tangible/item/rare_loot_chest_1.iff")
        return {{"rarelootsystem",300},{"rarelootsystem",325},{"lootcollectiontierthree",350},
            {"armor_attachments",300},{"clothing_attachments",300}};
    if (path == "object/tangible/item/rare_loot_chest_2.iff")
        return {{"rarelootsystem",350},{"lootcollectiontierthree",400},{"lootcollectiontierdiamond",425},
            {"legendary_comp_group",425},{"boss_rare",425},{"resource_deed_loot",425}};
    if (path == "object/tangible/item/rare_loot_chest_3.iff")
        return {{"lootcollectiontierdiamond",500},{"lootcollectiontierdiamond",525},{"legendary_comp_group",550},
            {"boss_rare",550},{"g_rifle_t21_legendary",550},{"g_pistol_fwg5_legendary",550},
            {"g_baton_stun_legendary",550},{"g_lance_nightsister_legendary",550},
            {"resource_deed_loot",550},{"resource_crate_loot",550}};
    if (path == "object/tangible/loot/lewt_chests/lewt_chest_common.iff")
        return {{"rarelootsystem",250},{"rarelootsystem",275},{"rarelootsystem",300},
            {"resource_crate_loot",300},{"resource_deed_loot",350}};
    if (path == "object/tangible/loot/lewt_chests/lewt_chest_rare.iff")
        return {{"rarelootsystem",350},{"legendary_comp_group",400},{"boss_rare",425},
            {"resource_deed_loot",450},{"resource_crate_loot",450}};
    if (path == "object/tangible/loot/lewt_chests/lewt_chest_event.iff")
        return {{"rarelootsystem",400},{"legendary_comp_group",500},{"boss_rare",500},
            {"g_rifle_t21_legendary",550},{"g_pistol_fwg5_legendary",550},
            {"g_baton_stun_legendary",550},{"g_lance_nightsister_legendary",550},
            {"resource_deed_loot",500},{"resource_crate_loot",500}};
    return {};
}
// A reward may itself be an unopened supply crate. Delivery does not activate
// it; it remains a single-use inventory object in the same atomic transaction.
inline bool safeRewardUseCount(const std::string& path, int useCount) {
    return (rewards(path).empty() && !VluLootResourcePolicy::accepts(path)) || useCount == 1;
}
}
