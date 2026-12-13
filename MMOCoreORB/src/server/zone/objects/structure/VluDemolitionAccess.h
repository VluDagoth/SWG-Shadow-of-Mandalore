#pragma once
#include "VluCommandoDemolitionPolicy.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "templates/params/creature/CreatureState.h"
#include "server/zone/managers/gcw/GCWManager.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/FactionStatus.h"

namespace VluDemolitionAccess {
class TryObjectLock {
    SceneObject* held = nullptr;
    bool valid = false;
public:
    explicit TryObjectLock(SceneObject* object) {
        if (object == nullptr) return;
        if (object->isLockedByCurrentThread()) { valid = true; return; }
        if (object->tryWLock()) { held = object; valid = true; }
    }
    ~TryObjectLock() { if (held != nullptr) held->unlock(); }
    bool locked() const { return valid; }
    TryObjectLock(const TryObjectLock&) = delete;
};

inline bool active(CreatureObject* actor) {
    if (actor == nullptr || !actor->isPlayerCreature() || !actor->hasSkill("combat_commando_master")) return false;
    auto ghost = actor->getPlayerObject();
    return ghost != nullptr && ghost->isOnline() && !ghost->isLoading() && !ghost->isAFK() &&
        !actor->isDead() && !actor->isIncapacitated() && !actor->isKnockedDown() && !actor->isRidingMount() &&
        actor->getParentID() == 0 && actor->getZone() != nullptr &&
        !(actor->getStateBitmask() & (CreatureState::FEIGNDEATH | CreatureState::FROZEN | CreatureState::SWIMMING | CreatureState::CRAFTING)) &&
        actor->getActiveSession(SessionFacadeType::TRADE) == nullptr &&
        actor->getActiveSession(SessionFacadeType::CRAFTING) == nullptr;
}

// Caller owns actor, building and (for a private dwelling) owner locks. This
// method does not acquire the transfer gate or load a container/owner.
inline bool allowed(CreatureObject* actor, BuildingObject* building, CreatureObject* owner, GCWManager* gcw) {
    using namespace VluCommandoDemolitionPolicy;
    if (!active(actor) || building == nullptr || building->getZone() != actor->getZone() ||
        building->getParentID() != 0 || building->getZoneServer()->isServerLoading() ||
        building->getZoneServer()->isServerShuttingDown()) return false;
    Eligibility facts;
    facts.masterCommando = facts.activePlayer = facts.outdoors = true;
    facts.inRangeAndLineOfSight = actor->isInRange(building, 32) && CollisionManager::checkLineOfSight(actor, building);
    const int type = building->getFactionBaseType();
    facts.factionBuilding = type == GCWManager::PLAYERFACTIONBASE;
    facts.playerBuilding = type == 0 && building->getOwnerObjectID() != 0;
    facts.protectedInfrastructure = building->isClientObject() || building->isStaticObjectClass() || building->isCivicStructure() || building->isCityHall() ||
        building->isMissionScenarioStructure() || building->isPackedUp() ||
        (!facts.factionBuilding && building->isPublicStructure()) || (!facts.factionBuilding && !facts.playerBuilding);
    if (facts.factionBuilding && gcw != nullptr) {
        facts.enemy = gcw->areOpposingFactions(actor->getFaction(), building->getFaction()) &&
            actor->getFactionStatus() >= ((building->getPvpStatusBitmask() & CreatureFlag::OVERT) ? FactionStatus::OVERT : FactionStatus::COVERT);
        facts.factionDestructionGatesPassed = gcw->isBaseVulnerable(building) && gcw->isBandIdentified(building) &&
            gcw->isUplinkJammed(building) && gcw->isSecurityTermSliced(building) && gcw->isDNASampled(building) &&
            (gcw->isPowerOverloaded(building) || gcw->isShutdownSequenceStarted(building)) && !gcw->isFacilityRebooting(building);
    } else if (owner != nullptr && owner->isPlayerCreature() && owner->getObjectID() == building->getOwnerObjectID()) {
        auto ghost = owner->getPlayerObject();
        facts.ownerOnline = ghost != nullptr && ghost->isOnline() && !ghost->isLoading();
        facts.enemy = actor != owner && actor->getFaction() != 0 && owner->getFaction() != 0 &&
            actor->getFaction() != owner->getFaction() && actor->getFactionStatus() == FactionStatus::OVERT &&
            owner->getFactionStatus() == FactionStatus::OVERT && owner->isAttackableBy(actor);
    }
    return eligible(facts, Contents::Empty) != Target::None;
}
}
