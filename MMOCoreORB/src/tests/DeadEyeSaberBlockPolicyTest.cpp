#include "gtest/gtest.h"
#include "server/zone/managers/combat/DeadEyeSaberBlockPolicy.h"

TEST(DeadEyeSaberBlockPolicyTest, ExactlySeventyFiveOfOneHundredRollsBypass) {
	int bypasses = 0;
	for (int roll = 0; roll < 100; ++roll)
		bypasses += DeadEyeSaberBlockPolicy::bypassesBlock(roll, DeadEyeSaberBlockPolicy::deadEyeBypassPercent);

	EXPECT_EQ(75, bypasses);
	EXPECT_FALSE(DeadEyeSaberBlockPolicy::bypassesBlock(-1, 75));
	EXPECT_TRUE(DeadEyeSaberBlockPolicy::bypassesBlock(74, 75));
	EXPECT_FALSE(DeadEyeSaberBlockPolicy::bypassesBlock(75, 75));
	EXPECT_FALSE(DeadEyeSaberBlockPolicy::bypassesBlock(100, 75));
}

TEST(DeadEyeSaberBlockPolicyTest, UsesHighestApplicableNonCompoundedChance) {
	EXPECT_EQ(0, DeadEyeSaberBlockPolicy::effectiveBypassPercent(false, false));
	EXPECT_EQ(50, DeadEyeSaberBlockPolicy::effectiveBypassPercent(false, true));
	EXPECT_EQ(75, DeadEyeSaberBlockPolicy::effectiveBypassPercent(true, false));
	EXPECT_EQ(75, DeadEyeSaberBlockPolicy::effectiveBypassPercent(true, true));
}
