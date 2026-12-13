#pragma once
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"
#include "templates/params/creature/CreatureAttribute.h"

namespace VluSmugglerCombat {
inline String skill(const String& command) {
    if (command == "cheapshot") return "combat_smuggler_combat_01";
    if (command == "sabotageweapon") return "combat_smuggler_combat_02";
    if (command == "smokeandmirrors") return "combat_smuggler_combat_03";
    if (command == "loadeddice") return "combat_smuggler_combat_04";
    if (command == "slipthenet") return "combat_smuggler_underworld_04";
    if (command == "nothingpersonal") return "combat_smuggler_master";
    if (command == "underworldnetwork") return "combat_smuggler_novice";
    return "";
}
inline int recharge(const String& command) {
    if (command == "cheapshot") return 20;
    if (command == "sabotageweapon") return 30;
    if (command == "smokeandmirrors") return 60;
    if (command == "loadeddice") return 90;
    if (command == "slipthenet") return 120;
    if (command == "nothingpersonal") return 45;
    return 0;
}
inline bool wounded(CreatureObject* target) {
    return target != nullptr && target->getMaxHAM(CreatureAttribute::HEALTH) > 0 &&
        double(target->getHAM(CreatureAttribute::HEALTH)) /
        target->getMaxHAM(CreatureAttribute::HEALTH) <= 0.35;
}
// Called only after the normal legal attack has dealt positive damage. The
// shared per-effect immunity prevents multiple Smugglers permanently locking
// a target down. Neither effect changes or destroys the target's equipment.
inline void onHit(CreatureObject* actor, CreatureObject* target, uint32 command) {
    const bool cheap = command == STRING_HASHCODE("cheapshot");
    const bool sabotage = command == STRING_HASHCODE("sabotageweapon");
    if ((!cheap && !sabotage) || !actor->isPlayerCreature() || target->isDead() ||
        !actor->hasSkill(cheap ? "combat_smuggler_combat_01" : "combat_smuggler_combat_02")) return;
    const String key = cheap ? "vluSmugglerCheapShot" : "vluSmugglerSabotage";
    if (!target->checkCooldownRecovery(key)) return;
    target->updateCooldownTimer(key, 30000);
    ManagedReference<Buff*> effect = new Buff(target, key.hashCode(), 8, BuffType::SKILL);
    Locker lock(effect);
    effect->setSkillModifier(cheap ? "private_accuracy_bonus" : "private_smuggler_attack_delay", cheap ? -35 : 30);
    target->addBuff(effect);
}
}
