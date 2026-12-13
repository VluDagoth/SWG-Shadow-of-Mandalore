/*
 * DestroyMissionObjectiveImplementation.cpp
 *
 *  Created on: 16/07/2010
 *      Author: victor
 */

#include "server/zone/objects/mission/DestroyMissionObjective.h"
#include "server/zone/objects/area/MissionSpawnActiveArea.h"

#include "server/zone/objects/waypoint/WaypointObject.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/MissionObserver.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/tangible/LairObject.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "server/zone/managers/frs/KnightRaidWorldService.h"
#include "server/zone/objects/mission/ForceAscendantMissionPlacement.h"
#include "server/zone/objects/mission/ForceAscendantFieldMissionConfig.h"
#include "server/zone/objects/mission/ForceAscendantMissionSite.h"
#include "server/zone/objects/mission/ForceAscendantFactionLayout.h"
#include "templates/mobile/LairTemplate.h"
#include "server/zone/managers/creature/CreatureTemplateManager.h"
#include "server/zone/managers/mission/DestroyMissionLairObserver.h"
#include "server/zone/objects/mission/MissionTypes.h"

#include <cfloat>

namespace {
	Mutex forceAscendantScenarioSlotMutex;
	ForceAscendantMissionPlacement::Reservations forceAscendantMissionSites;

	enum ForceAscendantDestroyScenarioType {
		NOT_FORCE_ASCENDANT_SCENARIO = 0,
		IMPERIAL_REBEL_WEAPONS_DEPOT,
		REBEL_IMPERIAL_SUPPLY_DEPOT,
		IMPERIAL_REBEL_GROUNDED_FREIGHTER,
		REBEL_IMPERIAL_ATAT,
		IMPERIAL_REBEL_COMMAND_BUNKER,
		REBEL_IMPERIAL_COMMAND_BUNKER,
		IMPERIAL_REBEL_ELITE_BUNKER,
		REBEL_IMPERIAL_ELITE_BUNKER,
		HUTT_EXPEDITIONARY_BARGE,
		BLACK_SUN_DEPOT,
		DEATH_WATCH_BUNKER,
		JAWA_SANDCRAWLER,
		JAWA_WARBAND_SANDCRAWLER,
		REGULAR_DEMOLITION
	};

	int getForceAscendantDestroyScenarioType(const String& contractName) {
		if (auto assault=VluJediMasterAssault::find(contractName.toCharArray()))
			return assault->dark ? REBEL_IMPERIAL_ELITE_BUNKER : IMPERIAL_REBEL_ELITE_BUNKER;
		const String lairTemplate = ForceAscendantMissionTiers::baseName(contractName);
		if (lairTemplate == "force_ascendant_rebel_weapons_depot_imperial_destroy")
			return IMPERIAL_REBEL_WEAPONS_DEPOT;
		if (lairTemplate == "force_ascendant_imperial_supply_depot_rebel_destroy")
			return REBEL_IMPERIAL_SUPPLY_DEPOT;
		if (lairTemplate == "force_ascendant_rebel_grounded_freighter_imperial_destroy")
			return IMPERIAL_REBEL_GROUNDED_FREIGHTER;
		if (lairTemplate == "force_ascendant_imperial_atat_rebel_destroy")
			return REBEL_IMPERIAL_ATAT;
		if (lairTemplate == "force_ascendant_rebel_command_bunker_imperial_destroy")
			return IMPERIAL_REBEL_COMMAND_BUNKER;
		if (lairTemplate == "force_ascendant_imperial_command_bunker_rebel_destroy")
			return REBEL_IMPERIAL_COMMAND_BUNKER;
		if (lairTemplate == "force_ascendant_rebel_elite_operations_bunker_imperial_destroy")
			return IMPERIAL_REBEL_ELITE_BUNKER;
		if (lairTemplate == "force_ascendant_imperial_elite_operations_bunker_rebel_destroy")
			return REBEL_IMPERIAL_ELITE_BUNKER;

		if (lairTemplate == "global_hutt_expeditionary_force_high_value_neutral_none")
			return HUTT_EXPEDITIONARY_BARGE;
		if (lairTemplate == "global_black_sun_high_value_neutral_none")
			return BLACK_SUN_DEPOT;
		if (lairTemplate == "global_death_watch_high_value_neutral_none")
			return DEATH_WATCH_BUNKER;
		if (lairTemplate == "force_ascendant_jawa_sandcrawler_neutral_destroy")
			return JAWA_SANDCRAWLER;
		if (lairTemplate == "force_ascendant_jawa_warband_sandcrawler_neutral_destroy")
			return JAWA_WARBAND_SANDCRAWLER;
		if (ForceAscendantRegularScenario::demolition(contractName))
			return REGULAR_DEMOLITION;

		return NOT_FORCE_ASCENDANT_SCENARIO;
	}

	int countActiveForceAscendantScenarios(CreatureObject* player) {
		if (player == nullptr)
			return 0;

		SceneObject* datapad = player->getSlottedObject("datapad");
		if (datapad == nullptr)
			return 0;

		int activeScenarios = 0;
		for (int i = 0; i < datapad->getContainerObjectsSize(); ++i) {
			SceneObject* object = datapad->getContainerObject(i);
			if (object == nullptr || !object->isMissionObject())
				continue;

			MissionObject* mission = cast<MissionObject*>(object);
			if (mission == nullptr || mission->getTypeCRC() != MissionTypes::DESTROY)
				continue;

			MissionObjective* objective = mission->getMissionObjective();
			DestroyMissionObjective* destroyObjective = cast<DestroyMissionObjective*>(objective);
			if (destroyObjective != nullptr &&
					destroyObjective->hasActiveOrReservedForceAscendantScenario())
				++activeScenarios;
		}

		return activeScenarios;
	}
}

void DestroyMissionObjectiveImplementation::setLairTemplateToSpawn(const String& sp) {
	lairTemplate = sp;
}

bool DestroyMissionObjectiveImplementation::isForceAscendantDestroyScenario() {
	return getForceAscendantDestroyScenarioType(lairTemplate) != NOT_FORCE_ASCENDANT_SCENARIO || ForceAscendantRegularScenario::demolition(lairTemplate) || getForceAscendantFieldType() != 0;
}

bool DestroyMissionObjectiveImplementation::hasActiveOrReservedForceAscendantScenario() {
	return scenarioBuilding != nullptr || scenarioSpawnReserved || fieldPhase >= 0;
}

bool DestroyMissionObjectiveImplementation::reserveForceAscendantScenarioSlot() {
	ManagedReference<CreatureObject*> player = getPlayerOwner();
	if (player == nullptr)
		return false;

	Locker slotLocker(&forceAscendantScenarioSlotMutex);
	int activeScenarios = 0;
	GroupObject* group = player->getGroup();

	if (group != nullptr) {
		for (int i = 0; i < group->getGroupSize(); ++i) {
			CreatureObject* member = group->getGroupMember(i);
			if (member != nullptr && member->isPlayerCreature())
				activeScenarios += countActiveForceAscendantScenarios(member);
		}
	} else {
		activeScenarios = countActiveForceAscendantScenarios(player);
	}

	if (activeScenarios >= 2) {
		Time now;
		if (now.getMiliTime() >= placementNoticeAt) {
			placementNoticeAt = now.getMiliTime() + 60000;
			player->sendSystemMessage("Two facility scenarios are already active for you or your group. Your contract is queued and will retry automatically while you remain near its waypoint after a slot opens.");
		}
		return false;
	}

	scenarioSpawnReserved = true;
	return true;
}

void DestroyMissionObjectiveImplementation::cleanupForceAscendantDestroyScenario(bool removeSpawnArea) {
	++placementEpoch;
	placementRetryPending = false;
	placementNextAttempt = 0;
	if (!cleanupForceAscendantFieldMission()) return;
	scenarioSpawnReserved = false;

	ManagedReference<SceneObject*> terminal = scenarioTerminal;
	scenarioTerminal = nullptr;

	while (hasObservers()) {
		ManagedReference<MissionObserver*> observer = getObserver(0);

		if (terminal != nullptr) {
			Locker terminalLocker(terminal, _this.getReferenceUnsafeStaticCast());
			terminal->dropObserver(ObserverEventType::OBJECTREMOVEDFROMZONE, observer);
		}

		dropObserver(observer, true);
	}

	ManagedReference<BuildingObject*> building = scenarioBuilding;
	scenarioBuilding = nullptr;

	if (building != nullptr) {
		const uint64_t knightRaidParentGeneration = building->getObjectID();
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		building->destroyChildObjects();
		building->destroyObjectFromDatabase(true);
		building->destroyObjectFromWorld(true);
		KnightRaids::WorldService::instance().completeMissionParentCleanup(
				building->getObjectID(), knightRaidParentGeneration);
	}
	// Keep the site reserved until actors and all occupied cells are safely gone.
	{
		Locker siteLocker(&forceAscendantScenarioSlotMutex);
		forceAscendantMissionSites.release(_this.getReferenceUnsafeStaticCast()->_getObjectID());
	}

	if (removeSpawnArea) {
		ManagedReference<MissionSpawnActiveArea*> area = spawnActiveArea;
		spawnActiveArea = nullptr;

		if (area != nullptr) {
			Locker areaLocker(area, _this.getReferenceUnsafeStaticCast());
			area->destroyObjectFromWorld(true);
			area->destroyObjectFromDatabase(true);
		}
	}
}

void DestroyMissionObjectiveImplementation::destroyObjectFromDatabase() {
	if (!isForceAscendantDestroyScenario()) {
		++placementEpoch;
		placementRetryPending = false;
	}
	if (isForceAscendantDestroyScenario())
		cleanupForceAscendantDestroyScenario(true);

	MissionObjectiveImplementation::destroyObjectFromDatabase();

	ManagedReference<MissionSpawnActiveArea* > spawnActiveArea = this->spawnActiveArea;

	if (spawnActiveArea != nullptr) {
		Locker locker(spawnActiveArea);

		spawnActiveArea->destroyObjectFromWorld(true);
		spawnActiveArea->destroyObjectFromDatabase(true);

		this->spawnActiveArea = nullptr;
	}
}

void DestroyMissionObjectiveImplementation::activate() {
	MissionObjectiveImplementation::activate();
	ManagedReference<MissionObject* > mission = this->mission.get();

	if (mission == nullptr || (hasObservers() && lairObject != nullptr) || scenarioBuilding != nullptr || fieldPhase >= 0) {
		return;
	}

	// A bunker, terminal, and defenders are intentionally transient. Always
	// discard a persisted pre-restart approach area/observer before rebuilding
	// the owner-only trigger. This also covers a restart before the first spawn.
	if (isForceAscendantDestroyScenario()) {
		cleanupForceAscendantDestroyScenario(true);
		if (!placementAnchorSet) {
			placementAnchorX = mission->getStartPositionX();
			placementAnchorY = mission->getStartPositionY();
			placementAnchorSet = true;
		}
	}
	if (!isForceAscendantDestroyScenario()) {
		++placementEpoch;
		placementRetryPending = false;
		placementNextAttempt = 0;
		if (!placementAnchorSet) {
			placementAnchorX = mission->getStartPositionX();
			placementAnchorY = mission->getStartPositionY();
			placementAnchorSet = true;
		}
	}

	if (spawnActiveArea == nullptr) {
		spawnActiveArea = ( Core::lookupObject<ZoneServer>("ZoneServer")->createObject(STRING_HASHCODE("object/mission_spawn_area.iff"), 1)).castTo<MissionSpawnActiveArea*>();
		Locker alocker(spawnActiveArea);
		spawnActiveArea->setMissionObjective(_this.getReferenceUnsafeStaticCast());
	}

	if (spawnActiveArea->getZone() == nullptr) {
		String planetName = mission->getStartPlanet();

		Zone* zone = Core::lookupObject<ZoneServer>("ZoneServer")->getZone(planetName);

		if (zone == nullptr) {
			abort();
			return;
		}

		Locker alocker(spawnActiveArea);

		spawnActiveArea->initializePosition(mission->getStartPositionX(), 0, mission->getStartPositionY());
		spawnActiveArea->setRadius(128.f);
		zone->transferObject(spawnActiveArea, -1, false);
		//info("inserting to zone " + zone->getPlanetName(), true);
	}

	WaypointObject* waypoint = mission->getWaypointToMission();

	Locker locker(waypoint);

	waypoint->setPlanetCRC(mission->getStartPlanet().hashCode());
	waypoint->setPosition(mission->getStartPositionX(), 0, mission->getStartPositionY());
	waypoint->setActive(true);

	mission->updateMissionLocation();
	schedulePlacementRetry(); // Also covers login while already inside the area.
}

void DestroyMissionObjectiveImplementation::deactivate() {
	if (!isForceAscendantDestroyScenario()) {
		++placementEpoch;
		placementRetryPending = false;
	}
	if (isForceAscendantDestroyScenario())
		cleanupForceAscendantDestroyScenario(true);

	MissionObjectiveImplementation::deactivate();
}

Vector3 DestroyMissionObjectiveImplementation::findValidSpawnPosition(Zone* zone) {
	Vector3 invalidPosition(FLT_MAX, FLT_MAX, FLT_MAX);
	ManagedReference<MissionObject*> mission = this->mission.get();

	if(mission == nullptr)
		return invalidPosition;

	if (zone == nullptr)
		return invalidPosition;

	float size = mission->getSize();
	const bool scenario = isForceAscendantDestroyScenario();
	const int fieldType = getForceAscendantFieldType();
	size = ForceAscendantMissionPlacement::clearance(fieldType == ForceAscendantFieldMission::RESEARCH, size);
	const uint64 siteID = _this.getReferenceUnsafeStaticCast()->_getObjectID();
	const std::string siteZone = zone->getZoneName().toCharArray();
	const float maximumAdjustment = !scenario && mission->getStartPlanet() == "dathomir" ?
			200.f : 150.f;
	const float selected=mission->getPlacementDirection();
	const float originX=mission->getPlacementOriginX(),originY=mission->getPlacementOriginY();
	const bool enforceMinimumDistance = ForceAscendantMissionPlacement::usesNewEncounterDistance(
			placementAnchorX,placementAnchorY,originX,originY);
	auto directionAllowed=[&](float x,float y) {
		return ForceAscendantMissionPlacement::inDirection(x,y,originX,originY,selected) &&
			(!enforceMinimumDistance || ForceAscendantMissionPlacement::meetsEncounterDistance(x,y,originX,originY));
	};
	if (!scenario) {
		// Share offer/activation clearance without converting a creature lair
		// into a facility, imposing a two-scenario cap, or bypassing collisions.
		const float currentX=spawnActiveArea->getPositionX(), currentY=spawnActiveArea->getPositionY();
		auto valid=[&](float x,float y) {
			float unusedX=0,unusedY=0;
			return directionAllowed(x,y) &&
				ForceAscendantMissionSite::valid(zone,lairTemplate,size,x,y,unusedX,unusedY);
		};
		float x=0,y=0;
		const float heading=selected==0 ? 0 : ForceAscendantMissionPlacement::directionHeading(selected);
		const bool found=ForceAscendantMissionPlacement::searchLairSite(currentX,currentY,
			placementAnchorX,placementAnchorY,heading,valid,x,y);
		if (found) return Vector3(x,y,zone->getHeight(x,y));
		Time now;
		auto owner=getPlayerOwner();
		if (owner != nullptr && now.getMiliTime() >= placementNoticeAt) {
			placementNoticeAt=now.getMiliTime()+60000;
			owner->sendSystemMessage(ForceAscendantMissionSite::eliteKrayt(lairTemplate) ?
				"No clear Krayt hunting site is available nearby yet. Your contract has not failed; it will retry automatically while you remain near its waypoint." :
				"No clear hunting site is available nearby yet. Your contract has not failed; it will retry automatically while you remain near its waypoint.");
		}
		schedulePlacementRetry();
		return invalidPosition;
	}
	if (scenario) {
		size = ForceAscendantMissionSite::clearance(lairTemplate, size);
		const float currentX=spawnActiveArea->getPositionX(), currentY=spawnActiveArea->getPositionY();
		float x=0,y=0;
		auto valid = [&](float nx,float ny) {
			if (!directionAllowed(nx,ny)) return false;
			if (!ForceAscendantMissionPlacement::within(nx,ny,placementAnchorX,placementAnchorY,
					ForceAscendantMissionPlacement::MAX_RELOCATION)) return false;
			{
				Locker siteLocker(&forceAscendantScenarioSlotMutex);
				if (!forceAscendantMissionSites.available(siteID,siteZone,nx,ny)) return false;
			}
			float exitX=0,exitY=0;
			if (!ForceAscendantMissionSite::valid(zone,lairTemplate,size,nx,ny,exitX,exitY)) return false;
			// A distant candidate only relocates the approach waypoint. Reserve
			// physical space only when an encounter will actually be constructed.
			if (ForceAscendantMissionPlacement::within(nx,ny,currentX,currentY,maximumAdjustment)) {
				Locker siteLocker(&forceAscendantScenarioSlotMutex);
				if (!forceAscendantMissionSites.reserve(siteID,siteZone,nx,ny)) return false;
			}
			if (fieldType != 0 || ForceAscendantRegularScenario::demolition(lairTemplate)) {
				fieldExitX=exitX; fieldExitY=exitY; fieldExitZ=zone->getHeight(exitX,exitY);
			}
			return true;
		};
		const float heading=selected==0 ? 0 : ForceAscendantMissionPlacement::directionHeading(selected);
		bool found=ForceAscendantMissionPlacement::searchRings(currentX,currentY,heading,{0,35,75,110,150},valid,x,y);
		if (!found)
			found=ForceAscendantMissionPlacement::searchRings(placementAnchorX,placementAnchorY,heading,
				{0,150,300,500,750,1000,1250,1500},valid,x,y);
		if (found) return Vector3(x,y,zone->getHeight(x,y));
		{
			Locker siteLocker(&forceAscendantScenarioSlotMutex);
			scenarioSpawnReserved=false;
			forceAscendantMissionSites.release(siteID);
		}
		Time now;
		auto owner=getPlayerOwner();
		if (owner != nullptr && now.getMiliTime() >= placementNoticeAt) {
			placementNoticeAt=now.getMiliTime()+60000;
			owner->sendSystemMessage("No clear facility site is available nearby yet. Your contract has not failed; it will retry automatically while you remain near its waypoint.");
		}
		schedulePlacementRetry();
		return invalidPosition;
	}

	return invalidPosition;
}

void DestroyMissionObjectiveImplementation::schedulePlacementRetry() {
	if (!activated || placementRetryPending || spawnActiveArea == nullptr || hasActiveOrReservedForceAscendantScenario()) return;
	if (lairObject != nullptr && lairObject->getZone() != nullptr) return;
	placementRetryPending=true;
	const uint64 epoch=placementEpoch;
	ManagedReference<DestroyMissionObjective*> self=_this.getReferenceUnsafeStaticCast();
	const uint64 delay=ForceAscendantMissionPlacement::RETRY_MS + self->_getObjectID()%2000;
	Core::getTaskManager()->scheduleTask([self,epoch]() {
		self->retryPlacement(epoch);
	},"MissionSiteRetry",delay);
}

void DestroyMissionObjectiveImplementation::retryPlacement(uint64 epoch) {
	ManagedReference<CreatureObject*> owner;
	ManagedReference<MissionSpawnActiveArea*> area;
	ManagedReference<MissionObject*> contract;
	{
		Locker snapshotLocker(_this.getReferenceUnsafeStaticCast());
		if (epoch != placementEpoch) return;
		owner=getPlayerOwner(); area=spawnActiveArea; contract=mission.get();
		if (!activated || owner == nullptr || area == nullptr || contract == nullptr) {
			placementRetryPending=false;
			return;
		}
	}
	// Match ActiveAreaEvent: owner -> area -> objective. Never wait on the
	// owner or approach area while retaining the initial objective lock.
	Locker ownerLocker(owner);
	Locker areaLocker(area,owner);
	Locker objectiveLocker(_this.getReferenceUnsafeStaticCast());
	// A stale task must not clear a newer activation's pending task flag.
	if (epoch != placementEpoch) return;
	placementRetryPending=false;
	if (!activated || area != spawnActiveArea || contract != mission.get() || owner != getPlayerOwner()) return;
	spawnLair(); // Fresh owner/zone/distance checks below; no idle polling away.
}

void DestroyMissionObjectiveImplementation::relocatePlacement(Zone* zone,float x,float y) {
	auto area=spawnActiveArea;
	auto contract=mission.get();
	if (area == nullptr || contract == nullptr) return;
	const uint64 epoch=placementEpoch;
	Locker missionLocker(contract,_this.getReferenceUnsafeStaticCast());
	if (epoch != placementEpoch || !activated || area != spawnActiveArea || contract != mission.get() ||
			contract->getMissionObjective() != _this.getReferenceUnsafeStaticCast()) return;
	Locker areaLocker(area,_this.getReferenceUnsafeStaticCast());
	if (epoch != placementEpoch || !activated || area != spawnActiveArea || contract != mission.get() ||
			scenarioBuilding != nullptr || fieldPhase >= 0) return;
	const float oldX=area->getPositionX(),oldY=area->getPositionY();
	// Remove at OLD coordinates first: both the region tree and players'
	// active-area lists must be updated before reinsertion at the new site.
	area->destroyObjectFromWorld(true);
	area->initializePosition(x,0,y);
	if (!zone->transferObject(area,-1,false)) {
		area->initializePosition(oldX,0,oldY);
		zone->transferObject(area,-1,false);
	} else {
		contract->setStartPosition(x,y);
		auto waypoint=contract->getWaypointToMission();
		if (waypoint != nullptr) {
			Locker wpLocker(waypoint);
			waypoint->setPosition(x,0,y);
		}
		contract->updateMissionLocation();
		auto owner=getPlayerOwner();
		if (owner != nullptr)
			owner->sendSystemMessage("The original deployment site is obstructed. Your mission waypoint has moved to a clear site nearby. Approach the updated waypoint to deploy the target.");
	}
	{
		Locker siteLocker(&forceAscendantScenarioSlotMutex);
		scenarioSpawnReserved=false;
		forceAscendantMissionSites.release(_this.getReferenceUnsafeStaticCast()->_getObjectID());
	}
	schedulePlacementRetry();
}

void DestroyMissionObjectiveImplementation::spawnLair() {
	Locker _lock(_this.getReferenceUnsafeStaticCast());

	ManagedReference<MissionObject* > mission = this->mission.get();

	ManagedReference<MissionSpawnActiveArea* > spawnActiveArea = this->spawnActiveArea;

	if (spawnActiveArea == nullptr || mission == nullptr)
		return;

	if (lairObject != nullptr && lairObject->getZone() != nullptr)
		return;
	if (isForceAscendantDestroyScenario() && hasActiveOrReservedForceAscendantScenario())
		return;

	Zone* zone = spawnActiveArea->getZone();

	if (zone == nullptr)
		return;
	{
		// Relocation can leave a queued ENTER event from the old site. Never
		// trust that event as proof the owner is near the CURRENT approach area.
		auto owner=getPlayerOwner();
		if (!activated || mission->getMissionObjective() != _this.getReferenceUnsafeStaticCast() ||
				owner == nullptr || !owner->isOnline() || owner->getZone() != zone ||
				!ForceAscendantMissionPlacement::outdoorApproachOwner(owner.get()) ||
				!ForceAscendantMissionPlacement::within(owner->getWorldPositionX(),owner->getWorldPositionY(),
					spawnActiveArea->getPositionX(),spawnActiveArea->getPositionY(),ForceAscendantMissionPlacement::APPROACH_RADIUS)) return;
		Time now;
		if (now.getMiliTime() < placementNextAttempt) { schedulePlacementRetry(); return; }
		placementNextAttempt=now.getMiliTime()+ForceAscendantMissionPlacement::RETRY_MS;
	}

	// These new contracts belong only to Tatooine, including restored missions.
	int scenarioType = getForceAscendantDestroyScenarioType(lairTemplate);
	if ((scenarioType == JAWA_SANDCRAWLER || scenarioType == JAWA_WARBAND_SANDCRAWLER) &&
			zone->getZoneName() != "tatooine") {
		fail();
		return;
	}

	// Accepted missions remain queued normally. Only the first two scenario
	// objectives approached by a solo player/current group are allowed to
	// construct live facilities; later approach areas remain available until a
	// slot is released by completion or abort.
	if (isForceAscendantDestroyScenario() && !reserveForceAscendantScenarioSlot()) {
		schedulePlacementRetry();
		return;
	}

	Vector3 pos = findValidSpawnPosition(zone);
	if (pos.getX() == FLT_MAX)
		return;
	{
		if (!ForceAscendantMissionPlacement::within(pos.getX(),pos.getY(),spawnActiveArea->getPositionX(),
				spawnActiveArea->getPositionY(),150.f)) {
			relocatePlacement(zone,pos.getX(),pos.getY());
			return;
		}
		++placementEpoch;
		placementRetryPending=false;
		Locker areaLocker(spawnActiveArea);
		spawnActiveArea->destroyObjectFromWorld(true);
	}

	ManagedReference<WaypointObject*> waypoint = mission->getWaypointToMission();

	Locker wplocker(waypoint);

	waypoint->setPosition(pos.getX(), 0, pos.getY());

	wplocker.release();

	mission->updateMissionLocation();

	Locker mlocker(mission);

	mission->setStartPosition(pos.getX(), pos.getY());

	mlocker.release();

	ManagedReference<CreatureObject*> player = getPlayerOwner();

	if (player != nullptr) {
		//TODO: find correct string id
		player->sendSystemMessage("Transmission Received: Mission Target has been located.  Mission waypoint has been updated to exact location");
	}

	if (isForceAscendantDestroyScenario()) {
		if (getForceAscendantFieldType() != 0) {
			spawnForceAscendantFieldMission(zone, pos.getX(), pos.getZ(), pos.getY());
			return;
		}
		spawnForceAscendantDestroyScenario(zone, pos.getX(), pos.getZ(), pos.getY());
		return;
	}

	LairTemplate* lair = CreatureTemplateManager::instance()->getLairTemplate(lairTemplate.hashCode());

	if (lair == nullptr) {
		error("incorrect lair template in destroy mission objective " + lairTemplate);
		abort();
		return;
	}

	if (lairObject == nullptr) {
		String buildingToSpawn = lair->getMissionBuilding(difficulty);

	 	if (buildingToSpawn.isEmpty()) {
	 		error("error spawning " + buildingToSpawn);
	 		abort();
	 		return;
	 	}

		lairObject = zone->getZoneServer()->createObject(buildingToSpawn.hashCode(), 0).castTo<LairObject*>();

	 	if (lairObject == nullptr) {
	 		error("error spawning " + buildingToSpawn);
	 		abort();
	 		return;
	 	}

		String lairName = lair->getName();

	 	Locker llocker(lairObject);

		lairObject->setObjectName("@lair_n:" + lairName, false);
	 	lairObject->setFaction(lair->getFaction());
	 	lairObject->setPvpStatusBitmask(CreatureFlag::ATTACKABLE);
	 	lairObject->setOptionsBitmask(0, false);
	 	lairObject->setMaxCondition(difficultyLevel * (900 + System::random(200)));
	 	lairObject->setConditionDamage(0, false);
	 	lairObject->initializePosition(pos.getX(), pos.getZ(), pos.getY());
	 	lairObject->setDespawnOnNoPlayersInRange(false);

		ManagedReference<MissionObserver*> observer = new MissionObserver(_this.getReferenceUnsafeStaticCast());
		addObserver(observer, true);

		lairObject->registerObserver(ObserverEventType::OBJECTDESTRUCTION, observer);

	 	ManagedReference<DestroyMissionLairObserver*> lairObserver = new DestroyMissionLairObserver();
	 	lairObserver->deploy();
	 	lairObserver->setLairTemplate(lair);
	 	lairObserver->setDifficulty(difficulty);
	 	lairObserver->setObserverType(ObserverType::LAIR);
	 	lairObserver->setSize(mission->getSize());

	 	lairObject->registerObserver(ObserverEventType::OBJECTDESTRUCTION, lairObserver);
	 	lairObject->registerObserver(ObserverEventType::DAMAGERECEIVED, lairObserver);
	 	lairObject->registerObserver(ObserverEventType::AIMESSAGE, lairObserver);
	 	lairObject->registerObserver(ObserverEventType::OBJECTREMOVEDFROMZONE, lairObserver);

		zone->transferObject(lairObject, -1, true);

		lairObserver->checkForNewSpawns(lairObject, nullptr, true);
	}

	if (lairObject != nullptr && lairObject->getZone() == nullptr) {
		Locker llocker(lairObject);

		zone->transferObject(lairObject, -1, true);
	}
}

void DestroyMissionObjectiveImplementation::spawnForceAscendantDestroyScenario(Zone* zone, float x, float z, float y) {
	if (zone == nullptr || scenarioBuilding != nullptr)
		return;

	ManagedReference<CreatureObject*> player = getPlayerOwner();
	if (player == nullptr) {
		fail();
		return;
	}

	int scenarioType = getForceAscendantDestroyScenarioType(lairTemplate);
	const auto* assault = VluJediMasterAssault::find(lairTemplate.toCharArray());
	bool eliteScenario = scenarioType == IMPERIAL_REBEL_ELITE_BUNKER ||
			scenarioType == REBEL_IMPERIAL_ELITE_BUNKER;
	bool rebelBunker = scenarioType == IMPERIAL_REBEL_COMMAND_BUNKER ||
			scenarioType == IMPERIAL_REBEL_ELITE_BUNKER;
	bool imperialBunker = scenarioType == REBEL_IMPERIAL_COMMAND_BUNKER ||
			scenarioType == REBEL_IMPERIAL_ELITE_BUNKER || scenarioType == DEATH_WATCH_BUNKER;
	bool underworldScenario = scenarioType >= HUTT_EXPEDITIONARY_BARGE;
	String buildingTemplate;
	String buildingName;
	String objectiveName;
	String briefing;
	int objectiveCellNumber = 3;
	float objectiveX = 0.f;
	float objectiveZ = 0.3f;
	float objectiveY = -6.f;
	float objectiveOw = 1.f;
	float objectiveOy = 0.f;
	bool imperialDefenders = false;
	float exteriorRadius = 18.f;

	switch (scenarioType) {
	case IMPERIAL_REBEL_WEAPONS_DEPOT:
		buildingTemplate = "object/building/military/pirate_warehouse.iff";
		buildingName = "Rebel Weapons Depot";
		objectiveName = "Weapons Depot Demolition Target";
		briefing = "Imperial Intelligence confirms an enterable Rebel weapons depot. Eliminate the defenders, enter the facility, and use the control terminal to plant a demolition charge.";
		break;
	case REBEL_IMPERIAL_SUPPLY_DEPOT:
		buildingTemplate = "object/building/military/pirate_warehouse.iff";
		buildingName = "Imperial Supply Depot";
		objectiveName = "Supply Depot Demolition Target";
		briefing = "Alliance Intelligence confirms an enterable Imperial supply depot. Eliminate the defenders, enter the facility, and use the control terminal to plant a demolition charge.";
		imperialDefenders = true;
		break;
	case IMPERIAL_REBEL_GROUNDED_FREIGHTER:
		buildingTemplate = "object/building/player/force_ascendant_mission_yt1300.iff";
		buildingName = "Grounded Rebel YT-1300";
		objectiveName = "Freighter Demolition Target";
		briefing = "Imperial Intelligence confirms a grounded Rebel supply freighter. Defeat its guards, board the YT-1300, and plant a demolition charge on the interior systems terminal.";
		objectiveCellNumber = 5;
		objectiveX = -4.1242f;
		objectiveZ = 5.2302f;
		objectiveY = -2.68647f;
		objectiveOw = 0.130526f;
		objectiveOy = 0.991445f;
		exteriorRadius = 30.f;
		break;
	case REBEL_IMPERIAL_ATAT:
		buildingTemplate = "object/building/player/force_ascendant_mission_atat.iff";
		buildingName = "Disabled Imperial AT-AT";
		objectiveName = "AT-AT Demolition Target";
		briefing = "Alliance Intelligence confirms a disabled Imperial AT-AT under repair. Break through its guards, enter the walker, and plant a demolition charge in the command section.";
		objectiveCellNumber = 2;
		objectiveX = -7.63883f;
		objectiveZ = 15.5055f;
		objectiveY = 25.5973f;
		objectiveOw = 0.522499f;
		objectiveOy = 0.85264f;
		imperialDefenders = true;
		exteriorRadius = 64.f;
		break;
	case IMPERIAL_REBEL_COMMAND_BUNKER:
	case IMPERIAL_REBEL_ELITE_BUNKER:
		buildingTemplate = "object/building/general/bunker_rebel_01.iff";
		buildingName = "Rebel Command Bunker";
		objectiveName = "Command Bunker Demolition Target";
		briefing = "Imperial Intelligence has located a fortified Rebel command bunker. Clear its perimeter, fight through the underground complex, and plant a demolition charge at the armory terminal.";
		objectiveCellNumber = 17;
		objectiveX = 2.f;
		objectiveZ = -10.f;
		// The wall terminal's screen faces local +Y and its body extends -Y.
		// Embed the body in the armory's north wall, screen facing into the room.
		objectiveY = 81.8785f;
		objectiveOw = 0.f;
		objectiveOy = 1.f;
		exteriorRadius = 22.f;
		break;
	case REBEL_IMPERIAL_COMMAND_BUNKER:
	case REBEL_IMPERIAL_ELITE_BUNKER:
		buildingTemplate = "object/building/general/bunker_imperial_01.iff";
		buildingName = "Imperial Command Bunker";
		objectiveName = "Command Bunker Demolition Target";
		briefing = "Alliance Intelligence has located a fortified Imperial command bunker. Clear its perimeter, fight through the underground complex, and plant a demolition charge at the basement command terminal.";
		objectiveCellNumber = 9;
		objectiveX = 2.f;
		objectiveZ = -13.75f;
		// South wall beside the built-in console; screen faces north/inward.
		objectiveY = -17.49f;
		imperialDefenders = true;
		exteriorRadius = 22.f;
		break;
	case HUTT_EXPEDITIONARY_BARGE:
		buildingTemplate = "object/building/player/force_ascendant_mission_jabbas.iff";
		buildingName = "Hutt Expeditionary Barge";
		objectiveName = "Expeditionary Barge Demolition Target";
		briefing = "The Hutt expedition has established a mobile command post aboard this sail barge. Defeat its expeditionary force, use the lift, and plant a charge at the upper interior control terminal.";
		objectiveCellNumber = 1;
		objectiveZ = 14.7621f;
		objectiveY = 21.56665f;
		objectiveOw = 0.f;
		objectiveOy = 1.f;
		exteriorRadius = 40.f;
		break;
	case BLACK_SUN_DEPOT:
		buildingTemplate = "object/building/military/pirate_warehouse.iff";
		buildingName = "Black Sun Supply Bunker";
		objectiveName = "Black Sun Demolition Target";
		briefing = "Black Sun is stockpiling supplies in this fortified depot. Defeat the strike force, enter the bunker, and plant a demolition charge at its control terminal.";
		break;
	case DEATH_WATCH_BUNKER:
		buildingTemplate = "object/building/general/bunker_imperial_01.iff";
		buildingName = "Death Watch Operations Bunker";
		objectiveName = "Death Watch Demolition Target";
		briefing = "Death Watch has occupied an underground military bunker. Fight through the assault team and plant a demolition charge at the basement command terminal. The charge allows 30 seconds to evacuate.";
		objectiveCellNumber = 9;
		objectiveX = 2.f;
		objectiveZ = -13.75f;
		objectiveY = -17.49f;
		exteriorRadius = 22.f;
		break;
	case JAWA_SANDCRAWLER:
	case JAWA_WARBAND_SANDCRAWLER:
		buildingTemplate = "object/building/player/force_ascendant_mission_sandcrawler.iff";
		buildingName = scenarioType == JAWA_SANDCRAWLER ? "Jawa Smuggler Sandcrawler" : "Jawa Warband Sandcrawler";
		objectiveName = "Sandcrawler Demolition Target";
		briefing = "This Jawa sandcrawler is supporting raids on local settlements. Defeat its guards, board the crawler, and plant a demolition charge at the main compartment control terminal.";
		objectiveCellNumber = 3;
		objectiveZ = 9.29876f;
		objectiveY = 15.13016f;
		objectiveOw = 0.f;
		objectiveOy = 1.f;
		exteriorRadius = 32.f;
		break;
	case REGULAR_DEMOLITION: {
		const auto* regular=ForceAscendantRegularScenario::find(lairTemplate);
		if (regular==nullptr || regular->style!=ForceAscendantFactionScenario::DEMOLITION) { fail(); return; }
		const bool large=regular->layout==ForceAscendantFactionScenario::IMPERIAL_LARGE;
		buildingTemplate = large ? "object/building/general/bunker_imperial_01.iff" : "object/building/military/pirate_warehouse.iff";
		objectiveCellNumber = large ? 9 : 3;
		objectiveX = large ? 2.f : 0.f; objectiveZ = large ? -13.75f : .3f; objectiveY = large ? -17.49f : -6.f;
		exteriorRadius = large ? 22.f : 18.f;
		buildingName = regular->label;
		objectiveName = "Mission Demolition Target";
		briefing = String(regular->label) + ": defeat every defender, enter the facility, and plant the demolition charge.";
		break; }
	default:
		error("invalid Force Ascendant destroy scenario template " + lairTemplate);
		fail();
		return;
	}

	if (eliteScenario) {
		buildingName = imperialDefenders ? "Imperial Elite Operations Bunker" : "Rebel Elite Operations Bunker";
		objectiveName = "Elite Operations Bunker Demolition Target";
		briefing = imperialDefenders ?
				"Alliance Intelligence has located an Imperial Elite Operations Bunker. Defeat its elite battlefield troops, High General, and two Dark Jedi Knights. Plant the charge at the final-room terminal; you have 30 seconds to evacuate." :
				"Imperial Intelligence has located a Rebel Elite Operations Bunker. Defeat its elite battlefield troops, High General, and two Light Jedi Knights. Plant the charge at the armory terminal; you have 30 seconds to evacuate.";
	}

	if (assault != nullptr) {
		buildingName = assault->label;
		objectiveName = "Jedi Master Assault Demolition Target";
		briefing = "Defeat all fifteen Jedi Masters and the named commander in the final room. Then plant the demolition charge at the final-room terminal; you have 30 seconds to evacuate.";
	}

	ManagedReference<BuildingObject*> building = zone->getZoneServer()->createObject(
			buildingTemplate.hashCode(), 0).castTo<BuildingObject*>();

	if (building == nullptr) {
		error("unable to create Force Ascendant scenario building " + buildingTemplate);
		player->sendSystemMessage("Command lost contact with the target facility. The mission has been aborted.");
		fail();
		return;
	}

	{
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		building->initializePosition(x, z, y);
		building->setCustomObjectName(buildingName, false);
		building->setMissionScenarioStructure(true);
		building->setPublicStructure(true);
		building->createCellObjects();
		zone->transferObject(building, -1, true);
	}

	scenarioBuilding = building;
	scenarioSpawnReserved = false;

	// Validate the full shipped interior before any large-bunker NPC can use it.
	int requiredBunkerCells = rebelBunker ? 18 : (imperialBunker ? 9 :
			(scenarioType == HUTT_EXPEDITIONARY_BARGE ? 1 :
			((scenarioType == JAWA_SANDCRAWLER || scenarioType == JAWA_WARBAND_SANDCRAWLER) ? 3 : (scenarioType == REGULAR_DEMOLITION && ForceAscendantRegularScenario::find(lairTemplate)->layout==ForceAscendantFactionScenario::IMPERIAL_LARGE ? 9 : (scenarioType == REGULAR_DEMOLITION ? 3 : 0)))));
	for (int cellNumber = 1; cellNumber <= requiredBunkerCells; ++cellNumber) {
		if (building->getCell(cellNumber) == nullptr) {
			error("Force Ascendant command bunker is missing expected cell " + String::valueOf(cellNumber));
			player->sendSystemMessage("Command received an invalid bunker layout. The mission has been aborted.");
			fail();
			return;
		}
	}

	// The YT-1300's lower entrance and upper interior share one vertical cell.
	// Spawn only its proven lift pair; never create the player structure
	// terminal, sign, ownership, maintenance, or deed children in a mission.
	if (scenarioType == IMPERIAL_REBEL_GROUNDED_FREIGHTER) {
		CellObject* elevatorCell = building->getCell(7);
		if (elevatorCell == nullptr) {
			error("Force Ascendant YT-1300 scenario is missing expected elevator cell 7");
			fail();
			return;
		}

		String elevatorUp = "object/tangible/terminal/terminal_elevator_up.iff";
		String elevatorDown = "object/tangible/terminal/terminal_elevator_down.iff";
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		building->spawnChildSceneObject(elevatorUp, -2.66109f, -0.513074f, 0.0544102f,
				elevatorCell->getObjectID(), -0.707107f, 0.f, 0.707107f, 0.f);
		building->spawnChildSceneObject(elevatorDown, -2.65908f, 5.39344f, -0.0155522f,
				elevatorCell->getObjectID(), -0.707107f, 0.f, 0.707107f, 0.f);
	}

	if (scenarioType == HUTT_EXPEDITIONARY_BARGE) {
		// Exactly the player-accepted lift pair, never the house's management children.
		uint64 cellID = building->getCell(1)->getObjectID();
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		String elevatorUp = "object/tangible/terminal/terminal_elevator_up.iff";
		String elevatorDown = "object/tangible/terminal/terminal_elevator_down.iff";
		building->spawnChildSceneObject(elevatorUp,
				-0.150416f, 0.40893f, -0.349841f, cellID, -4.37114e-08f, 0.f, 1.f, 0.f);
		building->spawnChildSceneObject(elevatorDown,
				0.f, 16.1126f, -0.349841f, cellID, -4.37114e-08f, 0.f, 1.f, 0.f);
	}

	CellObject* objectiveCell = building->getCell(objectiveCellNumber);
	if (objectiveCell == nullptr) {
		error("Force Ascendant scenario is missing expected objective cell " + String::valueOf(objectiveCellNumber));
		player->sendSystemMessage("Command received an invalid target layout. The mission has been aborted.");
		fail();
		return;
	}

	ManagedReference<SceneObject*> terminal = zone->getZoneServer()->createObject(
			STRING_HASHCODE("object/tangible/terminal/terminal_destructible_building.iff"), 0);

	if (terminal == nullptr) {
		error("unable to create Force Ascendant scenario demolition terminal");
		player->sendSystemMessage("The demolition target could not be initialized. The mission has been aborted.");
		fail();
		return;
	}

	ManagedReference<MissionObserver*> observer = new MissionObserver(_this.getReferenceUnsafeStaticCast());
	addObserver(observer, true);

	bool terminalTransferred = false;
	{
		Locker terminalLocker(terminal, _this.getReferenceUnsafeStaticCast());
		terminal->initializePosition(objectiveX, objectiveZ, objectiveY);
		terminal->setDirection(objectiveOw, 0.f, objectiveOy, 0.f);
		terminal->setCustomObjectName(objectiveName, false);
		terminal->setContainerOwnerID(player->getObjectID());
		terminal->setObjectMenuComponent("ForceAscendantFactionBunkerTerminalMenuComponent");
		terminal->registerObserver(ObserverEventType::OBJECTREMOVEDFROMZONE, observer);

		Locker cellLocker(objectiveCell, terminal);
		terminalTransferred = objectiveCell->transferObject(terminal, -1, true);
	}

	if (!terminalTransferred) {
		error("unable to transfer Force Ascendant demolition terminal into objective cell");
		player->sendSystemMessage("The demolition target could not be placed. The mission has been aborted.");
		fail();
		return;
	}

	scenarioTerminal = terminal;

	if (assault != nullptr) {
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		const int bossChoice = System::random(2);
		const auto& points = VluJediMasterAssault::points(*assault);
		for (int i=0; i<VluJediMasterAssault::DEFENDER_COUNT; ++i) {
			const auto& point = points[i];
			CellObject* cell = building->getCell(point.cell);
			if (cell == nullptr) { fail(); return; }
			String mobile = VluJediMasterAssault::mobile(*assault, i, bossChoice);
			building->spawnChildCreature(mobile, 0, point.x, point.z, point.y, 180.f, cell->getObjectID());
		}
		// A partial roster must never leave a farmable or completable bunker.
		if (building->getRegisteredChildCreatureCount() != VluJediMasterAssault::DEFENDER_COUNT) {
			player->sendSystemMessage("The assault roster could not be deployed. Your mission has been aborted.");
			fail(); return;
		}
	} else if (scenarioType == REGULAR_DEMOLITION) {
		const auto* regular=ForceAscendantRegularScenario::find(lairTemplate);
		if (regular==nullptr) { fail(); return; }
		// Native demolition owns these exact child creatures; never use fieldDefenders.
		const float exterior[][2]={{-18,-10},{18,-10},{-18,10},{18,10},{0,-18},{-22,0},{22,0}};
		const float interior[][2]={{0,-3},{-.75f,-1.5f},{.75f,-1.5f},{-.75f,0},{.75f,0},{-.75f,1.5f},{.75f,1.5f},{0,2.8f}};
		CellObject* cell=building->getCell(objectiveCellNumber);
		if (cell==nullptr) { fail(); return; }
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		for (int i=0;i<regular->count;++i) {
			String mobile=regular->roster[i];
			if (i<7) building->spawnChildCreature(mobile,0,x+exterior[i][0],z,y+exterior[i][1],180.f,0);
			else if (regular->layout == ForceAscendantFactionScenario::IMPERIAL_LARGE) {
				// Reuse the verified multi-floor bunker points, not warehouse
				// offsets at z=.3 in the underground final room.
				const auto& p = ForceAscendantFactionScenario::imperialRooms[i-7];
				building->spawnChildCreature(mobile,0,p.x,p.z,p.y,180.f,building->getCell(p.cell)->getObjectID());
			} else { const auto& p=interior[i-7]; building->spawnChildCreature(mobile,0,p[0],.3f,p[1],180.f,cell->getObjectID()); }
		}
	} else if (underworldScenario) {
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		struct Defender { const char* name; int cell; float x; float z; float y; };
		const auto tier = ForceAscendantMissionTiers::find(lairTemplate);
		int tierDefenderIndex = 0;
		auto spawn = [&](const Defender& npc) {
			String mobile = npc.name;
			if (tier != nullptr && tier->roster[0] != 0) {
				// Roster-bearing legacy tier aliases override defenders; additive underworld aliases retain proven native defenders.
				const int finalIndex = scenarioType == HUTT_EXPEDITIONARY_BARGE || scenarioType == BLACK_SUN_DEPOT ? 11 : scenarioType == DEATH_WATCH_BUNKER ? 9 : 13;
				mobile = ForceAscendantMissionTiers::mobile(*tier, tierDefenderIndex, tierDefenderIndex == finalIndex);
				++tierDefenderIndex;
			}
			if (npc.cell == 0)
				building->spawnChildCreature(mobile, 0, x + npc.x, z, y + npc.y, 180.f, 0);
			else
				building->spawnChildCreature(mobile, 0, npc.x, npc.z, npc.y, 180.f, building->getCell(npc.cell)->getObjectID());
		};
		if (scenarioType == HUTT_EXPEDITIONARY_BARGE) {
			const Defender defenders[] = {
				{"elite_hutt_expeditionary_member",0,-40,0,-22}, {"elite_hutt_expeditionary_member",0,40,0,-22},
				{"elite_hutt_expeditionary_surveyor",0,-40,0,22}, {"elite_hutt_expeditionary_surveyor",0,40,0,22},
				{"elite_hutt_expeditionary_member",0,0,0,-40},
				{"elite_hutt_expeditionary_member",1,-3,16.109f,-15}, {"elite_hutt_expeditionary_surveyor",1,3,16.13f,-9},
				{"elite_hutt_expeditionary_member",1,-3,14.681f,6}, {"elite_hutt_expeditionary_surveyor",1,3,14.73f,9},
				{"elite_hutt_expeditionary_member",1,-3,14.756f,15}, {"elite_hutt_expeditionary_surveyor",1,3,14.756f,15},
				{"elite_hutt_expeditionary_leader",1,0,14.762f,18}
			};
			for (const auto& npc : defenders) spawn(npc);
		} else if (scenarioType == BLACK_SUN_DEPOT) {
			const Defender defenders[] = {
				{"mission_black_sun_thug",0,-18,0,-10}, {"mission_black_sun_thug",0,18,0,-10},
				{"mission_black_sun_guard",0,-18,0,10}, {"mission_black_sun_henchman",0,18,0,10},
				{"mission_black_sun_thug",0,0,0,-18},
				{"mission_black_sun_assassin",3,0,.3f,-3}, {"mission_black_sun_guard",3,-.75f,.3f,-1.5f},
				{"mission_black_sun_henchman",3,.75f,.3f,-1.5f}, {"mission_black_sun_guard",3,-.75f,.3f,0},
				{"mission_black_sun_thug",3,.75f,.3f,0}, {"mission_black_sun_thug",3,-.75f,.3f,1.5f},
				{"mission_black_sun_henchman",3,.75f,.3f,1.5f}
			};
			for (const auto& npc : defenders) spawn(npc);
		} else if (scenarioType == DEATH_WATCH_BUNKER) {
			const Defender defenders[] = {
				{"mission_death_watch_wraith",0,-22,0,-12}, {"mission_death_watch_wraith",0,22,0,-12},
				{"mission_death_watch_s_battle_droid",0,-22,0,12}, {"mission_death_watch_s_battle_droid",0,22,0,12},
				{"mission_death_watch_wraith",2,-3,.25f,0}, {"mission_death_watch_s_battle_droid",3,3,.25f,-4},
				{"mission_death_watch_ghost",5,-6,-6.75f,-8}, {"mission_death_watch_s_battle_droid",6,3,-6.767f,-15},
				{"mission_death_watch_wraith",9,-2,-13.75f,-13}, {"mission_death_watch_bloodguard",9,2,-13.75f,-16}
			};
			for (const auto& npc : defenders) spawn(npc);
		} else {
			bool warband = scenarioType == JAWA_WARBAND_SANDCRAWLER;
			const char* trooper = warband ? "jawa_protector" : "jawa_henchman";
			const char* scout = warband ? "jawa_avenger" : "jawa_thief";
			const char* sergeant = warband ? "jawa_warlord" : "jawa_engineer";
			const char* commando = warband ? "jawa_healer" : "jawa_protector";
			const char* leader = warband ? "jawa_avenger" : "jawa_leader";
			const Defender defenders[] = {
				{trooper,0,-32,0,-18}, {trooper,0,32,0,-18}, {scout,0,-32,0,18}, {sergeant,0,32,0,18},
				{trooper,0,0,0,-32}, {scout,0,-36,0,0}, {commando,0,36,0,0},
				{scout,2,-3,9.29876f,-12}, {trooper,2,0,9.29876f,-9},
				{commando,3,-3,9.29876f,0}, {sergeant,3,3,9.29876f,3},
				{trooper,3,-3,9.29876f,6}, {commando,3,3,9.29876f,9}, {leader,3,0,9.29876f,12}
			};
			for (const auto& npc : defenders) spawn(npc);
		}
	}

	if (!underworldScenario && assault == nullptr) {
		Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
		String trooper = imperialDefenders ? "stormtrooper" : "rebel_trooper";
		String scout = imperialDefenders ? "stormtrooper_sniper" : "rebel_scout";
		String sergeant = imperialDefenders ? "stormtrooper_squad_leader" : "rebel_sergeant";
		String commando = imperialDefenders ? "stormtrooper_commando" : "rebel_commando";
		String colonel = imperialDefenders ? "imperial_colonel" : "rebel_colonel";
		String knight;
		String heavy;
		String support;
		String sithHunter = "sith_hunter_trooper";
		if (eliteScenario) {
			// Use all six active GCW battlefield infantry roles, not only the
			// highest-CL heavy type. Preserve each donor's combat and loot profile.
			trooper = imperialDefenders ? "fbase_stormtrooper_rifleman_extreme" : "fbase_rebel_soldier_extreme";
			scout = imperialDefenders ? "fbase_stormtrooper_sniper_extreme" : "fbase_rebel_rifleman_extreme";
			sergeant = imperialDefenders ? "fbase_stormtrooper_captain_extreme" : "fbase_rebel_army_captain_extreme";
			commando = imperialDefenders ? "fbase_storm_commando_extreme" : "fbase_rebel_commando_extreme";
			heavy = imperialDefenders ? "fbase_elite_dark_trooper_extreme" : "fbase_rebel_elite_heavy_trooper_extreme";
			support = imperialDefenders ? "fbase_stormtrooper_medic_extreme" : "fbase_rebel_grenadier_extreme";
			colonel = imperialDefenders ? "force_ascendant_imperial_elite_high_general" : "force_ascendant_rebel_elite_high_general";
			knight = imperialDefenders ? "force_ascendant_imperial_bunker_dark_jedi_knight" : "light_jedi_knight";
		}

		// Ship tiers replace role templates only: retain the player-verified
		// cell coordinates, commander position and 14-defender lifecycle.
		if (scenarioType == IMPERIAL_REBEL_GROUNDED_FREIGHTER || scenarioType == REBEL_IMPERIAL_ATAT) {
			if (const auto tier = ForceAscendantMissionTiers::find(lairTemplate)) {
				trooper = ForceAscendantMissionTiers::mobile(*tier, 0, false);
				scout = ForceAscendantMissionTiers::mobile(*tier, 1, false);
				sergeant = ForceAscendantMissionTiers::mobile(*tier, 2, false);
				commando = ForceAscendantMissionTiers::mobile(*tier, 3, false);
				colonel = ForceAscendantMissionTiers::mobile(*tier, 0, true);
			}
		}

		// Exterior guards scale outward with the verified footprint of each donor.
		building->spawnChildCreature(trooper, 0, x - exteriorRadius, z, y - exteriorRadius * 0.55f, 45.f, 0);
		building->spawnChildCreature(trooper, 0, x + exteriorRadius, z, y - exteriorRadius * 0.55f, 315.f, 0);
		building->spawnChildCreature(eliteScenario ? heavy : scout, 0, x - exteriorRadius, z, y + exteriorRadius * 0.55f, 135.f, 0);
		building->spawnChildCreature(sergeant, 0, x + exteriorRadius, z, y + exteriorRadius * 0.55f, 225.f, 0);
		building->spawnChildCreature(eliteScenario ? support : trooper, 0, x, z, y - exteriorRadius, 0.f, 0);
		building->spawnChildCreature(scout, 0, x - exteriorRadius * 1.15f, z, y, 90.f, 0);
		building->spawnChildCreature(commando, 0, x + exteriorRadius * 1.15f, z, y, 270.f, 0);

		if (scenarioType == IMPERIAL_REBEL_GROUNDED_FREIGHTER) {
			// Coordinates are sampled from the active YT-1300 collision floors.
			building->spawnChildCreature(commando, 0, 12.f, 5.36f, 0.f, 180.f, building->getCell(1)->getObjectID());
			building->spawnChildCreature(scout, 0, 12.8f, 7.1f, 11.5f, 180.f, building->getCell(2)->getObjectID());
			building->spawnChildCreature(sergeant, 0, 2.f, 5.12f, 8.f, 180.f, building->getCell(3)->getObjectID());
			building->spawnChildCreature(trooper, 0, -7.f, 5.36f, 3.f, 180.f, building->getCell(4)->getObjectID());
			building->spawnChildCreature(colonel, 0, -5.f, 5.26f, -5.f, 180.f, building->getCell(5)->getObjectID());
			building->spawnChildCreature(commando, 0, -8.f, 5.26f, -6.f, 180.f, building->getCell(5)->getObjectID());
			building->spawnChildCreature(trooper, 0, 5.f, 5.26f, -6.f, 180.f, building->getCell(6)->getObjectID());
		} else if (scenarioType == REBEL_IMPERIAL_ATAT) {
			// Body/head positions come directly from the active AT-AT floor meshes.
			uint64 bodyCellID = building->getCell(1)->getObjectID();
			uint64 headCellID = building->getCell(2)->getObjectID();
			building->spawnChildCreature(trooper, 0, -2.f, 18.07f, 5.f, 180.f, bodyCellID);
			building->spawnChildCreature(trooper, 0, 2.f, 18.07f, 5.f, 180.f, bodyCellID);
			building->spawnChildCreature(scout, 0, -2.f, 18.07f, 0.f, 180.f, bodyCellID);
			building->spawnChildCreature(sergeant, 0, 2.f, 18.07f, 0.f, 180.f, bodyCellID);
			building->spawnChildCreature(commando, 0, 0.f, 18.07f, -10.8f, 180.f, bodyCellID);
			building->spawnChildCreature(colonel, 0, -2.3f, 15.51f, 25.7f, 180.f, headCellID);
			building->spawnChildCreature(commando, 0, 0.f, 15.51f, 23.8f, 180.f, headCellID);
		} else if (rebelBunker) {
			// Positions checked against each active client cell's collision floor.
			building->spawnChildCreature(eliteScenario ? sithHunter : trooper, 0, -5.f, 0.125f, 0.f, 180.f, building->getCell(2)->getObjectID());
			building->spawnChildCreature(sergeant, 0, 3.f, -6.f, 12.f, 180.f, building->getCell(4)->getObjectID());
			building->spawnChildCreature(scout, 0, 18.f, -6.f, 12.f, 180.f, building->getCell(5)->getObjectID());
			building->spawnChildCreature(trooper, 0, -12.f, -6.f, 12.f, 180.f, building->getCell(6)->getObjectID());
			building->spawnChildCreature(commando, 0, 3.f, -10.f, 40.f, 180.f, building->getCell(8)->getObjectID());
			building->spawnChildCreature(eliteScenario ? heavy : trooper, 0, 13.f, -10.f, 42.f, 180.f, building->getCell(9)->getObjectID());
			building->spawnChildCreature(eliteScenario ? support : scout, 0, -7.f, -10.f, 42.f, 180.f, building->getCell(11)->getObjectID());
			building->spawnChildCreature(eliteScenario ? sithHunter : sergeant, 0, -16.f, -10.f, 56.f, 180.f, building->getCell(13)->getObjectID());
			building->spawnChildCreature(trooper, 0, 22.f, -10.f, 56.f, 180.f, building->getCell(14)->getObjectID());
			building->spawnChildCreature(commando, 0, 22.f, -10.f, 68.f, 180.f, building->getCell(14)->getObjectID());
			building->spawnChildCreature(colonel, 0, 6.f, -10.f, 77.f, 180.f, building->getCell(17)->getObjectID());
			building->spawnChildCreature(eliteScenario ? knight : commando, 0, 0.f, -10.f, 74.f, 180.f, building->getCell(17)->getObjectID());
			if (eliteScenario)
				building->spawnChildCreature(knight, 0, 6.f, -10.f, 72.f, 180.f, building->getCell(17)->getObjectID());
			else
				building->spawnChildCreature(trooper, 0, 3.f, -10.f, 56.f, 180.f, building->getCell(18)->getObjectID());
		} else if (imperialBunker) {
			building->spawnChildCreature(trooper, 0, -3.f, 0.25f, 0.f, 180.f, building->getCell(2)->getObjectID());
			building->spawnChildCreature(scout, 0, 3.f, 0.25f, -4.f, 180.f, building->getCell(3)->getObjectID());
			building->spawnChildCreature(sergeant, 0, -6.f, -6.75f, -4.f, 180.f, building->getCell(5)->getObjectID());
			building->spawnChildCreature(trooper, 0, -6.f, -6.75f, -8.f, 180.f, building->getCell(5)->getObjectID());
			building->spawnChildCreature(commando, 0, -4.f, -6.767f, -15.f, 180.f, building->getCell(6)->getObjectID());
			building->spawnChildCreature(eliteScenario ? heavy : trooper, 0, 3.f, -6.767f, -15.f, 180.f, building->getCell(6)->getObjectID());
			building->spawnChildCreature(eliteScenario ? support : scout, 0, 5.f, -6.75f, -6.f, 180.f, building->getCell(7)->getObjectID());
			building->spawnChildCreature(sergeant, 0, 5.f, -6.75f, -2.f, 180.f, building->getCell(7)->getObjectID());
			building->spawnChildCreature(trooper, 0, -7.f, -13.75f, -5.f, 180.f, building->getCell(9)->getObjectID());
			building->spawnChildCreature(commando, 0, -2.f, -13.75f, -5.f, 180.f, building->getCell(9)->getObjectID());
			building->spawnChildCreature(eliteScenario ? knight : trooper, 0, -7.f, -13.75f, -13.f, 180.f, building->getCell(9)->getObjectID());
			building->spawnChildCreature(eliteScenario ? knight : commando, 0, -2.f, -13.75f, -13.f, 180.f, building->getCell(9)->getObjectID());
			building->spawnChildCreature(colonel, 0, 2.f, -13.75f, -16.f, 180.f, building->getCell(9)->getObjectID());
		} else {
			// The pirate warehouse's cell 3 floor is only 3.5 meters wide.
			uint64 cellID = objectiveCell->getObjectID();
			building->spawnChildCreature(colonel, 0, 0.f, 0.3f, -3.f, 180.f, cellID);
			building->spawnChildCreature(commando, 0, -0.75f, 0.3f, -1.5f, 180.f, cellID);
			building->spawnChildCreature(sergeant, 0, 0.75f, 0.3f, -1.5f, 180.f, cellID);
			building->spawnChildCreature(scout, 0, -0.75f, 0.3f, 0.f, 180.f, cellID);
			building->spawnChildCreature(trooper, 0, 0.75f, 0.3f, 0.f, 180.f, cellID);
			building->spawnChildCreature(trooper, 0, -0.75f, 0.3f, 1.5f, 180.f, cellID);
			building->spawnChildCreature(commando, 0, 0.75f, 0.3f, 1.5f, 180.f, cellID);
		}
	}
	std::vector<uint64_t> knightRaidCells;
	for (int i = 1; i <= building->getTotalCellNumber(); ++i)
		if (building->getCell(i) != nullptr)
			knightRaidCells.push_back(building->getCell(i)->getObjectID());
	if (!KnightRaids::WorldService::instance().registerMissionParent(building,
			knightRaidCells, fieldExitX, fieldExitZ, fieldExitY)) {
		fail();
		return;
	}

	player->sendSystemMessage(briefing);
}

void DestroyMissionObjectiveImplementation::abort() {
	++placementEpoch;
	placementRetryPending = false;
	MissionObjectiveImplementation::abort();

	if (isForceAscendantDestroyScenario()) {
		cleanupForceAscendantDestroyScenario(true);
		return;
	}

	if (hasObservers()) {
		ManagedReference<MissionObserver*> observer = getObserver(0);

		ManagedReference<CreatureObject*> player = getPlayerOwner();

		ManagedReference<LairObject*> lair = lairObject;

		if (lair != nullptr) {
			Locker locker(lair);

			lair->dropObserver(ObserverEventType::OBJECTDESTRUCTION, observer);
			lair->destroyObjectFromWorld(true);

			lair = nullptr;

			dropObserver(observer, true);
		}
			//spawnActiveArea->destroyObjectFromDatabase(true);
	}

	ManagedReference<MissionSpawnActiveArea* > spawnActiveArea = this->spawnActiveArea;

	if (spawnActiveArea != nullptr) {
		Locker locker(spawnActiveArea);

		spawnActiveArea->destroyObjectFromWorld(true);
	}
}

void DestroyMissionObjectiveImplementation::complete() {

	MissionObjectiveImplementation::complete();
}

int DestroyMissionObjectiveImplementation::notifyObserverEvent(MissionObserver* observer, uint32 eventType, Observable* observable, ManagedObject* arg1, int64 arg2) {
	if (isForceAscendantDestroyScenario() && eventType == ObserverEventType::OBJECTREMOVEDFROMZONE &&
			observable == scenarioTerminal.get()) {
		scenarioTerminal = nullptr;
		cleanupForceAscendantDestroyScenario(true);
		complete();
		return 1;
	}

	if (eventType == ObserverEventType::OBJECTDESTRUCTION) {

		complete();

		return 1;
	}

	return 0;
}

Vector3 DestroyMissionObjectiveImplementation::getEndPosition() {
	ManagedReference<MissionObject* > mission = this->mission.get();

	Vector3 missionEndPoint;

	if(mission == nullptr)
		return missionEndPoint;

	missionEndPoint.setX(mission->getStartPositionX());
	missionEndPoint.setY(mission->getStartPositionY());

	Zone* zone = getPlayerOwner()->getZone();

	if (zone != nullptr) {
		missionEndPoint.setZ(zone->getHeight(missionEndPoint.getX(), missionEndPoint.getY()));
	}

	return missionEndPoint;
}
