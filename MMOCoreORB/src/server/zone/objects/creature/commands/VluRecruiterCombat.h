#pragma once
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/objects/creature/VluMountMovement.h"

namespace VluRecruiterCombat {
inline int stateDefense(CreatureObject* actor) {
    if (!actor || !actor->isPlayerCreature() || (!actor->isImperial() && !actor->isRebel())) return 0;
    // One resolve benefit, even when several equipped pieces have this mode.
    for (int i=0;i<actor->getSlottedObjectsSize();++i) {
        auto scene=actor->getSlottedObject(i);
        auto item=scene ? scene->asTangibleObject() : nullptr;
        if (item && item->isArmorObject() && !item->isBroken() &&
            item->getLuaStringData("vlu_recruiter_armor_mode")=="resolve") return 15;
    }
    return 0;
}
inline String mode(CreatureObject* actor, WeaponObject* weapon) {
    if (!actor || !actor->isPlayerCreature() || !weapon || actor->getWeapon()!=weapon ||
        weapon->isBroken() || weapon->isJediWeapon() || actor->isDead() || actor->isIncapacitated()) return "";
    const String faction=actor->isImperial() ? "imperial" : actor->isRebel() ? "rebel" : "";
    if (faction.isEmpty()) return "";
    // A retrofit replaces the built-in mode; never stack both effects.
    const String retrofit=weapon->getLuaStringData("vlu_recruiter_weapon_mode");
    for (const char* value : {"breach","suppression","disruption","venom","breacher"}) {
        if (retrofit==value) return retrofit;
    }
    for (const char* value : {"breach","suppression","disruption","venom","breacher"}) {
        if (weapon->getServerObjectCRC()==("object/weapon/vlu_field_"+faction+"_"+value+".iff").hashCode()) return value;
    }
    return "";
}
inline float resistance(TangibleObject* attacker, WeaponObject* weapon,float value) {
    auto actor=attacker ? attacker->asCreatureObject() : nullptr;
    return value>0 && value<100 && mode(actor,weapon)=="breach" ? value*.95f : value;
}
inline float outgoing(TangibleObject* attacker,CreatureObject* defender,WeaponObject* weapon) {
    auto actor=attacker ? attacker->asCreatureObject() : nullptr;
    return mode(actor,weapon)=="breacher" && defender && actor->isInRange(defender,5) ? 1.1f : 1.f;
}
inline void onHit(CreatureObject* actor,CreatureObject* target,WeaponObject* weapon) {
    const String effect=mode(actor,weapon);
    if (effect.isEmpty() || effect=="breach" || effect=="breacher" || !target || target==actor ||
        target->isDead() || target->isIncapacitated() || target->isInvulnerable() ||
        target->getZoneUnsafe()!=actor->getZoneUnsafe()) return;
    if (effect=="suppression" && !target->isPlayerCreature() && !target->isPet() && target->getLevel()>=300) return;
    const String cooldown="vluRecruiter_"+effect;
    if (!target->checkCooldownRecovery(cooldown) || System::random(99)>=25) return;
    if (effect=="disruption" && !target->hasBuff(STRING_HASHCODE("vluFactionShield"))) return;
    target->updateCooldownTimer(cooldown,20000);
    if (effect=="suppression") {
        ManagedReference<Buff*> buff=new Buff(target,STRING_HASHCODE("vluRecruiterSuppression"),6,BuffType::SKILL);
        Locker lock(buff);buff->setSkillModifier("ranged_accuracy",-20);buff->setSkillModifier("melee_accuracy",-20);
        target->addBuff(buff);
    } else if (effect=="disruption") target->removeBuff(STRING_HASHCODE("vluFactionShield"));
    else if (effect=="venom") target->addDotState(actor,CreatureState::POISONED,
        STRING_HASHCODE("vluRecruiterVenom"),2000,CreatureAttribute::HEALTH,12,75,
        target->getSkillMod("resistance_poison")+target->getSkillMod("poison_disease_resist"));
}
}
