#pragma once
#include <ctime>
#include "QueueCommand.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/objects/structure/VluDemolitionAccess.h"
#include "server/zone/objects/structure/VluDemolitionSnapshot.h"
#include "server/zone/managers/structure/tasks/DestroyStructureTask.h"
#include "server/zone/managers/faction/BlackSunCombat.h"

class VluDemolishBuildingCommand : public QueueCommand {
    static void finish(CreatureObject* actor, BuildingObject* building, const String& token) {
        Locker actorLock(actor);
        VluDemolitionAccess::TryObjectLock buildingLock(building);
        if (!buildingLock.locked() || !VluDemolitionAccess::active(actor) || building->getZone() == nullptr ||
            actor->getPlayerObject()->getScreenPlayData("VluCommandoCooldown", "demolishbuilding") != token) return;
        ManagedReference<CreatureObject*> owner = building->getOwnerCreatureObject();
        VluDemolitionAccess::TryObjectLock ownerLock(owner);
        if (!ownerLock.locked() || !VluDemolitionAccess::allowed(actor, building, owner, nullptr)) {
            actor->sendSystemMessage("Demolition cancelled: owner, hostility, range or safety conditions changed.");
            return;
        }
        bool sealed = false;
        {
            VluDemolitionSnapshot snapshot(building);
            sealed = snapshot.empty() && snapshot.seal();
        }
        if (!sealed) {
            actor->sendSystemMessage("Demolition cancelled: the building is occupied, contains belongings, is busy or cannot be inspected safely.");
            return;
        }
        // Only an empty, sealed graph reaches the native structure lifecycle.
        // Failed/partial native removal remains sealed rather than risking items.
        Reference<DestroyStructureTask*> removal = new DestroyStructureTask(building, true);
        removal->run(); // StructureManager queues this task; final checks must not precede a queue delay.
        actor->sendSystemMessage(building->getZone() == nullptr ? "Empty enemy building demolished." :
            "Demolition did not complete. The building remains protected from incoming transfers; contact an administrator.");
    }
public:
    VluDemolishBuildingCommand(const String& name, ZoneProcessServer* process) : QueueCommand(name, process) {}
    int doQueueCommand(CreatureObject* actor, const uint64& target, const UnicodeString&) const override {
        if (!VluDemolitionAccess::active(actor) || !checkStateMask(actor) || !checkInvalidLocomotions(actor)) return INVALIDSTATE;
        // Nonqueued toolbar commands may omit the packet target. Use the
        // player's authoritative selected target, never a nearest-building scan.
        const uint64 selected = target != 0 ? target : actor->getTargetID();
        ManagedReference<SceneObject*> object = actor->getZoneServer()->getObject(selected);
        if (object == nullptr || !object->isBuildingObject()) return INVALIDTARGET;
        ManagedReference<BuildingObject*> building = cast<BuildingObject*>(object.get());
        VluDemolitionAccess::TryObjectLock buildingLock(building);
        if (!buildingLock.locked() || building->getZone() != actor->getZone()) return GENERALERROR;
        const bool base = building->getFactionBaseType() == GCWManager::PLAYERFACTIONBASE;
        if (base && building->getVluCommandoDemolitionActor() != 0) {
            actor->sendSystemMessage("This base already has a Commando demolition request.");
            return GENERALERROR;
        }
        ManagedReference<CreatureObject*> owner = base ? nullptr : building->getOwnerCreatureObject();
        VluDemolitionAccess::TryObjectLock ownerLock(owner);
        ManagedReference<GCWManager*> gcw = base ? actor->getZone()->getGCWManager() : nullptr;
        if (base && gcw != nullptr && gcw->isShutdownSequenceStarted(building)) {
            actor->sendSystemMessage("This base already has a destruction countdown. Building Demolition cannot replace or take over another countdown.");
            return GENERALERROR;
        }
        if ((!base && !ownerLock.locked()) || !VluDemolitionAccess::allowed(actor, building, owner, gcw)) {
            actor->sendSystemMessage("Demolition requires an empty private enemy dwelling with its owner online and both sides Special Forces, or an enemy destructible base with its normal security and overload objectives completed. Stay outdoors within 32m.");
            return GENERALERROR;
        }
        bool empty = false;
        {
            VluDemolitionSnapshot snapshot(building);
            empty = snapshot.empty();
        }
        if (!empty) {
            actor->sendSystemMessage("Demolition refused: remove all stored items and occupants, including pets, vendors and guards. Busy or incompletely loaded buildings are protected.");
            return GENERALERROR;
        }
        auto ghost = actor->getPlayerObject();
        std::int64_t ready = 0, now = std::time(nullptr);
        if (!BlackSunCombat::number(ghost->getScreenPlayData("VluCommandoCooldown", "demolishbuilding"), ready) || ready > now) {
            actor->sendSystemMessage("Building Demolition is still recharging.");
            return GENERALERROR;
        }
        if (actor->getHAM(CreatureAttribute::ACTION) <= 1000 || actor->getHAM(CreatureAttribute::MIND) <= 500) return INSUFFICIENTHAM;
        const String token = String::valueOf(now + 600);
        ghost->setScreenPlayData("VluCommandoCooldown", "demolishbuilding", token);
        actor->inflictDamage(actor, CreatureAttribute::ACTION, 1000, true);
        actor->inflictDamage(actor, CreatureAttribute::MIND, 500, true);
        if (base) {
            building->setVluCommandoDemolitionActor(actor->getObjectID());
            gcw->scheduleBaseDestruction(building, actor);
            actor->sendSystemMessage("Demolition armed through the normal base countdown. Remain nearby; belongings, occupants or changed eligibility will cancel this Commando demolition.");
        } else {
            actor->sendSystemMessage("Building demolition in 30 seconds. Remain outdoors within 32m; all eligibility and contents checks are repeated before removal.");
            owner->sendSystemMessage("WARNING: A Master Commando has targeted your empty building for demolition in 30 seconds. Entering it or storing an item will prevent demolition.");
            ManagedReference<CreatureObject*> retainedActor = actor;
            Core::getTaskManager()->scheduleTask([retainedActor, building, token] { finish(retainedActor, building, token); },
                "VluEmptyBuildingDemolition", 30000);
        }
        return SUCCESS;
    }
};
