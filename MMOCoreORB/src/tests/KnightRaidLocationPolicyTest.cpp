#include "gtest/gtest.h"

#include "server/zone/managers/frs/KnightRaidLocationPolicy.h"

using namespace KnightRaids;

namespace {
LocationEvidence outdoor() {
	LocationEvidence e;
	e.online = e.alive = e.overtKnight = e.zoneResolved = true;
	e.worldPositionResolved = e.regionQueryResolved = e.rootParentResolved = true;
	e.outdoorSpawnPermitted = true;
	// Engine adapter supplies the actual values; pure policy does not mint a context.
	return e;
}
LocationEvidence missionInterior() {
	LocationEvidence e = outdoor();
	e.insideBuilding = true;
	e.buildingID = 99;
	e.missionScenarioMarker = e.parentEncounterRegistered = true;
	e.parentEncounterGeneration = 7;
	e.currentCellResolved = e.currentCellApproved = true;
	e.outdoorSpawnPermitted = false;
	return e;
}
} // namespace

TEST(KnightRaidLocationPolicyTest, AllowsOnlyResolvedWilderness) {
	auto e = outdoor();
	auto d = evaluateLocation(e);
	EXPECT_EQ(LocationCode::ALLOWED, d.code);
	EXPECT_EQ(SiteKind::OUTDOOR, d.siteKind);
	e.overlapsClientCity = true;
	EXPECT_EQ(LocationCode::NPC_CITY, evaluateLocation(e).code);
	e.overlapsClientCity = false;
	e.outdoorSpawnPermitted = false;
	EXPECT_EQ(LocationCode::UNSAFE_OUTDOOR_SITE, evaluateLocation(e).code);
}

TEST(KnightRaidLocationPolicyTest, RejectsPlayerOwnedAndOrdinaryInteriors) {
	auto e = missionInterior();
	e.buildingOwnerID = 1001;
	EXPECT_EQ(LocationCode::PLAYER_BUILDING, evaluateLocation(e).code);
	e.buildingOwnerID = 0;
	e.missionScenarioMarker = false;
	EXPECT_EQ(LocationCode::UNAPPROVED_INTERIOR, evaluateLocation(e).code);
}

TEST(KnightRaidLocationPolicyTest, MissionAttachmentIsExactAndNonOwning) {
	auto e = missionInterior();
	auto d = evaluateLocation(e);
	EXPECT_EQ(LocationCode::ALLOWED, d.code);
	EXPECT_EQ(SiteKind::MISSION_INTERIOR, d.siteKind);
	EXPECT_EQ(99u, d.parentID);
	EXPECT_EQ(7u, d.parentGeneration);
	e.parentCleanupPending = true;
	EXPECT_EQ(LocationCode::UNAPPROVED_INTERIOR, evaluateLocation(e).code);
	e.parentCleanupPending = false;
	e.currentCellApproved = false;
	EXPECT_EQ(LocationCode::UNAPPROVED_INTERIOR, evaluateLocation(e).code);
}

TEST(KnightRaidLocationPolicyTest, RechecksAvailabilityAndKnightStatus) {
	auto e = outdoor();
	e.online = false;
	EXPECT_EQ(LocationCode::PLAYER_UNAVAILABLE, evaluateLocation(e).code);
	e.online = true; e.alive = false;
	EXPECT_EQ(LocationCode::PLAYER_UNAVAILABLE, evaluateLocation(e).code);
	e.alive = true; e.overtKnight = false;
	EXPECT_EQ(LocationCode::NOT_OVERT_KNIGHT, evaluateLocation(e).code);
	e.overtKnight = true; e.worldPositionResolved = false;
	EXPECT_EQ(LocationCode::UNRESOLVED_LOCATION, evaluateLocation(e).code);
	e.worldPositionResolved = true; e.regionQueryResolved = false;
	EXPECT_EQ(LocationCode::UNRESOLVED_LOCATION, evaluateLocation(e).code);
}
