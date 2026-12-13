#include "gtest/gtest.h"
#include "server/zone/managers/loot/LootGroupMap.h"
#include "templates/LootItemTemplate.h"

// Runs against the release runner's minimal registry with the exact authored
// reward Lua, through production Lua callbacks and production weighted lookup.
TEST(VluHunterRewards, BeskarGroupsResolveToDistinctNativeItems) {
    auto* map = LootGroupMap::instance();
    ASSERT_EQ(0, map->initialize());
    for (const char* suffix : {"kinetic", "energy", "thermal"}) {
        String id = String("vlu_beskar_") + suffix;
        auto* group = map->getLootGroupTemplate(id);
        ASSERT_NE(nullptr, group);
        ASSERT_EQ(1, group->size());
        auto* legacy = map->getLootItemTemplate(id);
        ASSERT_NE(nullptr, legacy);
        for (int roll : {0, 1, 5000000, 9999999, 10000000}) {
            String leaf = group->getLootGroupEntryForRoll(roll);
            EXPECT_EQ(id + "_item", leaf);
            // createLoot checks for another group before looking up an item.
            ASSERT_FALSE(map->lootGroupExists(leaf));
            auto* item = map->getLootItemTemplate(leaf);
            ASSERT_NE(nullptr, item);
            EXPECT_EQ(legacy->getDirectObjectTemplate(), item->getDirectObjectTemplate());
            EXPECT_EQ(legacy->getCustomObjectName(), item->getCustomObjectName());
        }
    }
}
