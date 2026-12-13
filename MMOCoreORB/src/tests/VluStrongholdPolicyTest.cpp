#include "gtest/gtest.h"
#include "server/zone/managers/faction/VluStrongholdPolicy.h"
using namespace VluStronghold;

TEST(VluStrongholdPolicy, ScopeAndLeaseNeverManufactureOutsideConsent) {
    const Evidence bs{true,true,1},dw{true,true,2},outside{false,false,0};
    EXPECT_EQ(Access::PASS,decide(false,bs,dw,false,false));
    EXPECT_EQ(Access::PASS,decide(true,outside,outside,false,false));
    EXPECT_EQ(Access::DENY,decide(true,bs,outside,false,false));
    EXPECT_EQ(Access::DENY,decide(true,outside,bs,false,false));
    EXPECT_EQ(Access::DENY,decide(true,outside,bs,false,true));
}
TEST(VluStrongholdPolicy, IndependentSidesAndDedicatedDefenders) {
    for(int a=1;a<=3;++a) for(int b=1;b<=3;++b) {
        const Evidence actor{true,true,a},target{true,true,b};
        EXPECT_EQ(a==b ? Access::DENY : Access::ALLOW,decide(true,actor,target,false,false));
        EXPECT_EQ(a==b && a!=3 ? Access::ALLOW : Access::DENY,decide(true,actor,target,false,true));
        EXPECT_EQ(Access::DENY,decide(true,actor,target,true,false));
    }
}
TEST(VluStrongholdPolicy, InvalidLifeOwnershipMembershipAndPositionFailClosed) {
    for(int a=0;a<=4;++a) for(int b=0;b<=4;++b) {
        const Evidence actor{true,false,a},target{true,true,b};
        EXPECT_EQ(Access::DENY,decide(true,actor,target,false,false));
        EXPECT_EQ(Access::DENY,decide(true,target,actor,false,false));
        EXPECT_EQ(Access::DENY,decide(true,actor,target,false,true));
        EXPECT_EQ(Access::DENY,decide(true,target,actor,false,true));
    }
}
TEST(VluStrongholdPolicy, PetOwnerCannotAttackSelfButCanReceiveAlliedSupport) {
    const Evidence bs{true,true,1};
    EXPECT_EQ(Access::DENY,decide(true,bs,bs,true,false));
    EXPECT_EQ(Access::ALLOW,decide(true,bs,bs,true,true));
    EXPECT_EQ(Access::ALLOW,decide(true,bs,bs,false,true));
}
