#include "gtest/gtest.h"

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

#include "server/zone/managers/frs/KnightRaidCoordinator.h"
#include "server/zone/managers/frs/KnightRaidWorldService.h"

using namespace KnightRaids;

namespace {

class FakeWorld : public WorldOperations {
public:
	uint64_t nextID = 100;
	int failCreateAt = -1;
	int createCalls = 0;
	bool failRegister = false;
	bool failExpose = false;
	bool deferRemoval = false;
	int cleanupRetries = 0;
	bool outdoorHeld = false;
	bool attached = false;
	int outdoorReleases = 0;
	int detachments = 0;
	std::vector<uint64_t> created;
	std::vector<uint64_t> registered;
	std::vector<uint64_t> exposed;
	std::vector<uint64_t> destroyed;
	std::function<void()> onExpose;

	bool acquireOutdoorSite(uint64_t, uint64_t,
			const KnightRaidParents::SpawnContext&) override {
		outdoorHeld = true;
		return true;
	}
	bool releaseOutdoorSite(uint64_t, uint64_t) noexcept override {
		outdoorHeld = false;
		++outdoorReleases;
		return true;
	}
	bool attachMission(uint64_t, uint64_t, uint64_t, uint64_t) override {
		attached = true;
		return true;
	}
	bool detachMission(uint64_t, uint64_t, uint64_t, uint64_t) noexcept override {
		attached = false;
		++detachments;
		return true;
	}
	uint64_t createDormantActor(const std::string&, uint64_t, uint64_t,
			const KnightRaidParents::SpawnContext&) override {
		if (failCreateAt == createCalls++)
			return 0;
		const uint64_t id = nextID++;
		created.push_back(id);
		return id;
	}
	bool registerActor(uint64_t actorID, uint64_t, uint64_t, uint32_t) override {
		if (failRegister)
			return false;
		registered.push_back(actorID);
		return true;
	}
	bool exposeActor(uint64_t actorID) override {
		if (failExpose)
			return false;
		EXPECT_NE(std::find(registered.begin(), registered.end(), actorID), registered.end());
		exposed.push_back(actorID);
		const std::function<void()> callback = onExpose;
		if (callback)
			callback();
		return true;
	}
	bool destroyActor(uint64_t actorID) noexcept override {
		destroyed.push_back(actorID);
		return !deferRemoval;
	}
	bool actorRemoved(uint64_t actorID) const noexcept override {
		return !deferRemoval && std::find(destroyed.begin(), destroyed.end(), actorID) != destroyed.end();
	}
	void scheduleCleanupRetry(uint64_t, uint64_t) noexcept override { ++cleanupRetries; }
};

LocationDecision outdoorDecision() {
	LocationDecision d;
	d.code = LocationCode::ALLOWED;
	d.siteKind = SiteKind::OUTDOOR;
	d.spawn.zone = "tatooine";
	d.spawn.x = 100; d.spawn.z = 10; d.spawn.y = 100;
	d.spawn.exitX = 96; d.spawn.exitZ = 10; d.spawn.exitY = 96;
	return d;
}

LocationDecision missionDecision() {
	LocationDecision d;
	d.code = LocationCode::ALLOWED;
	d.siteKind = SiteKind::MISSION_INTERIOR;
	d.parentID = 900;
	d.parentGeneration = 12;
	d.spawn.buildingID = d.parentID; d.spawn.generation = d.parentGeneration;
	d.spawn.cellID = 901; d.spawn.zone = "tatooine";
	d.spawn.x = 1; d.spawn.z = 0; d.spawn.y = 2;
	d.spawn.exitX = 10; d.spawn.exitZ = 0; d.spawn.exitY = 10;
	return d;
}

} // namespace

TEST(KnightRaidCoordinatorTest, PlansExactNamedSignatureForOwnerAlignment) {
	RaidPlan light;
	ASSERT_TRUE(buildRaidPlan(Kind::SIGNATURE, Alignment::LIGHT, light));
	ASSERT_EQ(3u, light.actorTemplates.size());
	EXPECT_EQ("custom_knight_raid_signature_vader", light.actorTemplates.back());
	RaidPlan dark;
	ASSERT_TRUE(buildRaidPlan(Kind::SIGNATURE, Alignment::DARK, dark));
	EXPECT_EQ("custom_knight_raid_signature_luke", dark.actorTemplates.back());
}

TEST(KnightRaidCoordinatorTest, RankTierScalesRaidWithoutChangingExactTemplates) {
	RaidPlan normal;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::LIGHT, normal, 9));
	ASSERT_EQ(7u, normal.actorTemplates.size());
	EXPECT_EQ("custom_knight_raid_imperial_trooper", normal.actorTemplates.front());
	EXPECT_EQ("custom_knight_raid_imperial_purge_jedi", normal.actorTemplates.back());
	RaidPlan signature;
	ASSERT_TRUE(buildRaidPlan(Kind::SIGNATURE, Alignment::DARK, signature, 9));
	ASSERT_EQ(6u, signature.actorTemplates.size());
	EXPECT_EQ("custom_knight_raid_rebel_trooper", signature.actorTemplates.front());
	EXPECT_EQ("custom_knight_raid_rebel_jedi", signature.actorTemplates[4]);
	EXPECT_EQ("custom_knight_raid_signature_luke", signature.actorTemplates.back());
}

TEST(KnightRaidCoordinatorTest, RegistersEveryDormantActorBeforeExposure) {
	FakeWorld world;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::LIGHT, plan));
	EXPECT_EQ(CoordinatorCode::STARTED,
			coordinator.publish(10, 1, outdoorDecision(), plan));
	EXPECT_EQ(plan.actorTemplates.size(), world.registered.size());
	EXPECT_EQ(world.registered.size(), world.exposed.size());
	EXPECT_TRUE(world.outdoorHeld);
	EXPECT_TRUE(coordinator.contains(10, 1));
}

TEST(KnightRaidCoordinatorTest, PublicationFailureRollsBackOnlyOwnedObjectsAndLease) {
	FakeWorld world;
	world.failCreateAt = 2;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::LIGHT, plan));
	EXPECT_EQ(CoordinatorCode::WORLD_FAILURE,
			coordinator.publish(20, 2, outdoorDecision(), plan));
	EXPECT_EQ(2u, world.destroyed.size());
	EXPECT_EQ(1, world.outdoorReleases);
	EXPECT_FALSE(coordinator.contains(20, 2));
}

TEST(KnightRaidCoordinatorTest, InvalidDormantInitializationRemainsOwnedForCleanup) {
	FakeWorld world;
	world.failRegister = true;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::LIGHT, plan));
	EXPECT_EQ(CoordinatorCode::WORLD_FAILURE,
			coordinator.publish(21, 2, outdoorDecision(), plan));
	ASSERT_EQ(1u, world.created.size());
	ASSERT_EQ(1u, world.destroyed.size());
	EXPECT_EQ(world.created.front(), world.destroyed.front());
	EXPECT_EQ(1, world.outdoorReleases);
	EXPECT_FALSE(coordinator.contains(21, 2));
}

TEST(KnightRaidCoordinatorTest, MissionCleanupDetachesButNeverOwnsParentDeletion) {
	FakeWorld world;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::DARK, plan));
	ASSERT_EQ(CoordinatorCode::STARTED,
			coordinator.publish(30, 3, missionDecision(), plan));
	EXPECT_TRUE(world.attached);
	EXPECT_EQ(CoordinatorCode::UPDATED, coordinator.cleanup(30, 3));
	EXPECT_FALSE(world.attached);
	EXPECT_EQ(1, world.detachments);
	EXPECT_EQ(0, world.outdoorReleases);
	EXPECT_EQ(plan.actorTemplates.size(), world.destroyed.size());
}

TEST(KnightRaidCoordinatorTest, StrictOwnerOnlyDamageAndDeathsAuthorizeVictory) {
	FakeWorld world;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::SIGNATURE, Alignment::LIGHT, plan));
	ASSERT_EQ(CoordinatorCode::STARTED,
			coordinator.publish(40, 4, outdoorDecision(), plan));
	EXPECT_EQ(CoordinatorCode::INVALID,
			coordinator.recordOwnerDamage(world.created[0], 41, 100, false));
	EXPECT_EQ(CoordinatorCode::UPDATED,
			coordinator.recordOwnerDamage(world.created[0], 40, 100, false));
	for (size_t i = 0; i + 1 < world.created.size(); ++i)
		EXPECT_EQ(CoordinatorCode::UPDATED,
				coordinator.actorDied(world.created[i], 40, false));
	EXPECT_EQ(CoordinatorCode::VICTORY,
			coordinator.actorDied(world.created.back(), 40, false));
	EXPECT_EQ(CoordinatorCode::DUPLICATE,
			coordinator.actorDied(world.created.back(), 40, false));
}

TEST(KnightRaidCoordinatorTest, AdminOrForeignFinishCannotBecomeVictory) {
	FakeWorld world;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::LIGHT, plan));
	ASSERT_EQ(CoordinatorCode::STARTED,
			coordinator.publish(50, 5, outdoorDecision(), plan));
	ASSERT_EQ(CoordinatorCode::UPDATED,
			coordinator.recordOwnerDamage(world.created[0], 50, 100, false));
	EXPECT_EQ(CoordinatorCode::INVALID,
			coordinator.actorDied(world.created[0], 999, true));
	for (size_t i = 1; i < world.created.size(); ++i)
		coordinator.actorDied(world.created[i], 50, false);
	EXPECT_NE(CoordinatorCode::VICTORY,
			coordinator.actorDied(world.created[0], 50, false));
}

TEST(KnightRaidCoordinatorTest, CleanupDuringExposureCancelsAndRollsBack) {
	FakeWorld world;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::LIGHT, plan));
	world.onExpose = [&]() {
		world.onExpose = nullptr;
		EXPECT_EQ(CoordinatorCode::UPDATED, coordinator.cleanup(60, 6));
	};
	EXPECT_EQ(CoordinatorCode::WORLD_FAILURE,
			coordinator.publish(60, 6, outdoorDecision(), plan));
	EXPECT_FALSE(coordinator.contains(60, 6));
	EXPECT_EQ(plan.actorTemplates.size(), world.destroyed.size());
	EXPECT_EQ(1, world.outdoorReleases);
}


TEST(KnightRaidCoordinatorTest, DeferredActorRemovalRetainsMissionAttachment) {
	FakeWorld world;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::DARK, plan));
	ASSERT_EQ(CoordinatorCode::STARTED,
			coordinator.publish(70, 7, missionDecision(), plan));
	world.deferRemoval = true;
	EXPECT_EQ(CoordinatorCode::WORLD_FAILURE, coordinator.cleanup(70, 7));
	EXPECT_TRUE(coordinator.contains(70, 7));
	EXPECT_TRUE(world.attached);
	EXPECT_EQ(0, world.detachments);
	EXPECT_EQ(1, world.cleanupRetries);
	world.deferRemoval = false;
	EXPECT_EQ(CoordinatorCode::UPDATED, coordinator.cleanup(70, 7));
	EXPECT_FALSE(coordinator.contains(70, 7));
	EXPECT_FALSE(world.attached);
	EXPECT_EQ(1, world.detachments);
}

TEST(KnightRaidCoordinatorTest, RejectsMissingOrMismatchedResolvedSpawnContext) {
	FakeWorld world;
	Coordinator coordinator(world);
	RaidPlan plan;
	ASSERT_TRUE(buildRaidPlan(Kind::NORMAL, Alignment::LIGHT, plan));
	auto outdoor = outdoorDecision();
	outdoor.spawn.zone.clear();
	EXPECT_EQ(CoordinatorCode::INVALID, coordinator.publish(80, 8, outdoor, plan));
	auto mission = missionDecision();
	mission.spawn.generation++;
	EXPECT_EQ(CoordinatorCode::INVALID, coordinator.publish(81, 9, mission, plan));
	EXPECT_TRUE(world.created.empty());
}

TEST(KnightRaidWorldServiceTest, StaleCleanupCallbackCannotBlockNextGenerationRetry) {
	CleanupRetryToken token;
	uint64_t delay = 0;
	token.reset(1);
	ASSERT_TRUE(token.arm(1, delay));
	EXPECT_TRUE(token.hasPending(1));
	// A separate cleanup path finishes generation 1 before its queued callback.
	token.reset();
	token.reset(2);
	ASSERT_TRUE(token.arm(2, delay));
	EXPECT_FALSE(token.consume(1));
	EXPECT_TRUE(token.hasPending(2));
	EXPECT_TRUE(token.consume(2));
	EXPECT_TRUE(token.arm(2, delay));
}

TEST(KnightRaidWorldServiceTest, DormantActorRequiresSuccessfulDestroyAcknowledgment) {
	ActorDisposalAck ack;
	ack.actorID = 400;
	ack.ownerID = 50;
	ack.generation = 6;
	EXPECT_FALSE(ack.acknowledge(400, 50, 6, false));
	EXPECT_FALSE(ack.matches(400, 50, 6));
	EXPECT_FALSE(ack.acknowledge(400, 50, 7, true));
	EXPECT_FALSE(ack.matches(400, 50, 6));
	ASSERT_TRUE(ack.acknowledge(400, 50, 6, true));
	EXPECT_TRUE(ack.matches(400, 50, 6));
	EXPECT_FALSE(ack.matches(401, 50, 6));
}
