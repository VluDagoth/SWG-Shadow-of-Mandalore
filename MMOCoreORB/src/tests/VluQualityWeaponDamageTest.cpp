#include "gtest/gtest.h"
#include "server/zone/managers/loot/VluQualityWeaponDamage.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"

TEST(VluQualityWeaponDamage, ActualWeaponGettersPreserveStoredDamageAndFactionScale) {
    Reference<WeaponObject*> weapon = new WeaponObject();
    weapon->setMaxCondition(10000, false);
    weapon->setMinDamage(600); weapon->setMaxDamage(1100);
    EXPECT_FLOAT_EQ(600, weapon->getMinDamage());
    weapon->setCustomObjectName("Forged name (Legendary)", false);
    EXPECT_FLOAT_EQ(600, weapon->getMinDamage());
    weapon->setLuaStringData("vlu_quality_damage_v1", "5");
    EXPECT_FLOAT_EQ(3000, weapon->getMinDamage());
    EXPECT_FLOAT_EQ(5500, weapon->getMaxDamage());
    weapon->setServerObjectCRC(STRING_HASHCODE("object/weapon/ranged/carbine/vlu_death_watch_breacher.iff"));
    EXPECT_FLOAT_EQ(75000, weapon->getMinDamage());
    weapon->setLuaStringData("vlu_quality_damage_v1", "10");
    for (int i=0; i<10; ++i) {
        EXPECT_FLOAT_EQ(150000, weapon->getMinDamage());
        EXPECT_FLOAT_EQ(275000, weapon->getMaxDamage());
    }
    weapon->setLuaStringData("vlu_quality_damage_v1", "");
    EXPECT_FLOAT_EQ(15000, weapon->getMinDamage());
    EXPECT_FLOAT_EQ(27500, weapon->getMaxDamage());
}

TEST(VluQualityWeaponDamage, ActualQualityMultipliesBothDamageEndpoints) {
    using namespace VluQualityWeaponDamage;
    float low = 7500, high = 20000;
    EXPECT_TRUE(scale(low, high, Quality::Exceptional));
    EXPECT_FLOAT_EQ(37500, low); EXPECT_FLOAT_EQ(100000, high);
    low = 7500; high = 20000;
    EXPECT_TRUE(scale(low, high, Quality::Legendary));
    EXPECT_FLOAT_EQ(75000, low); EXPECT_FLOAT_EQ(200000, high);
}
TEST(VluQualityWeaponDamage, OrdinaryAndInvalidInputsAreUnchanged) {
    using namespace VluQualityWeaponDamage;
    float low = 100, high = 300;
    EXPECT_FALSE(scale(low, high, Quality::Ordinary));
    EXPECT_FLOAT_EQ(100, low); EXPECT_FLOAT_EQ(300, high);
    low = -1;
    EXPECT_FALSE(scale(low, high, Quality::Legendary)); EXPECT_FLOAT_EQ(-1, low);
    low = 301;
    EXPECT_FALSE(scale(low, high, Quality::Exceptional)); EXPECT_FLOAT_EQ(300, high);
    low = 0; high = std::numeric_limits<float>::infinity();
    EXPECT_FALSE(scale(low, high, Quality::Legendary));
    high = std::numeric_limits<float>::max();
    EXPECT_FALSE(scale(low, high, Quality::Legendary));
    high = std::numeric_limits<float>::quiet_NaN();
    EXPECT_FALSE(scale(low, high, Quality::Exceptional));
}
TEST(VluQualityWeaponDamage, ExactProvenanceAndRepeatedReadsNeverCompound) {
    using namespace VluQualityWeaponDamage;
    const char* invalid[] = {nullptr, "", "0", "50", "010", "Legendary", "5x", "-5"};
    for (const char* stamp : invalid)
        EXPECT_FLOAT_EQ(20000, effective(20000, stamp));
    const float stored = 20000;
    for (int i=0; i<10; ++i) {
        EXPECT_FLOAT_EQ(100000, effective(stored, "5"));
        EXPECT_FLOAT_EQ(200000, effective(stored, "10"));
    }
    EXPECT_FLOAT_EQ(20000, stored);
    // Existing faction reward25x remains one multiplier, never stored again.
    EXPECT_FLOAT_EQ(150000, effective(600 * 25, "10"));
}
