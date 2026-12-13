#include "KnightRaidLocationPolicy.h"

namespace KnightRaids {

LocationDecision evaluateLocation(const LocationEvidence& evidence) {
	LocationDecision decision;
	if (!evidence.online || !evidence.alive) {
		decision.code = LocationCode::PLAYER_UNAVAILABLE;
		return decision;
	}
	if (!evidence.overtKnight) {
		decision.code = LocationCode::NOT_OVERT_KNIGHT;
		return decision;
	}
	if (!evidence.zoneResolved || !evidence.worldPositionResolved ||
			!evidence.regionQueryResolved ||
			!evidence.rootParentResolved) {
		decision.code = LocationCode::UNRESOLVED_LOCATION;
		return decision;
	}
	if (evidence.overlapsClientCity) {
		decision.code = LocationCode::NPC_CITY;
		return decision;
	}
	if (evidence.insideBuilding) {
		if (evidence.buildingID == 0 || evidence.buildingOwnerID != 0) {
			decision.code = evidence.buildingOwnerID != 0 ?
					LocationCode::PLAYER_BUILDING : LocationCode::UNRESOLVED_LOCATION;
			return decision;
		}
		if (!evidence.missionScenarioMarker || !evidence.parentEncounterRegistered ||
				evidence.parentCleanupPending || evidence.parentEncounterGeneration == 0 ||
				!evidence.currentCellResolved || !evidence.currentCellApproved) {
			decision.code = LocationCode::UNAPPROVED_INTERIOR;
			return decision;
		}
		decision.code = LocationCode::ALLOWED;
		decision.siteKind = SiteKind::MISSION_INTERIOR;
		decision.parentID = evidence.buildingID;
		decision.parentGeneration = evidence.parentEncounterGeneration;
		return decision;
	}
	if (!evidence.outdoorSpawnPermitted) {
		decision.code = LocationCode::UNSAFE_OUTDOOR_SITE;
		return decision;
	}
	decision.code = LocationCode::ALLOWED;
	decision.siteKind = SiteKind::OUTDOOR;
	return decision;
}

} // namespace KnightRaids
