/* Force Ascendant mission-owned field operations. Existing demolition paths
 * deliberately remain in DestroyMissionObjectiveImplementation.cpp. */
#include "server/zone/objects/mission/DestroyMissionObjective.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/ForceAscendantFieldMissionConfig.h"
#include "server/zone/objects/mission/ForceAscendantMissionPlacement.h"
#include "server/zone/objects/mission/ForceAscendantMissionSite.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/waypoint/WaypointObject.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/frs/KnightRaidWorldService.h"
#include "server/zone/managers/creature/CreatureManager.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "server/zone/packets/scene/PlayClientEffectLocMessage.h"
#include "server/zone/objects/scene/variables/ContainerPermissions.h"

using namespace ForceAscendantFieldMission;

int DestroyMissionObjectiveImplementation::getForceAscendantFieldType() {
    return ForceAscendantFieldMission::kind(lairTemplate);
}

SceneObject* DestroyMissionObjectiveImplementation::createFieldScene(Zone* zone,
        const String& path, float x, float z, float y, int cell) {
    const bool factionOperation=ForceAscendantFieldMission::isTrackedOperation(getForceAscendantFieldType());
    const uint64 epoch=fieldEpoch;
    auto object = zone->getZoneServer()->createObject(path.hashCode(), 0);
    if (object == nullptr) return nullptr;
    // Register before transfer: even a failed transfer is owned by cleanup.
    fieldObjects.add(object);
    Locker locker(object, _this.getReferenceUnsafeStaticCast());
    if (factionOperation && epoch!=fieldEpoch) return nullptr;
    object->initializePosition(x, z, y);
    bool transferred = false;
    if (cell > 0 && scenarioBuilding != nullptr) {
        auto targetCell = scenarioBuilding->getCell(cell);
        if (targetCell != nullptr) {
            Locker cellLocker(targetCell, object);
            transferred = targetCell->transferObject(object, -1, true);
        }
    } else if (cell == 0) {
        transferred = zone->transferObject(object, -1, true);
    }
    if (factionOperation && epoch!=fieldEpoch) {
        object->destroyObjectFromWorld(true);
        object->destroyObjectFromDatabase(true);
        return nullptr;
    }
    // NEVER call createChildObjects on a player/city building.
    return transferred ? object.get() : nullptr;
}

CreatureObject* DestroyMissionObjectiveImplementation::createFieldMobile(Zone* zone,
        const String& mobile, float x, float z, float y, int cell, bool defender) {
    const bool factionOperation=ForceAscendantFieldMission::isTrackedOperation(getForceAscendantFieldType());
    const uint64 epoch=fieldEpoch;
    uint64 cellID = 0;
    if (cell > 0) {
        if (scenarioBuilding == nullptr || scenarioBuilding->getCell(cell) == nullptr) return nullptr;
        cellID = scenarioBuilding->getCell(cell)->getObjectID();
    } else {
        z = zone->getHeight(x, y);
    }
    ManagedReference<CreatureObject*> creature = zone->getCreatureManager()->spawnCreatureWithAi(
        mobile.hashCode(), x, z, y, cellID, false);
    if (creature == nullptr) return nullptr;
    fieldObjects.add(creature.get());
    if (defender) fieldDefenders.add(creature);
    Locker locker(creature, _this.getReferenceUnsafeStaticCast());
    auto ai = creature->asAiAgent();
    if (factionOperation && epoch!=fieldEpoch) {
        if (ai) ai->setRespawnTimer(0);
        creature->destroyObjectFromWorld(true);
        creature->destroyObjectFromDatabase(true);
        return nullptr;
    }
    if (ai != nullptr) {
        ai->setRespawnTimer(0);
        ai->setDespawnOnNoPlayerInRange(false);
        if (!defender) ai->setCreatureBitmask(0);
    }
    if (!defender) {
        // Recovery actors are unattackable and never count as defenders.
        creature->setPvpStatusBitmask(0);
        creature->setFaction(0);
    }
    return creature;
}

bool DestroyMissionObjectiveImplementation::evacuateFieldBuilding() {
    if (scenarioBuilding == nullptr) return true;
    const bool factionOperation=ForceAscendantFieldMission::isTrackedOperation(getForceAscendantFieldType());
    const uint64 epoch=fieldEpoch;
    ManagedReference<BuildingObject*> building=scenarioBuilding;
    Locker buildingLocker(building, _this.getReferenceUnsafeStaticCast());
    if (factionOperation && (epoch!=fieldEpoch || building!=scenarioBuilding)) return false;
    for (int i = 1; i <= building->getTotalCellNumber(); ++i) {
        auto cell = building->getCell(i);
        if (cell == nullptr) continue;
        for (int j = cell->getContainerObjectsSize() - 1; j >= 0; --j) {
            ManagedReference<SceneObject*> occupant = cell->getContainerObject(j);
            if (occupant == nullptr || (!occupant->isPlayerCreature() && !occupant->isPet())) continue;
            Locker occupantLocker(occupant, building);
            if (factionOperation && (epoch!=fieldEpoch || building!=scenarioBuilding)) return false;
            occupant->teleport(fieldExitX, fieldExitZ, fieldExitY, 0);
            if (occupant->getParentID() != 0) {
                error("Field mission evacuation failed; refusing cell removal");
                return false;
            }
        }
    }
    return true;
}

bool DestroyMissionObjectiveImplementation::cleanupForceAscendantFieldMission() {
    // This method is also called after restart. A persisted item must be
	if (scenarioBuilding != nullptr &&
			!KnightRaids::WorldService::instance().prepareMissionParentCleanup(
					scenarioBuilding)) {
		ManagedReference<DestroyMissionObjective*> self = _this.getReferenceUnsafeStaticCast();
		Core::getTaskManager()->scheduleTask([self] {
			Locker retryLocker(self);
			self->cleanupForceAscendantDestroyScenario(true);
		}, "KnightRaidMissionParentCleanupRetry", 1000);
		return false;
    // removed even when all transient encounter state is already empty.
	}
    ++fieldEpoch;
    const uint64 cleanupEpoch=fieldEpoch;
    const bool factionOperation=ForceAscendantFieldMission::isTrackedOperation(getForceAscendantFieldType());
    fieldPhase = INACTIVE;
    fieldTicks = 0;
    if (fieldItem != nullptr) {
        ManagedReference<SceneObject*> item = fieldItem;
        fieldItem = nullptr;
        Locker locker(item, _this.getReferenceUnsafeStaticCast());
        item->destroyObjectFromWorld(true);
        item->destroyObjectFromDatabase(true);
    }
    if (getForceAscendantFieldType() == NONE) return true;
    if (!evacuateFieldBuilding()) {
        // Keep a strong mission reference and retry; never delete occupied
        // cells even if abandonment has already removed the datapad entry.
        ManagedReference<DestroyMissionObjective*> self = _this.getReferenceUnsafeStaticCast();
        Core::getTaskManager()->scheduleTask([self,cleanupEpoch,factionOperation] {
            Locker retryLocker(self);
            if (factionOperation && self->getFieldEpoch()!=cleanupEpoch) return;
            self->cleanupForceAscendantDestroyScenario(true);
        }, "ForceAscendantFieldEvacuationRetry", 1000);
        return false;
    }
    if (factionOperation && fieldEpoch!=cleanupEpoch) return false;
    auto cleanupObjects=fieldObjects;
    for (int i = cleanupObjects.size() - 1; i >= 0; --i) {
        auto object = cleanupObjects.get(i);
        if (object == nullptr || object == scenarioBuilding) continue;
        Locker locker(object, _this.getReferenceUnsafeStaticCast());
        if (factionOperation && fieldEpoch!=cleanupEpoch) return false;
        if (object->isAiAgent()) object->asAiAgent()->setRespawnTimer(0);
        object->destroyObjectFromWorld(true);
        object->destroyObjectFromDatabase(true);
    }
    if (factionOperation && fieldEpoch!=cleanupEpoch) return false;
    fieldObjects.removeAll();
    fieldDefenders.removeAll();
    factionTargets.removeAll();
    fieldOfficer = nullptr;
    fieldShuttle = nullptr;
    fieldContact = nullptr;
    fieldTarget = nullptr;
    fieldCargo = nullptr;
    // Building/cells are removed by the existing native cleanup, after this
    // function has evacuated occupants and removed all our tracked children.
    return true;
}

bool DestroyMissionObjectiveImplementation::findForceAscendantFieldExit(Zone* zone, float x, float y) {
    if (zone == nullptr) return false;
    const bool found=ForceAscendantMissionSite::exit(zone,lairTemplate,x,y,fieldExitX,fieldExitY);
    if (found) fieldExitZ=zone->getHeight(fieldExitX,fieldExitY);
    return found;
}

void DestroyMissionObjectiveImplementation::spawnForceAscendantFieldMission(Zone* zone, float x, float z, float y) {
    if (ForceAscendantFieldMission::isTrackedOperation(getForceAscendantFieldType())) {
        spawnFactionOperation(zone,x,z,y);
        return;
    }
    auto owner = getPlayerOwner();
    auto contract = mission.get();
    const int type = getForceAscendantFieldType();
    if (owner == nullptr || contract == nullptr || type == NONE) { fail(); return; }
    if (type >= GUILDHALL && zone->getZoneName() != "tatooine") { fail(); return; }
    // Site and extraction point were validated together by the bounded
    // placement search, before the native site reservation was committed.

    ++fieldEpoch;
    fieldPhase = DEFENDERS;
    fieldTicks = 0;
    bool ok = true;
    if (type >= GUILDHALL) {
        String path = type == GUILDHALL ? "object/building/player/force_ascendant_mission_guildhall.iff" :
            type == CANTINA ? "object/building/player/force_ascendant_mission_cantina.iff" :
            "object/building/general/force_ascendant_mission_research.iff";
        scenarioBuilding = zone->getZoneServer()->createObject(path.hashCode(), 0).castTo<BuildingObject*>();
        if (scenarioBuilding == nullptr) { fail(); return; }
        Locker locker(scenarioBuilding, _this.getReferenceUnsafeStaticCast());
        scenarioBuilding->initializePosition(x,z,y);
        scenarioBuilding->setMissionScenarioStructure(true);
        scenarioBuilding->setPublicStructure(true);
        scenarioBuilding->createCellObjects();
        ok = zone->transferObject(scenarioBuilding, -1, true);
    } else if (type == XWING) {
        fieldTarget = createFieldScene(zone, "object/static/structure/general/xwing.iff", x,z,y);
        fieldCargo = createFieldScene(zone,"object/tangible/container/drum/large_plain_crate_s01.iff",x+8.f,zone->getHeight(x+8.f,y),y);
        ok = fieldTarget != nullptr && fieldCargo != nullptr;
        if (fieldCargo != nullptr) {
            Locker cargoLocker(fieldCargo, _this.getReferenceUnsafeStaticCast());
            fieldCargo->setCustomObjectName("Sealed Rebel Contraband",true);
            fieldCargo->setObjectMenuComponent("ForceAscendantFieldCargoMenuComponent");
            fieldCargo->setContainerInheritPermissionsFromParent(false);
            fieldCargo->setContainerDefaultDenyPermission(ContainerPermissions::MOVEIN);
            fieldCargo->setContainerDefaultDenyPermission(ContainerPermissions::MOVEOUT);
            fieldCargo->setContainerDefaultDenyPermission(ContainerPermissions::MOVECONTAINER);
            fieldCargo->setContainerDefaultDenyPermission(ContainerPermissions::OPEN);
        }
    } else {
        fieldShuttle = zone->getZoneServer()->createObject(
            STRING_HASHCODE("object/creature/npc/theme_park/lambda_shuttle.iff"),0).castTo<CreatureObject*>();
        if (fieldShuttle == nullptr) { fail(); return; }
        fieldObjects.add(fieldShuttle.get());
        Locker locker(fieldShuttle, _this.getReferenceUnsafeStaticCast());
        fieldShuttle->initializePosition(x,z,y);
        fieldShuttle->createChildObjects(); // Creature donor, never a building.
        fieldShuttle->setPosture(CreaturePosture::PRONE);
        fieldShuttle->setPvpStatusBitmask(0);
        ok = zone->transferObject(fieldShuttle,-1,true);
        fieldTarget = fieldShuttle;
    }
    if (!ok) { fail(); return; }

    const auto tier = ForceAscendantMissionTiers::find(lairTemplate);
    int tierDefenderIndex = 0;
    auto defender = [&](const char* mobile, int cell, float nx, float nz, float ny, bool leader = false) {
        String selected = mobile;
        if (tier != nullptr) {
            selected = ForceAscendantMissionTiers::mobile(*tier,tierDefenderIndex,leader);
            if (!leader) ++tierDefenderIndex;
        }
        auto creature = createFieldMobile(zone,selected,cell ? nx : x+nx,nz,cell ? ny : y+ny,cell,true);
        if (creature == nullptr) ok = false;
        return creature;
    };
    const char* regular = type == XWING ? "rebel_trooper" : type == LAMBDA ? "stormtrooper" :
        type == GUILDHALL ? "valarian_swooper" : "mercenary_aggro";
    const char* specialist = type == XWING ? "rebel_commando" : type == LAMBDA ? "stormtrooper_sniper" :
        type == GUILDHALL ? "valarian_thug" : "smuggler";
    for (int side : {-1,1}) {
        defender(regular,0,side*28.f,0,-18.f);
        defender(specialist,0,side*28.f,0,18.f);
    }
    if (needsKey(type)) {
        defender(regular,0,-12,0,-18);
        defender(specialist,0,12,0,-18);
        fieldOfficer = defender(type == XWING ? "rebel_colonel" : "imperial_colonel",0,0,0,-22,true);
    } else if (type == GUILDHALL) {
        defender(regular,2,-4,2.75f,10); defender(regular,2,5,2.75f,10);
        defender(regular,10,-6,1.654f,-6); defender(specialist,10,6,1.654f,-6);
        defender(regular,12,-1,-8.5f,-4); defender(specialist,12,2,-8.5f,-7);
        fieldOfficer = defender("valarian_swooper_leader",13,1,-8.5f,-18,true);
        defender(regular,13,-5,-8.5f,-15); defender(regular,13,7,-8.5f,-15);
        auto up = createFieldScene(zone,"object/tangible/terminal/terminal_elevator_up.iff",0,-8.5f,13.5f,9);
        auto down = createFieldScene(zone,"object/tangible/terminal/terminal_elevator_down.iff",0,2.75f,13.5f,9);
        ok = up != nullptr && down != nullptr && ok;
        for (auto lift : {up,down}) if (lift != nullptr) {
            Locker liftLocker(lift, _this.getReferenceUnsafeStaticCast());
            lift->updateDirection(M_PI);
        }
    } else if (type == CANTINA) {
        defender(regular,2,-5,.75f,1); defender(specialist,2,4,.75f,1);
        defender(regular,2,-5,-.25f,-8); defender(regular,2,7,-.25f,-8);
        fieldOfficer = defender("crimelord",2,4,-.25f,-11,true);
    } else {
        defender(regular,5,-2,-12,32); defender(specialist,5,10,-12,47);
        defender(regular,5,-8,-12,50); defender(regular,7,-70,-20,46);
        defender(specialist,7,-58,-20,52);
        defender(regular,8,-67,-20,8); defender(regular,8,-49,-20,17);
        fieldOfficer = defender("mercenary_aggro",8,-58,-20,17,true);
    }
    if (!ok || fieldOfficer == nullptr) { fail(); return; }
    if (tier == nullptr) {
        Locker locker(fieldOfficer, _this.getReferenceUnsafeStaticCast());
        fieldOfficer->setCustomObjectName(type == CANTINA ? "Cantina Crime Boss" :
            type == GUILDHALL ? "Valarian Swooper Captain" : type == RESEARCH ? "Research Security Chief" :
            type == XWING ? "Rebel Flight Colonel" : "Imperial Flight Colonel", true);
    }
    if (!killOnly(type)) {
        scenarioTerminal = createFieldScene(zone,"object/tangible/furniture/all/frn_all_data_terminal_free_s2.iff",
            type == RESEARCH ? -61.f : x+12.f, type == RESEARCH ? -20.f : zone->getHeight(x+12.f,y-12.f),
            type == RESEARCH ? 11.f : y-12.f, type == RESEARCH ? 8 : 0);
        if (scenarioTerminal == nullptr) { fail(); return; }
        Locker locker(scenarioTerminal, _this.getReferenceUnsafeStaticCast());
        scenarioTerminal->setCustomObjectName(type == RESEARCH ? "Secured Research Archive" : "Field Communications Uplink",true);
        scenarioTerminal->setContainerOwnerID(contract->getObjectID());
        scenarioTerminal->setObjectMenuComponent("ForceAscendantFieldMissionMenuComponent");
    }
    if (needsKey(type)) {
        // Guaranteed, mission-specific physical corpse loot. Rarity/loot rolls
        // cannot suppress this key and another mission's key cannot substitute.
        fieldItem = zone->getZoneServer()->createObject(STRING_HASHCODE("object/tangible/loot/misc/key_electronic_s01.iff"),1);
        auto inventory = fieldOfficer->getSlottedObject("inventory");
        if (fieldItem == nullptr || inventory == nullptr) { fail(); return; }
        Locker itemLocker(fieldItem, _this.getReferenceUnsafeStaticCast());
        fieldItem->setCustomObjectName(type == XWING ? "Rebel X-wing Access Keycard" : "Imperial Lambda Access Keycard",false);
        fieldItem->setForceNoTrade(true);
        Locker inventoryLocker(inventory,fieldItem);
        if (!inventory->transferObject(fieldItem,-1,true)) { fail(); return; }
    }
	if (scenarioBuilding != nullptr) {
		std::vector<uint64_t> raidCells;
		for (int i = 1; i <= scenarioBuilding->getTotalCellNumber(); ++i)
			if (scenarioBuilding->getCell(i) != nullptr)
				raidCells.push_back(scenarioBuilding->getCell(i)->getObjectID());
		if (!KnightRaids::WorldService::instance().registerMissionParent(
				scenarioBuilding, raidCells, fieldExitX, fieldExitZ, fieldExitY)) {
			fail(); return;
		}
	}
    scenarioSpawnReserved = false;
    owner->sendSystemMessage(needsKey(type) ? "Eliminate every defender. Loot the flight colonel's access keycard, then use the communications uplink." :
        killOnly(type) ? "Eliminate every guard and the leader. The facility will be secured without explosives; you will have 15 seconds to loot before extraction." :
        "Eliminate all security personnel, recover the research from the secured archive, then deliver it to your extraction contact.");
    ManagedReference<DestroyMissionObjective*> self = _this.getReferenceUnsafeStaticCast();
    uint64 epoch = fieldEpoch;
    Core::getTaskManager()->scheduleTask([self,epoch] { self->tickForceAscendantFieldMission(epoch); },"ForceAscendantFieldMission",1000);
}

void DestroyMissionObjectiveImplementation::useForceAscendantFieldMission(SceneObject* target, CreatureObject* player) {
    Locker locker(_this.getReferenceUnsafeStaticCast());
    auto owner = getPlayerOwner();
    auto contract = mission.get();
    int type = getForceAscendantFieldType();
    if (type == NONE || fieldPhase < 0 || owner == nullptr || contract == nullptr || player == nullptr ||
            target == nullptr || (target != scenarioTerminal && target != fieldContact) ||
            target->getZone() == nullptr || target->getZone() != player->getZone() ||
            target->getParentID() != player->getParentID() || !target->isInRange(player,8.f) ||
            player->isDead() || player->isIncapacitated()) return;
    if (!CollisionManager::checkLineOfSight(player,target)) return;
    if (player != owner && (owner->getGroup() == nullptr || owner->getGroup() != player->getGroup())) {
        player->sendSystemMessage("This operation belongs to another mission team."); return;
    }
    if (fieldPhase == RENDEZVOUS && target == fieldContact) {
        if (player != owner) return;
        if (fieldItem == nullptr || !fieldItem->isASubChildOf(owner)) {
            player->sendSystemMessage("The research is missing. If you destroyed it, abandon this contract and accept a replacement."); return;
        }
        fieldTicks = 5; // Tick performs the same once-only final validation.
        return;
    }
    if (fieldPhase != DEFENDERS || target != scenarioTerminal) return;
    int remaining = 0;
    for (int i=0;i<fieldDefenders.size();++i)
        if (fieldDefenders.get(i) == nullptr || !fieldDefenders.get(i)->isDead()) ++remaining;
    if (remaining != 0) {
        player->sendSystemMessage("Uplink locked: " + String::valueOf(remaining) + " defenders remain."); return;
    }
    Zone* zone = target->getZone();
    if (needsKey(type)) {
        auto inventory = player->getSlottedObject("inventory");
        const bool hasAttemptKey = fieldItem != nullptr && inventory != nullptr && fieldItem->isASubChildOf(inventory);
        if (!canStartUplink(type,fieldPhase,remaining,hasAttemptKey)) {
            player->sendSystemMessage("Loot this mission's access keycard from the flight colonel and keep it in your inventory. If it was destroyed, abandon this contract and take a replacement."); return;
        }
        {
            ManagedReference<SceneObject*> item = fieldItem;
            fieldItem = nullptr;
            Locker itemLocker(item, _this.getReferenceUnsafeStaticCast());
            item->destroyObjectFromWorld(true);
            item->destroyObjectFromDatabase(true);
        }
        if (type == XWING) {
            fieldShuttle = zone->getZoneServer()->createObject(STRING_HASHCODE("object/creature/npc/theme_park/lambda_shuttle.iff"),0).castTo<CreatureObject*>();
            if (fieldShuttle == nullptr) { fail(); return; }
            fieldObjects.add(fieldShuttle.get());
            Locker shuttleLocker(fieldShuttle, _this.getReferenceUnsafeStaticCast());
            float sx = contract->getStartPositionX()+40.f, sy=contract->getStartPositionY();
            fieldShuttle->initializePosition(sx,zone->getHeight(sx,sy),sy);
            fieldShuttle->createChildObjects(); // Same Lambda/probot donor path.
            fieldShuttle->setPosture(CreaturePosture::UPRIGHT);
            fieldShuttle->setPvpStatusBitmask(0);
            if (!zone->transferObject(fieldShuttle,-1,true)) { fail(); return; }
            fieldPhase = LANDING_START;
            player->sendSystemMessage("Imperial recovery shuttle inbound. Stand clear of the X-wing.");
        } else {
            fieldContact = createFieldMobile(zone,"rebel_general",contract->getStartPositionX()+12.f,0,contract->getStartPositionY()-10.f,0,false);
            if (fieldContact == nullptr) { fail(); return; }
            {
                Locker contactLocker(fieldContact, _this.getReferenceUnsafeStaticCast());
                fieldContact->asAiAgent()->setHomeLocation(contract->getStartPositionX()+3.f,fieldShuttle->getPositionZ(),contract->getStartPositionY()-6.f);
                fieldContact->asAiAgent()->setFollowObject(fieldShuttle);
            }
            fieldPhase = RECOVERY;
            player->sendSystemMessage("Rebel General: Excellent work. My crew is taking possession of this shuttle.");
        }
        fieldTicks = 0;
    } else if (type == RESEARCH) {
        if (!canStartUplink(type,fieldPhase,remaining,false)) return;
        if (player != owner || owner->isDead() || owner->isIncapacitated()) {
            player->sendSystemMessage("The mission owner must recover and deliver the research."); return;
        }
        if (owner->isInCombat()) {
            player->sendSystemMessage("Finish combat before requesting research extraction."); return;
        }
        auto inventory = owner->getSlottedObject("inventory");
        if (inventory == nullptr || inventory->isContainerFullRecursive()) {
            player->sendSystemMessage("Make room in your inventory for the research data."); return;
        }
        fieldItem = zone->getZoneServer()->createObject(STRING_HASHCODE("object/tangible/mission/mission_datadisk.iff"),1);
        if (fieldItem == nullptr) { fail(); return; }
        {
            Locker itemLocker(fieldItem, _this.getReferenceUnsafeStaticCast());
            fieldItem->setCustomObjectName("Stolen Research - Mission Evidence",false);
            fieldItem->setForceNoTrade(true);
            Locker inventoryLocker(inventory,fieldItem);
            if (!inventory->transferObject(fieldItem,-1,true)) { fail(); return; }
        }
        fieldContact = createFieldMobile(zone,"force_ascendant_research_contact",fieldExitX+3.f,fieldExitZ,fieldExitY,0,false);
        if (fieldContact == nullptr) { fail(); return; }
        {
            Locker contactLocker(fieldContact, _this.getReferenceUnsafeStaticCast());
            fieldContact->setCustomObjectName("Research Recovery Contact",true);
            fieldContact->setContainerOwnerID(contract->getObjectID());
            fieldContact->setObjectMenuComponent("ForceAscendantFieldMissionMenuComponent");
        }
        if (!evacuateFieldBuilding()) { fail(); return; }
        {
            Locker ownerLocker(owner, _this.getReferenceUnsafeStaticCast());
            owner->teleport(fieldExitX,fieldExitZ,fieldExitY,0);
        }
        auto waypoint = contract->getWaypointToMission();
        Locker wpLocker(waypoint, _this.getReferenceUnsafeStaticCast());
        waypoint->setPosition(fieldExitX,fieldExitZ,fieldExitY);
        contract->updateMissionLocation();
        fieldPhase = RENDEZVOUS;
        fieldTicks = 0;
        owner->sendSystemMessage("Research recovered. Extraction complete. Stay near your contact while the data is authenticated.");
    }
}

void DestroyMissionObjectiveImplementation::tickForceAscendantFieldMission(uint64 epoch) {
    Locker locker(_this.getReferenceUnsafeStaticCast());
    if (epoch != fieldEpoch || fieldPhase < 0 || fieldPhase == FINISHED) return;
    auto owner = getPlayerOwner();
    auto contract = mission.get();
    if (owner == nullptr || contract == nullptr) { cleanupForceAscendantDestroyScenario(true); return; }
    Zone* zone = owner->getZone();
    int type = getForceAscendantFieldType();
    if (zone == nullptr || zone->getZoneName() != contract->getStartPlanet()) {
        cleanupForceAscendantDestroyScenario(true);
        activate(); return;
    }
    ++fieldTicks;
    bool finish = false;
    if (ForceAscendantFieldMission::isTrackedOperation(type)) {
        finish = tickFactionOperation();
        if (epoch!=fieldEpoch || fieldPhase<0) return;
    } else if (fieldPhase == DEFENDERS && killOnly(type)) {
        bool dead = fieldDefenders.size() > 0;
        for (int i=0;i<fieldDefenders.size();++i)
            if (fieldDefenders.get(i) == nullptr || !fieldDefenders.get(i)->isDead()) dead = false;
        if (dead) {
            fieldPhase = CLEARING; fieldTicks = 0;
            owner->sendSystemMessage("All targets eliminated. Area secured. Loot now; extraction in 15 seconds. No demolition charges will be used.");
        }
    } else if (fieldPhase == CLEARING && fieldTicks >= LOOT_SECONDS) {
        finish = evacuateFieldBuilding();
    } else if (fieldPhase == LANDING_START) {
        if (fieldShuttle == nullptr) { fail(); return; }
        Locker shuttleLocker(fieldShuttle, _this.getReferenceUnsafeStaticCast());
        fieldShuttle->setPosture(CreaturePosture::PRONE);
        fieldPhase = LANDING; fieldTicks = 0;
    } else if (fieldPhase == LANDING && fieldTicks >= LANDING_SECONDS) {
        for (int i=0;i<3;++i) {
            auto trooper = createFieldMobile(zone,i==0 ? "stormtrooper_squad_leader" : "stormtrooper",
                contract->getStartPositionX()+30.f,0,contract->getStartPositionY()-6.f+i*3.f,0,false);
            if (trooper == nullptr) { fail(); return; }
            Locker troopLocker(trooper, _this.getReferenceUnsafeStaticCast());
            trooper->asAiAgent()->setHomeLocation(contract->getStartPositionX()+8.f,zone->getHeight(contract->getStartPositionX()+8.f,contract->getStartPositionY()),contract->getStartPositionY()+i*3.f);
            trooper->asAiAgent()->setFollowObject(fieldCargo);
        }
        fieldPhase = RECOVERY; fieldTicks = 0;
        owner->sendSystemMessage("Recovery squad: Securing the contraband. Keep clear for disposal.");
    } else if (fieldPhase == RECOVERY && type == XWING && fieldTicks >= 7) {
        if (fieldCargo == nullptr || fieldCargo->getZone() == nullptr || fieldShuttle == nullptr) { fail(); return; }
        {
            Locker cargoLocker(fieldCargo, _this.getReferenceUnsafeStaticCast());
            fieldCargo->destroyObjectFromWorld(true);
        }
        for (int i=0;i<fieldObjects.size();++i) {
            auto actor=fieldObjects.get(i);
            if (actor == nullptr || actor == fieldShuttle || !actor->isAiAgent()) continue;
            bool defender=false;
            for (int j=0;j<fieldDefenders.size();++j) if (actor==fieldDefenders.get(j)) defender=true;
            if (!defender) {
                Locker actorLocker(actor, _this.getReferenceUnsafeStaticCast());
                actor->asAiAgent()->setFollowObject(fieldShuttle);
            }
        }
        owner->sendSystemMessage("Contraband collected. Recovery squad returning to the shuttle. Disposal charges armed.");
        fieldPhase=BOARDING; fieldTicks=0;
    } else if ((fieldPhase == RECOVERY && type == LAMBDA && fieldTicks >= 7) ||
               (fieldPhase == BOARDING && fieldTicks >= 7)) {
        if (fieldShuttle == nullptr || fieldShuttle->getZone() == nullptr) { fail(); return; }
        if (type == XWING) {
            if (fieldTarget == nullptr || fieldTarget->getZone() == nullptr) { fail(); return; }
            Locker targetLocker(fieldTarget, _this.getReferenceUnsafeStaticCast());
            fieldTarget->broadcastMessage(new PlayClientEffectLoc("clienteffect/combat_explosion_lair_large.cef",
                zone->getZoneName(),fieldTarget->getPositionX(),fieldTarget->getPositionZ(),fieldTarget->getPositionY()),true);
            fieldTarget->destroyObjectFromWorld(true);
            owner->sendSystemMessage("Contraband secured. Rebel X-wing destroyed. Recovery team departing.");
        } else {
            owner->sendSystemMessage("Rebel General: Shuttle secured. Returning to base. The Alliance thanks you.");
        }
        // Remove only recovery actors as they board. Defenders/corpses remain
        // until final native cleanup. Never remove any player or pet here.
        for (int i=0;i<fieldObjects.size();++i) {
            auto actor=fieldObjects.get(i);
            if (actor == nullptr || actor == fieldShuttle || !actor->isAiAgent()) continue;
            bool defender=false;
            for (int j=0;j<fieldDefenders.size();++j) if (actor==fieldDefenders.get(j)) defender=true;
            if (!defender) {
                Locker actorLocker(actor, _this.getReferenceUnsafeStaticCast());
                actor->destroyObjectFromWorld(true);
            }
        }
        Locker shuttleLocker(fieldShuttle, _this.getReferenceUnsafeStaticCast());
        fieldShuttle->setPosture(CreaturePosture::UPRIGHT);
        fieldPhase=DEPARTING; fieldTicks=0;
    } else if (fieldPhase == DEPARTING && fieldTicks >= TAKEOFF_SECONDS) {
        finish=true;
    } else if (fieldPhase == RENDEZVOUS && fieldTicks >= 5) {
        if (fieldContact != nullptr && fieldContact->getZone() == zone && !owner->isDead() && !owner->isIncapacitated() &&
                fieldContact->isInRange(owner,10.f) && fieldItem != nullptr && fieldItem->isASubChildOf(owner)) {
            owner->sendSystemMessage("Research contact: Data authenticated and received. Your payment has been authorized.");
            finish=true;
        }
    }
    if (finish) {
        // Fence before cleanup/reward. Stale ticks/radials cannot pay twice.
        fieldPhase=FINISHED;
        cleanupForceAscendantDestroyScenario(true);
        if (ForceAscendantFieldMission::isTrackedOperation(type) && (fieldEpoch!=epoch+1 || scenarioBuilding!=nullptr ||
                !fieldObjects.isEmpty() || mission.get()!=contract || getPlayerOwner()!=owner)) return;
        complete();
        return;
    }
    ManagedReference<DestroyMissionObjective*> self = _this.getReferenceUnsafeStaticCast();
    Core::getTaskManager()->scheduleTask([self,epoch] { self->tickForceAscendantFieldMission(epoch); },"ForceAscendantFieldMission",1000);
}
