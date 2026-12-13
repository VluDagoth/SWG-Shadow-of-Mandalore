#include "gtest/gtest.h"

#include <cmath>
#include <atomic>
#include <limits>
#include <thread>

#include "server/zone/managers/encounter/EncounterSiteLease.h"

using namespace EncounterSiteLease;

TEST(EncounterSiteLeaseTest, MissionAndTrialShareSpacingRegistry) {
	Registry registry;
	const Key mission = Key::mission(100);
	const Key trial = Key::personalTrial(200, 1);
	ASSERT_TRUE(registry.acquire(mission, "dantooine", 0.f, 0.f));
	EXPECT_FALSE(registry.acquire(trial, "dantooine", 249.f, 0.f));
	EXPECT_TRUE(registry.acquire(trial, "dantooine", 250.f, 0.f));
	EXPECT_EQ(registry.size(), 2u);
}

TEST(EncounterSiteLeaseTest, ExtentsIncreaseSeparationWithoutChangingMissionMinimum) {
	Registry registry;
	ASSERT_TRUE(registry.acquire(Key::personalTrial(1, 1), "lok", 0.f, 0.f, 180.f));
	EXPECT_FALSE(registry.acquire(Key::personalTrial(2, 1), "lok", 300.f, 0.f, 130.f));
	EXPECT_TRUE(registry.acquire(Key::personalTrial(2, 1), "lok", 310.f, 0.f, 130.f));
	ASSERT_TRUE(registry.acquire(Key::mission(3), "dantooine", 0.f, 0.f));
	EXPECT_FALSE(registry.acquire(Key::mission(4), "dantooine", 249.f, 0.f));
	EXPECT_TRUE(registry.acquire(Key::mission(4), "dantooine", 250.f, 0.f));
}

TEST(EncounterSiteLeaseTest, GenerationBoundReleaseCannotFreeNewOrOldLease) {
	Registry registry;
	const Key first = Key::personalTrial(50, 7);
	const Key next = Key::personalTrial(50, 8);
	ASSERT_TRUE(registry.acquire(first, "naboo", 100.f, 100.f, 50.f));
	EXPECT_FALSE(registry.acquire(next, "naboo", 100.f, 100.f, 50.f));
	EXPECT_FALSE(registry.release(next));
	EXPECT_TRUE(registry.contains(first));
	EXPECT_TRUE(registry.release(first));
	EXPECT_TRUE(registry.acquire(next, "naboo", 100.f, 100.f, 50.f));
	EXPECT_FALSE(registry.release(first));
	EXPECT_TRUE(registry.contains(next));
}

TEST(EncounterSiteLeaseTest, InvalidOrNonfiniteSitesFailWithoutManufacturedFallback) {
	Registry registry;
	EXPECT_FALSE(registry.acquire(Key::personalTrial(0, 1), "tatooine", 0.f, 0.f));
	EXPECT_FALSE(registry.acquire(Key::personalTrial(1, 0), "tatooine", 0.f, 0.f));
	EXPECT_FALSE(registry.acquire(Key::personalTrial(1, 1), "", 0.f, 0.f));
	EXPECT_FALSE(registry.acquire(Key::personalTrial(1, 1), "tatooine",
			std::numeric_limits<float>::infinity(), 0.f));
	EXPECT_FALSE(registry.acquire(Key::personalTrial(1, 1), "tatooine", 0.f, 0.f, -1.f));
	EXPECT_EQ(registry.size(), 0u);
}

TEST(EncounterSiteLeaseTest, ZoneIsolationAndAtomicContentionAreExplicit) {
	Registry registry;
	ASSERT_TRUE(registry.acquire(Key::mission(1), "endor", 20.f, 20.f));
	EXPECT_TRUE(registry.acquire(Key::personalTrial(2, 1), "dathomir", 20.f, 20.f));

	Registry contention;
	std::atomic<bool> go(false);
	std::atomic<int> accepted(0);
	auto attempt = [&](uint64_t owner) {
		while (!go.load(std::memory_order_acquire))
			std::this_thread::yield();
		if (contention.acquire(Key::personalTrial(owner, 1), "rori", 500.f, 500.f))
			accepted.fetch_add(1, std::memory_order_relaxed);
	};
	std::thread first(attempt, 10);
	std::thread second(attempt, 11);
	go.store(true, std::memory_order_release);
	first.join();
	second.join();
	EXPECT_EQ(accepted.load(), 1);
	EXPECT_EQ(contention.size(), 1u);
}

TEST(EncounterSiteLeaseTest, WorldPlacementProtectsOnlyTrialFootprintsInBothOrders) {
	Registry registry;
	const auto trial = Key::personalTrial(1, 1);
	const auto placement = Key::worldPlacement(2);
	ASSERT_TRUE(registry.acquire(trial, "tatooine", 0, 0, 64));
	EXPECT_FALSE(registry.acquire(placement, "tatooine", 70, 0, 128));
	EXPECT_FALSE(registry.acquire(placement, "tatooine", 191, 0, 128));
	EXPECT_TRUE(registry.acquire(placement, "tatooine", 192, 0, 128));
	EXPECT_TRUE(registry.release(trial));
	EXPECT_FALSE(registry.acquire(trial, "tatooine", 1, 0, 64));
	EXPECT_TRUE(registry.acquire(trial, "dathomir", 192, 0, 64));
	// This must not impose new ambient-to-ambient, mission or raid spacing.
	EXPECT_TRUE(registry.acquire(Key::worldPlacement(3), "tatooine", 192, 0, 128));
	EXPECT_TRUE(registry.acquire(Key::mission(4), "tatooine", 192, 0, 10));
	EXPECT_TRUE(registry.release(Key::mission(4)));
	EXPECT_TRUE(registry.acquire(Key::personalRaid(5, 1), "tatooine", 192, 0, 10));
}

TEST(EncounterSiteLeaseTest, ScopedReservationReleasesFailureExceptionAndRetainsSession) {
	Registry registry;
	const auto placement = Key::worldPlacement(10);
	const auto trial = Key::personalTrial(11, 1);
	try {
		ScopedLease guard(registry, placement, "lok", 0, 0, 128);
		ASSERT_TRUE(static_cast<bool>(guard));
		EXPECT_FALSE(registry.acquire(trial, "lok", 0, 0, 64));
		throw 1;
	} catch (int) {}
	EXPECT_EQ(0u, registry.size());
	{
		ScopedLease guard(registry, trial, "lok", 0, 0, 64);
		ASSERT_TRUE(static_cast<bool>(guard));
		ScopedLease blocked(registry, placement, "lok", 70, 0, 128);
		EXPECT_FALSE(static_cast<bool>(blocked));
		guard.retain();
	}
	EXPECT_TRUE(registry.contains(trial));
	EXPECT_FALSE(registry.contains(placement));
	EXPECT_TRUE(registry.release(trial));
	EXPECT_TRUE(registry.acquire(placement, "lok", 70, 0, 128));
}

TEST(EncounterSiteLeaseTest, WorldPlacementAndTrialRaceHasExactlyOneWinner) {
	for (int iteration = 0; iteration < 100; ++iteration) {
		Registry registry;
		std::atomic<bool> go(false);
		std::atomic<int> winners(0);
		auto acquire = [&](Key key, float x, float extent) {
			while (!go.load(std::memory_order_acquire)) std::this_thread::yield();
			if (registry.acquire(key, "dathomir", x, 0, extent)) ++winners;
		};
		std::thread first(acquire, Key::personalTrial(1, 1), 0.f, 64.f);
		std::thread second(acquire, Key::worldPlacement(2), 70.f, 128.f);
		go.store(true, std::memory_order_release);
		first.join(); second.join();
		EXPECT_EQ(1, winners.load());
		EXPECT_EQ(1u, registry.size());
	}
}
