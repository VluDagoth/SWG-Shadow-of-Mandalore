#pragma once
#include <ctime>
#include <cstdint>
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "server/zone/ZoneServer.h"

namespace BlackSunCombat {
inline bool isEnforcer(CreatureObject* mob, bool deathWatch = false) {
    return mob != nullptr && mob->isAiAgent() && cast<AiAgent*>(mob)->getCreatureTemplate() != nullptr
        && cast<AiAgent*>(mob)->getCreatureTemplate()->getTemplateName() == (deathWatch ? "vlu_death_watch_warrior" : "vlu_black_sun_enforcer");
}
// Corrupt ledger text fails closed; absent values start at zero.
inline bool number(const String& text, std::int64_t& out) {
    out = 0;
    if (text.length() > 12) return false;
    for (int i = 0; i < text.length(); ++i) {
        if (text.charAt(i) < '0' || text.charAt(i) > '9') return false;
        out = out * 10 + text.charAt(i) - '0';
    }
    return true;
}
inline bool member(CreatureObject* player, bool deathWatch = false) {
    if (player == nullptr || !player->isPlayerCreature()) return false;
    auto ghost = player->getPlayerObject();
    std::int64_t merit = 0;
    return ghost != nullptr && ghost->isOnline() && !ghost->isAFK()
        && ghost->getScreenPlayData("VluFactionMembership", deathWatch ? "death_watch" : "black_sun") == "1"
        && number(ghost->getScreenPlayData(deathWatch ? "VluDeathWatch" : "VluBlackSun", "merit"), merit) && merit >= 100;
}
// Caller holds player and target locks. Membership never manufactures PvP rights.
inline bool eligible(CreatureObject* player, CreatureObject* target, bool pveOnly, bool deathWatch = false) {
    if (!member(player, deathWatch) || target == nullptr || player == target
        || player->getZone() == nullptr || player->getZone() != target->getZone()
        || player->getParentID() != target->getParentID()
        || player->isDead() || player->isIncapacitated() || player->isRidingMount()
        || player->isKnockedDown() || player->isInvisible()
        || target->isDead() || target->isIncapacitated() || target->isInvisible()) return false;
    if (pveOnly && (!target->isAiAgent() || cast<AiAgent*>(target)->isPet()
        || target->getLinkedCreature().get() != nullptr || target->getControlDevice().get() != nullptr)) return false;
    return player->isInRange(target, pveOnly ? 40.f : 16.f)
        && target->isAttackableBy(player) && CollisionManager::checkLineOfSight(player, target);
}
// Both independent factions share one support recharge, preventing double summons.
// Caller holds actor/mob locks; the durable reservation survives relog/restart.
inline bool bindSupport(CreatureObject* player, CreatureObject* mob, bool deathWatch) {
    if (!member(player, deathWatch) || !isEnforcer(mob, deathWatch)
        || player->isDead() || player->isIncapacitated() || player->isRidingMount()
        || mob->getLinkedCreature().get() != nullptr || player->getZone() == nullptr
        || mob->getZone() != player->getZone() || !player->isInRange(mob, 20.f)) return false;
    auto ghost=player->getPlayerObject();
    std::int64_t ready=0, now=static_cast<std::int64_t>(std::time(nullptr));
    if (!number(ghost->getScreenPlayData("VluClanSupport", "ready"), ready) || ready>now) return false;
    ghost->setScreenPlayData("VluClanSupport", "ready", String::valueOf(now+1800));
    mob->setCreatureLink(player);
    return true;
}
inline float armorWear(CreatureObject* player) {
    if (player == nullptr || !player->isPlayerCreature()) return 1.f;
    auto ghost=player->getPlayerObject();
    return ghost != nullptr && ghost->getScreenPlayData("VluFactionMembership", "death_watch")=="1" ? 0.75f : 1.f;
}
inline bool standGround(CreatureObject* player) {
    if (!member(player,true) || player->isDead() || player->isIncapacitated()
        || player->isRidingMount() || player->isInvisible() || player->isKnockedDown()) return false;
    auto ghost=player->getPlayerObject();
    std::int64_t ready=0, now=static_cast<std::int64_t>(std::time(nullptr));
    if (!number(ghost->getScreenPlayData("VluDeathWatch", "standReady"),ready) || ready>now) {
        player->sendSystemMessage("Stand Your Ground is recharging."); return false;
    }
    ghost->setScreenPlayData("VluDeathWatch", "standReady", String::valueOf(now+180));
    ManagedReference<Buff*> buff=new Buff(player,STRING_HASHCODE("vluDeathWatchStandGround"),15,BuffType::SKILL);
    Locker buffLocker(buff);
    buff->setSkillModifier("private_defense",25);
    buff->setSkillModifier("knockdown_defense",40);
    buff->setSkillModifier("private_death_watch_stance",1);
    player->addBuff(buff);
    player->sendSystemMessage("Stand Your Ground: +25 defense, +40 knockdown resistance and half movement speed for 15 seconds. Recharge: 3 minutes.");
    return true;
}
inline bool use(CreatureObject* player) {
    if (!member(player) || player->getZoneServer() == nullptr) return false;
    auto obj = player->getZoneServer()->getObject(player->getTargetID());
    auto target = obj != nullptr ? obj->asCreatureObject() : nullptr;
    if (target == nullptr || target == player) return false;
    Locker targetLocker(target, player);
    if (!eligible(player, target, false)) {
        player->sendSystemMessage("Dirty Tricks requires a legal, visible target within 16 meters and line of sight.");
        return false;
    }
    auto ghost = player->getPlayerObject();
    const auto now = static_cast<std::int64_t>(std::time(nullptr));
    std::int64_t ready = 0;
    if (!number(ghost->getScreenPlayData("VluBlackSun", "dirtyReady"), ready) || ready > now) {
        player->sendSystemMessage("Dirty Tricks is recharging."); return false;
    }
    auto targetGhost = target->getPlayerObject();
    std::int64_t immunity = 0;
    if (!target->checkCooldownRecovery("vluBlackSunDirtyImmunity")
        || (targetGhost != nullptr && (!number(targetGhost->getScreenPlayData("VluBlackSun", "dirtyImmunity"), immunity) || immunity > now))) {
        player->sendSystemMessage("That target is temporarily prepared for Dirty Tricks."); return false;
    }
    if (!CombatManager::instance()->startCombat(player, target)) return false;
    ghost->setScreenPlayData("VluBlackSun", "dirtyReady", String::valueOf(now + 90));
    target->updateCooldownTimer("vluBlackSunDirtyImmunity", 30000);
    if (targetGhost != nullptr) targetGhost->setScreenPlayData("VluBlackSun", "dirtyImmunity", String::valueOf(now + 30));
    ManagedReference<Buff*> buff = new Buff(target, STRING_HASHCODE("vluBlackSunDirtyTricks"), 8, BuffType::SKILL);
    Locker buffLocker(buff);
    buff->setSkillModifier("private_accuracy_bonus", -25);
    target->addBuff(buff);
    player->sendSystemMessage("Dirty Tricks: target accuracy reduced by 25 for 8 seconds.");
    target->sendSystemMessage("Dirty Tricks has reduced your accuracy by 25 for 8 seconds.");
    return true;
}
}
