#include "gtest/gtest.h"
#include "server/zone/util/PlayerNumberDisplay.h"
#include <algorithm>
#include <cstdint>
#include <limits>

TEST(VluNumberDisplayTest, IntegerFormattingPreservesValuesAndSignedLimits) {
	using PlayerNumberDisplay::integer;
	EXPECT_EQ("0", integer(0));
	EXPECT_EQ("999", integer(999));
	EXPECT_EQ("1,000", integer(1000));
	EXPECT_EQ("10,000,000", integer(10000000));
	EXPECT_EQ("-1,000", integer(-1000));
	EXPECT_EQ("-2,147,483,648", integer(std::numeric_limits<int32_t>::min()));
	EXPECT_EQ("-9,223,372,036,854,775,808", integer(std::numeric_limits<int64_t>::min()));
	EXPECT_EQ("18,446,744,073,709,551,615", integer(std::numeric_limits<uint64_t>::max()));
	for (int value = -100000; value <= 100000; ++value) {
		auto display = integer(value);
		ASSERT_NE(',', display.front());
		ASSERT_NE(',', display.back());
		display.erase(std::remove(display.begin(), display.end(), ','), display.end());
		ASSERT_EQ(std::to_string(value), display);
	}
}
