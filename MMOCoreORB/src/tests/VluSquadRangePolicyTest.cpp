#include "gtest/gtest.h"
#include "server/zone/objects/creature/commands/VluSquadRangePolicy.h"
#include <limits>

TEST(VluSquadRangePolicy, InclusiveRangeAndLeader) {
	EXPECT_TRUE(VluSquadRangePolicy::eligible(true, true, true, 0.0f));
	EXPECT_TRUE(VluSquadRangePolicy::eligible(true, true, true, 64.0f));
	EXPECT_FALSE(VluSquadRangePolicy::eligible(true, true, true, 64.01f));
}

TEST(VluSquadRangePolicy, RejectsOtherPlanetsCellsAndIncapacitation) {
	EXPECT_FALSE(VluSquadRangePolicy::eligible(false, true, true, 0.0f));
	EXPECT_FALSE(VluSquadRangePolicy::eligible(true, false, true, 0.0f));
	EXPECT_FALSE(VluSquadRangePolicy::eligible(true, true, false, 0.0f));
}

TEST(VluSquadRangePolicy, RejectsMalformedDistance) {
	EXPECT_FALSE(VluSquadRangePolicy::eligible(true, true, true, -1.0f));
	EXPECT_FALSE(VluSquadRangePolicy::eligible(true, true, true,
		std::numeric_limits<float>::infinity()));
	EXPECT_FALSE(VluSquadRangePolicy::eligible(true, true, true,
		std::numeric_limits<float>::quiet_NaN()));
}
