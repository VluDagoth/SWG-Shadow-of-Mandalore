#include "gtest/gtest.h"
#include "server/zone/objects/intangible/VluJetpackSummon.h"
#include "engine/engine.h"

TEST(VluJetpackSummon, RecognizesOriginalAndHK47StableIdentities) {
    EXPECT_EQ(VluJetpackSummon::STOCK, String("object/mobile/vehicle/jetpack.iff").hashCode());
    EXPECT_EQ(VluJetpackSummon::HK47, String("object/mobile/vehicle/tcg_hk47_jetpack.iff").hashCode());
    EXPECT_TRUE(VluJetpackSummon::autoMount(VluJetpackSummon::STOCK));
    EXPECT_TRUE(VluJetpackSummon::autoMount(VluJetpackSummon::HK47));
}

TEST(VluJetpackSummon, DoesNotChangeOtherVehicleOrClientIdentities) {
    for (const auto* path : {
            "object/mobile/vehicle/shared_tcg_hk47_jetpack.iff",
            "object/intangible/vehicle/tcg_hk47_jetpack_pcd.iff",
            "object/tangible/tcg/series6/deed_tcg_hk47_jetpack.iff",
            "object/mobile/vehicle/tcg_jt12_jetpack.iff",
            "object/mobile/vehicle/speederbike_swoop.iff",
            "object/mobile/vehicle/landspeeder_av21.iff",
            "object/mobile/vehicle/walker_at_st.iff"}) {
        EXPECT_FALSE(VluJetpackSummon::autoMount(String(path).hashCode())) << path;
    }
    EXPECT_FALSE(VluJetpackSummon::autoMount(0));
    EXPECT_FALSE(VluJetpackSummon::autoMount(0xffffffffu));
}
