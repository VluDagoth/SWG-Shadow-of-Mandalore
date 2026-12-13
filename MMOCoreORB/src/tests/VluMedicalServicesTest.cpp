#include "gtest/gtest.h"
#include "server/zone/objects/tangible/components/VluMedicalServicesMenuComponent.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include <set>

using Medical = VluMedicalServicesMenuComponent;

TEST(VluMedicalServices, SeparatePackagesCoverExactlyNineStats) {
    int first, last, amount;
    ASSERT_TRUE(Medical::package(Medical::DOCTOR, first, last, amount));
    EXPECT_EQ(0, first); EXPECT_EQ(6, last); EXPECT_EQ(30000, amount);
    ASSERT_TRUE(Medical::package(Medical::ENTERTAINER, first, last, amount));
    EXPECT_EQ(6, first); EXPECT_EQ(9, last); EXPECT_EQ(25000, amount);
    EXPECT_EQ(86400, Medical::DURATION); EXPECT_EQ(10000, Medical::PRICE);
}
TEST(VluMedicalServices, ForgedSelectionsAreNotPurchases) {
    for (int id = 0; id < 256; ++id) {
        int first = -1, last = -1, amount = -1;
        EXPECT_EQ(id == 20 || id == 21, Medical::package(byte(id), first, last, amount));
    }
}
TEST(VluMedicalServices, StandardSlotsAreUniqueAndMatchNormalServices) {
    const uint32 expected[] = {0x98321369,0x815D85C5,0x7F86D2C6,0x4BF616E2,
        0x71B5C842,0xED0040D9,0x11C1772E,0x2E77F586,0x3EC6FCB6};
    std::set<uint32> slots;
    for (int i = 0; i < 9; ++i) { EXPECT_EQ(expected[i], Medical::buffCRC(i)); slots.insert(Medical::buffCRC(i)); }
    EXPECT_EQ(9u, slots.size()); EXPECT_EQ(0u, Medical::buffCRC(-1)); EXPECT_EQ(0u, Medical::buffCRC(9));
}
TEST(VluMedicalServices, CashBankAndSplitEachChargeExactlyTenThousand) {
    for (const auto& pair : {std::pair<int,int>{10000,0},{0,10000},{4000,6000},{15000,30000},{2000000000,2000000000}}) {
        int cash, bank;
        ASSERT_TRUE(Medical::payment(pair.first, pair.second, cash, bank));
        EXPECT_EQ(10000, cash + bank); EXPECT_LE(cash, pair.first); EXPECT_LE(bank, pair.second);
        EXPECT_GE(cash, 0); EXPECT_GE(bank, 0);
    }
}
TEST(VluMedicalServices, InsufficientOrInvalidBalancesAreFree) {
    for (const auto& pair : {std::pair<int,int>{0,0},{9999,0},{0,9999},{4000,5999},{-1,20000},{20000,-1}}) {
        int cash = 7, bank = 9;
        EXPECT_FALSE(Medical::payment(pair.first, pair.second, cash, bank));
        EXPECT_EQ(0, cash); EXPECT_EQ(0, bank);
    }
}
TEST(VluMedicalServices, RealBuffsHaveOneCorrectModifierAndFullDuration) {
    Reference<CreatureObject*> creature = new CreatureObject();
    for (int i = 0; i < 9; ++i) {
        const int amount = i < 6 ? 30000 : 25000;
        ManagedReference<Buff*> buff = Medical::makeBuff(creature, i, amount);
        ASSERT_NE(nullptr, buff.get());
        EXPECT_EQ(Medical::buffCRC(i), buff->getBuffCRC());
        EXPECT_EQ(86400, buff->getBuffDuration());
        EXPECT_EQ(i < 6 ? BuffType::MEDICAL : BuffType::PERFORMANCE, buff->getBuffType());
        for (int j = 0; j < 9; ++j) EXPECT_EQ(i == j ? amount : 0, buff->getAttributeModifierValue(j));
    }
}
