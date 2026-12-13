#pragma once
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"

// Exact server templates only; renamed weapons and NPC loadouts never qualify.
namespace VluWarForgeCombat {
inline bool wielding(CreatureObject* actor, const char* path) {
    if (!actor || !actor->isPlayerCreature() || actor->isDead() || actor->isIncapacitated()) return false;
    auto weapon=actor->getWeapon();
    return weapon && !weapon->isBroken() && weapon->getServerObjectCRC()==String(path).hashCode();
}
inline float pressure(float resistance, bool enabled) {
    // Retain vulnerabilities, invalid values and explicit immunity.
    return enabled && resistance>0.f && resistance<100.f ? resistance*.9f : resistance;
}
inline float resistance(TangibleObject* actor, WeaponObject* weapon, float value) {
    auto player=actor ? actor->asCreatureObject() : nullptr;
    return pressure(value, player && player->getWeapon()==weapon &&
        wielding(player,"object/weapon/vlu_war_forge_breach.iff"));
}
inline int stateDefense(CreatureObject* player) {
    return wielding(player,"object/weapon/vlu_war_forge_resolve.iff") ? 25 : 0;
}
inline bool snareRoll(int roll) { return roll>=0 && roll<25; }
inline void onHit(CreatureObject* actor, CreatureObject* target, WeaponObject* usedWeapon) {
    if (!wielding(actor,"object/weapon/vlu_war_forge_pursuit.iff") || actor->getWeapon()!=usedWeapon ||
        !target || target==actor ||
        target->isDead() || target->isIncapacitated() || target->isInvulnerable() ||
        target->getZoneUnsafe()!=actor->getZoneUnsafe() ||
        target->hasState(CreatureState::IMMOBILIZED) || target->hasState(CreatureState::FROZEN) ||
        target->hasBuff(STRING_HASHCODE("countermeasureburst")) ||
        !target->checkCooldownRecovery("vluWarForgeSnare") ||
        !target->checkCooldownRecovery("vluBeastPikeControl")) return;
    // World bosses retain their control immunity; player-controlled pets are
    // combatants, not bosses. Authorization was checked by the damage pipeline.
    if (!target->isPlayerCreature() && !target->isPet() && target->getLevel()>=300) return;
    if (!snareRoll(System::random(99))) return;
    target->updateCooldownTimer("vluWarForgeSnare",15000);
    target->updateCooldownTimer("vluBeastPikeControl",15000);
    target->setSnaredState(3);
}
}
