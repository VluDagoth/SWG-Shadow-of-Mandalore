#include "gtest/gtest.h"
#include "server/zone/managers/loot/VluLockedContainerPolicy.h"

TEST(VluLockedContainer, ExactlyTwoPercentOfInclusiveRolls) {
	int drops = 0;
	for (int roll = 0; roll <= 99; ++roll)
		drops += VluLockedContainerPolicy::drops(roll);
	EXPECT_EQ(2, drops);
	EXPECT_TRUE(VluLockedContainerPolicy::drops(0));
	EXPECT_TRUE(VluLockedContainerPolicy::drops(1));
	EXPECT_FALSE(VluLockedContainerPolicy::drops(2));
	EXPECT_FALSE(VluLockedContainerPolicy::drops(99));
	EXPECT_FALSE(VluLockedContainerPolicy::drops(-1));
}

TEST(VluLockedContainer, OnlyDefeatedCombatNpcs) {
	using VluLockedContainerPolicy::eligible;
	EXPECT_TRUE(eligible(true, false, false, true));
	EXPECT_FALSE(eligible(false, false, false, true));
	EXPECT_FALSE(eligible(true, true, false, true));
	EXPECT_FALSE(eligible(true, false, true, true));
	EXPECT_FALSE(eligible(true, false, false, false));
}
