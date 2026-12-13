#pragma once

#include <cstdint>

#include "server/zone/managers/frs/KnightRaidParentRegistry.h"

namespace KnightRaids {

enum class SiteKind : uint8_t { NONE = 0, OUTDOOR = 1, MISSION_INTERIOR = 2 };

enum class LocationCode : uint8_t {
	ALLOWED = 0,
	PLAYER_UNAVAILABLE,
	NOT_OVERT_KNIGHT,
	UNRESOLVED_LOCATION,
	NPC_CITY,
	PLAYER_BUILDING,
	UNAPPROVED_INTERIOR,
	UNSAFE_OUTDOOR_SITE
};

// Authoritative evidence gathered from live engine objects by the world adapter.
// Unresolved area, parent, cell, or encounter identity cannot grant permission.
struct LocationEvidence {
	bool online = false;
	bool alive = false;
	bool overtKnight = false;
	bool zoneResolved = false;
	bool worldPositionResolved = false;
	bool regionQueryResolved = false;
	bool overlapsClientCity = false;
	bool rootParentResolved = false;
	bool insideBuilding = false;
	uint64_t buildingID = 0;
	uint64_t buildingOwnerID = 0;
	bool missionScenarioMarker = false;
	bool parentEncounterRegistered = false;
	bool parentCleanupPending = false;
	uint64_t parentEncounterGeneration = 0;
	bool currentCellResolved = false;
	bool currentCellApproved = false;
	bool outdoorSpawnPermitted = false;
};

struct LocationDecision {
	LocationCode code = LocationCode::UNRESOLVED_LOCATION;
	SiteKind siteKind = SiteKind::NONE;
	uint64_t parentID = 0;
	uint64_t parentGeneration = 0;
	// Exact validated world/cell placement copied into every dormant spawn.
	KnightRaidParents::SpawnContext spawn;
};

LocationDecision evaluateLocation(const LocationEvidence& evidence);

} // namespace KnightRaids
