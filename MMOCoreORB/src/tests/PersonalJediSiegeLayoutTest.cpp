#include "gtest/gtest.h"
#include "server/zone/managers/jedi/PersonalJediSiegeLayout.h"

using namespace PersonalJediSiegeLayout;

TEST(PersonalJediSiegeLayoutTest, AllWavesFitReservedSiteAndClearFutureWalls) {
	for (unsigned count : {1u, 3u, 4u})
		for (float radius : {32.f, 38.f, 44.f, 50.f}) {
			std::vector<Point> result;
			ASSERT_TRUE(PersonalJediSiegeLayout::chooseWave(count, radius, 4.f, [](Point p, float c) {
				return clearOfWalls(p, c);
			}, result));
			ASSERT_EQ(count, result.size());
			for (Point p : result) {
				EXPECT_LE(std::hypot(p.x, p.y) + 4.f, EXTENT);
				for (unsigned index = 0; index < 3; ++index) {
					const Point objective = friendly(index);
					EXPECT_GE(std::hypot(p.x - objective.x, p.y - objective.y), 24.f - .001f);
				}
			}
		}
	for (unsigned index = 0; index < 9; ++index) EXPECT_TRUE(clearOfWalls(friendly(index), 2.f));
}

TEST(PersonalJediSiegeLayoutTest, BlockedOriginGetsDifferentClearApproach) {
	std::vector<Point> result;
	ASSERT_TRUE(PersonalJediSiegeLayout::chooseWave(3, 32.f, 4.f, [](Point p, float) {
		return std::hypot(p.x - 32.f, p.y) > 2.f;
	}, result));
	EXPECT_GT(std::fabs(result[0].y), 2.f);
}

TEST(PersonalJediSiegeLayoutTest, BlockedCorridorAndInvalidInputsFailWithoutPartialLayout) {
	std::vector<Point> result{{123.f, 456.f}};
	unsigned calls = 0;
	EXPECT_FALSE(PersonalJediSiegeLayout::chooseWave(3, 32.f, 4.f, [&](Point, float) { ++calls; return false; }, result));
	EXPECT_EQ(12u, calls);
	EXPECT_TRUE(result.empty());
	EXPECT_FALSE(PersonalJediSiegeLayout::chooseWave(0, 32.f, 4.f, [](Point, float) { return true; }, result));
	EXPECT_FALSE(PersonalJediSiegeLayout::chooseWave(7, 32.f, 4.f, [](Point, float) { return true; }, result));
	EXPECT_FALSE(PersonalJediSiegeLayout::chooseWave(3, NAN, 4.f, [](Point, float) { return true; }, result));
	EXPECT_FALSE(PersonalJediSiegeLayout::chooseWave(3, 63.f, 4.f, [](Point, float) { return true; }, result));
	EXPECT_FALSE(PersonalJediSiegeLayout::chooseWave(3, 32.f, 1.f, [](Point, float) { return true; }, result));
}
