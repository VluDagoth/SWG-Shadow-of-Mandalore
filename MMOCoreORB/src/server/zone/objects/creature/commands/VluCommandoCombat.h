#pragma once
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"

namespace VluCommandoCombat {
inline bool weaponAttack(uint32 command) {
    return command == STRING_HASHCODE("siegebreaker") || command == STRING_HASHCODE("saturationfire") ||
        command == STRING_HASHCODE("thermobariccharge") || command == STRING_HASHCODE("concussionbarrage");
}
inline bool allowsDamageTarget(uint32 command, bool creature) {
    return (!weaponAttack(command) && command != STRING_HASHCODE("orbitalstrike")) || creature;
}
inline float weaponCostFraction(bool player, bool master, uint32 weaponMask) {
    const uint32 eligibleWeapons = SharedWeaponObjectTemplate::HEAVYWEAPON |
        SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON | SharedWeaponObjectTemplate::THROWNWEAPON;
    return player && master && (weaponMask & eligibleWeapons) != 0 ? .75f : 1.f;
}
inline bool consumesGrenadeCharge(bool player, bool master, int roll) {
    // Invalid rolls fail closed; caller supplies 0..99 once per accepted throw.
    return !(player && master && roll >= 0 && roll < 25);
}
inline String skill(const String& ability) {
    if (ability == "saturationfire") return "combat_commando_heavyweapon_accuracy_03";
    if (ability == "thermobariccharge") return "combat_commando_support_04";
    if (ability == "concussionbarrage") return "combat_commando_heavyweapon_accuracy_04";
    if (ability == "siegebreaker") return "combat_commando_heavyweapon_speed_04";
    if (ability == "entrenchedgunner") return "combat_commando_support_03";
    if (ability == "blastshield") return "combat_commando_support_04";
    return "";
}
inline int recharge(const String& ability) {
    if (ability == "saturationfire") return 25;
    if (ability == "thermobariccharge") return 60;
    if (ability == "concussionbarrage") return 45;
    if (ability == "siegebreaker") return 30;
    if (ability == "entrenchedgunner") return 60;
    if (ability == "blastshield") return 90;
    return 0;
}
// No equipment mutation; invulnerabilities and negative/vulnerable resistances
// are never converted into ordinary armor. The single modifier is capped even
// if an unrelated source supplies an excessive value.
inline float disruptedResistance(float resistance, int disruption) {
    if (resistance <= 0.f || resistance >= 100.f) return resistance;
    return Math::max(0.f, resistance - Math::max(0, Math::min(15, disruption)));
}
inline float directDamageFraction(bool entrenched, bool shield, bool moving, bool blast) {
    const float cover = entrenched && !moving ? 0.25f : 0.f;
    const float protection = shield ? (blast ? 0.50f : 0.20f) : 0.f;
    return 1.f - Math::max(cover, protection); // strongest wins, never additive
}
inline float directDamageFraction(CreatureObject* defender, int damageType) {
    if (defender == nullptr || !defender->isPlayerCreature()) return 1.f;
    const bool entrenched = defender->hasSkill("combat_commando_support_03") &&
        defender->hasBuff(STRING_HASHCODE("entrenchedgunner"));
    const bool shield = defender->hasSkill("combat_commando_support_04") &&
        defender->hasBuff(STRING_HASHCODE("blastshield"));
    return directDamageFraction(entrenched, shield, defender->getCurrentSpeed() > 0.01f,
        damageType == SharedWeaponObjectTemplate::BLAST);
}
inline void onHit(CreatureObject* actor, CreatureObject* target, uint32 command) {
    if (command != STRING_HASHCODE("siegebreaker") || actor == nullptr || target == nullptr ||
        !actor->isPlayerCreature() || !actor->hasSkill("combat_commando_heavyweapon_speed_04") ||
        target->isDead() || target->isIncapacitated()) return;
    const String key = "vluCommandoArmorDisruption";
    if (!target->checkCooldownRecovery(key)) return;
    target->updateCooldownTimer(key, 30000);
    ManagedReference<Buff*> effect = new Buff(target, key.hashCode(), 12, BuffType::SKILL);
    Locker lock(effect);
    effect->setSkillModifier("private_commando_armor_break", 15);
    target->addBuff(effect);
}
}
