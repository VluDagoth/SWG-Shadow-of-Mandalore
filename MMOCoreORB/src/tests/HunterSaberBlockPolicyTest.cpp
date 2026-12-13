#include "gtest/gtest.h"
#include "server/zone/managers/combat/HunterSaberBlockPolicy.h"

TEST(HunterSaberBlockPolicyTest, ExactlyFiftyOfOneHundredRollsBypass) {
	int bypasses = 0;
	for (int roll = 0; roll < 100; ++roll)
		bypasses += HunterSaberBlockPolicy::bypassesBlock(roll);
	EXPECT_EQ(50, bypasses);
	EXPECT_FALSE(HunterSaberBlockPolicy::bypassesBlock(-1));
	EXPECT_TRUE(HunterSaberBlockPolicy::bypassesBlock(0));
	EXPECT_TRUE(HunterSaberBlockPolicy::bypassesBlock(49));
	EXPECT_FALSE(HunterSaberBlockPolicy::bypassesBlock(50));
	EXPECT_FALSE(HunterSaberBlockPolicy::bypassesBlock(99));
	EXPECT_FALSE(HunterSaberBlockPolicy::bypassesBlock(100));
}

TEST(HunterSaberBlockPolicyTest, FailedBypassStillAllowsOrdinaryBlockRoll) {
	for (int block : {0, 20, 80, 100}) {
		int blocked = 0;
		for (int bypassRoll = 0; bypassRoll < 100; ++bypassRoll)
			for (int blockRoll = 0; blockRoll < 100; ++blockRoll)
				blocked += !HunterSaberBlockPolicy::bypassesBlock(bypassRoll) && blockRoll < block;
		EXPECT_EQ(50 * block, blocked);
	}
}
