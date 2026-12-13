#include "gtest/gtest.h"
#include "server/zone/objects/creature/VluRecruiterUpgradePolicy.h"
#include "server/zone/objects/creature/VluMountMovement.h"
#include <limits>

TEST(VluRecruiterPolicy, ReplacementsAreWhitelistedAndBounded) {
    using namespace VluRecruiterUpgradePolicy;
    EXPECT_EQ("weapon",family("weapon_mode_venom"));
    EXPECT_EQ("venom",mode("weapon_mode_venom"));
    EXPECT_EQ("walker",family("walker_mode_cooling"));
    EXPECT_EQ("",family("walker_mode_god"));
    EXPECT_EQ("",mode("armor_mode_protection_extra"));
    EXPECT_EQ(90,protection(89,"protection"));
    EXPECT_EQ(0,protection(0,"protection"));
    EXPECT_EQ(100,protection(100,"mobility"));
    EXPECT_EQ(70,protection(75,"mobility"));
    EXPECT_EQ(75,protection(75,"resolve"));
    EXPECT_EQ(1800,cannonCycle(2100,"cooling"));
    EXPECT_EQ(1800,cannonCycle(1000,"cooling"));
    EXPECT_EQ(3300,cannonCycle(3000,"protection"));
}
TEST(VluRecruiterPolicy, WalkerSpeedAndSlowsShareOneLimit) {
    const auto walker=0x01f0d47du;
    EXPECT_FLOAT_EQ(2,VluMountMovement::speed(walker,1));
    EXPECT_FLOAT_EQ(2.5,VluMountMovement::speed(walker,2,"mobility"));
    EXPECT_FLOAT_EQ(1.25,VluMountMovement::speed(walker,.5,"mobility"));
    EXPECT_FLOAT_EQ(1.7,VluMountMovement::speed(walker,1,"protection"));
    EXPECT_FLOAT_EQ(72,VluMountMovement::speed(VluMountMovement::AV21,1,"mobility"));
    EXPECT_FLOAT_EQ(0,VluMountMovement::speed(walker,std::numeric_limits<float>::quiet_NaN(),"mobility"));
}
