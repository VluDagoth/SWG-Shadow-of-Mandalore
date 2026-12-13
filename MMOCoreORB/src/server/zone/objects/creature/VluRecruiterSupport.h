#pragma once
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/intangible/PetControlDevice.h"
#include "server/zone/managers/creature/PetManager.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/creature/VluWalkerDurability.h"
#include "server/zone/ZoneServer.h"

namespace VluRecruiterSupport {
inline bool owned(CreatureObject* pet,CreatureObject* player) {
    if (!pet || !pet->isAiAgent() || !player || !player->isPlayerCreature() ||
        pet->getLinkedCreature()!=player || pet->isDead() || pet->isIncapacitated() ||
        (!player->isImperial() && !player->isRebel()) || pet->getFaction()!=player->getFaction()) return false;
    auto control=cast<AiAgent*>(pet)->getControlDevice().get().castTo<PetControlDevice*>();
    return control && control->getPetType()==PetManager::FACTIONPET && control->isASubChildOf(player);
}
inline String role(CreatureObject* pet) {
    if (!pet) return "";
    auto owner=pet->getLinkedCreature().get();
    return owned(pet,owner) ? pet->getLuaStringData("vlu_recruiter_hireling_mode") : String("");
}
inline float damage(CreatureObject* pet) {
    const String value=role(pet);
    return value=="assault" ? 1.2f : (value=="medic" || value=="engineer") ? .8f : 1.f;
}
inline bool activate(CreatureObject* pet,CreatureObject* player,byte selection) {
    const String value=role(pet);
    if ((selection!=245 || value!="medic") && (selection!=246 || value!="engineer")) return false;
    auto ghost=player ? player->getPlayerObject() : nullptr;
    if (!owned(pet,player) || !ghost || !ghost->isOnline() || ghost->isAFK() ||
        player->isDead() || player->isIncapacitated() || player->isRidingMount() ||
        !pet->getZone() || pet->getZone()!=player->getZone() || pet->getParentID()!=player->getParentID() ||
        !pet->isInRange(player,8) || !player->checkCooldownRecovery("vluRecruiterSupport")) return false;
    if (value=="medic") {
        bool injured=false;
        for (int pool : {0,3,6}) if (player->getHAM(pool)<player->getMaxHAM(pool)) injured=true;
        if (!injured) return false;
        player->updateCooldownTimer("vluRecruiterSupport",15000);
        for (int pool : {0,3,6}) player->healDamage(pet,pool,3000,true,false);
        player->sendSystemMessage("Field medic restored up to 3,000 Health, Action and Mind. Shared support recharge: 15 seconds.");
    } else {
        if (player->isInCombat() || pet->isInCombat()) return false;
        auto scene=player->getZoneServer()->getObject(player->getTargetID());
        auto walker=scene ? scene->asCreatureObject() : nullptr;
        if (!walker) return false;
        Locker targetLock(walker,player);
        if (!VluWalkerDurability::matches(walker) || walker->getLinkedCreature()!=player || walker->isDisabled() ||
            walker->isInCombat() || walker->hasRidingCreature() || walker->getParentID()!=player->getParentID() ||
            walker->getZone()!=player->getZone() || !player->isInRange(walker,8) ||
            walker->getConditionDamage()<=0) return false;
        player->updateCooldownTimer("vluRecruiterSupport",30000);
        walker->setConditionDamage(Math::max(0.f,walker->getConditionDamage()-20000.f),true);
        VluWalkerDurability::sync(walker,true);
        player->sendSystemMessage("Field engineer repaired up to 20,000 walker condition. Shared support recharge: 30 seconds.");
    }
    return true;
}
}
