#include "gtest/gtest.h"

#include <cmath>
#include <iostream>
#include <string>

#include "server/zone/managers/jedi/PersonalJediTrialWaypoint.h"
#include "server/zone/managers/jedi/PersonalJediTrialPlacement.h"

using PersonalJediTrialState::Phase;
using PersonalJediTrialWaypoint::Target;
using PersonalJediTrialWaypoint::lostJediTarget;

void expect(Phase phase, float x, float y, const char* name) {
	Target target;
	ASSERT_TRUE(lostJediTarget(phase, 100.f, -200.f, target));
	ASSERT_TRUE(std::fabs(target.x - x) < 0.001f);
	ASSERT_TRUE(std::fabs(target.y - y) < 0.001f);
	ASSERT_TRUE(std::string(target.name) == name);
	ASSERT_TRUE(std::string(target.name).find("Personal Jedi Trial - ") == 0);
}

TEST(PersonalJediTrialWaypointTest, LostJediTargets) {
	expect(Phase::LOST_SEARCH, 100.f, -200.f, "Personal Jedi Trial - Starting Point");
	expect(Phase::LOST_CAMP, 130.f, -220.f, "Personal Jedi Trial - Camp Records");
	expect(Phase::LOST_RUIN, 72.f, -178.f, "Personal Jedi Trial - Ruin Inscription");
	expect(Phase::LOST_DIALOGUE, 124.f, -170.f, "Personal Jedi Trial - Missing Jedi");
	expect(Phase::LOST_BRANCH, 100.f, -200.f, "Personal Jedi Trial - Confrontation");
	expect(Phase::LOST_GUARDIAN, 110.f, -200.f, "Personal Jedi Trial - Guardian");
	Target target;
	ASSERT_TRUE(!lostJediTarget(Phase::BLADE_APPROACH, 100.f, -200.f, target));
	ASSERT_TRUE(target.name == nullptr);
}

TEST(PersonalJediTrialWaypointTest, EveryPhaseHasAnUnambiguousNumberedNativeName) {
	using namespace PersonalJediTrialState;
	unsigned named = 0;
	for (unsigned t = 1; t <= 5; ++t) {
		for (unsigned p = 1; p <= static_cast<unsigned>(Phase::ASCENSION_REFLECTION); ++p) {
			Target target;
			if (!PersonalJediTrialWaypoint::trialTarget(static_cast<Trial>(t),
					static_cast<Phase>(p), 100.f, -200.f, target)) continue;
			++named;
			EXPECT_EQ(0u, std::string(target.name).find("Knight Trial " + std::to_string(t) + " - "));
			EXPECT_EQ(std::string::npos, std::string(target.name).find('@'));
			EXPECT_TRUE(std::isfinite(target.x) && std::isfinite(target.y));
		}
	}
	EXPECT_EQ(28u, named);
	Target camp;
	ASSERT_TRUE(PersonalJediTrialWaypoint::trialTarget(Trial::LOST_JEDI, Phase::LOST_CAMP, 100.f, -200.f, camp));
	EXPECT_FLOAT_EQ(130.f, camp.x);
	EXPECT_FLOAT_EQ(-220.f, camp.y);
	EXPECT_FALSE(PersonalJediTrialWaypoint::trialTarget(Trial::BLADE, Phase::LOST_CAMP, 0, 0, camp));
}

TEST(PersonalJediTrialWaypointTest, WholeWavePlacementUsesSafeBoundedAlternatives) {
	using namespace PersonalJediTrialPlacement;
	std::vector<Point> points;
	unsigned calls = 0;
	ASSERT_TRUE(chooseWave(4, 12.f, 64.f, [&](Point p) {
		++calls;
		return std::fabs(p.y) > 0.1f && std::fabs(p.x) > 0.1f;
	}, points));
	EXPECT_EQ(4u, points.size());
	EXPECT_GT(calls, 4u);
	for (auto p : points) EXPECT_NEAR(12.f, std::hypot(p.x, p.y), 0.001f);
	calls = 0;
	EXPECT_FALSE(chooseWave(4, 12.f, 64.f, [&](Point) { ++calls; return false; }, points));
	EXPECT_TRUE(points.empty());
	EXPECT_EQ(8u, calls);
	EXPECT_FALSE(chooseWave(0, 12.f, 64.f, [](Point) { return true; }, points));
	EXPECT_FALSE(chooseWave(3, 63.f, 64.f, [](Point) { return true; }, points));
	EXPECT_FALSE(chooseWave(3, NAN, 64.f, [](Point) { return true; }, points));
	const Point first = siteOffset(1, 0, 300.f), retry = siteOffset(2, 0, 300.f);
	EXPECT_GT(std::hypot(first.x - retry.x, first.y - retry.y), 100.f);
	EXPECT_NEAR(300.f, std::hypot(retry.x, retry.y), 0.001f);
}
