#pragma once
#include <ctime>
#include "CombatQueueCommand.h"
#include "VluCommandoCombat.h"
#include "server/zone/managers/faction/BlackSunCombat.h"

// This initial command family deliberately contains no dwelling deletion path.
class VluCommandoCommand : public CombatQueueCommand {
    String ability;
public:
    VluCommandoCommand(const String& name, ZoneProcessServer* server)
        : CombatQueueCommand(name, server), ability(name.toLowerCase()) {}

    int doQueueCommand(CreatureObject* actor, const uint64& target, const UnicodeString& arguments) const override {
        const String required = VluCommandoCombat::skill(ability);
        if (actor == nullptr || !actor->isPlayerCreature() || required.isEmpty() || !actor->hasSkill(required))
            return GENERALERROR;
        auto ghost = actor->getPlayerObject();
        if (ghost == nullptr || !ghost->isOnline() || ghost->isLoading() || ghost->isAFK() ||
            actor->getZone() == nullptr || actor->isDead() || actor->isIncapacitated() ||
            actor->isRidingMount() || !checkStateMask(actor) || !checkInvalidLocomotions(actor)) return INVALIDSTATE;
        if (actor->getActiveSession(SessionFacadeType::TRADE) != nullptr ||
            actor->getActiveSession(SessionFacadeType::CRAFTING) != nullptr) return GENERALERROR;
        std::int64_t ready = 0, now = std::time(nullptr);
        if (!BlackSunCombat::number(ghost->getScreenPlayData("VluCommandoCooldown", ability), ready) || ready > now) {
            actor->sendSystemMessage("That Commando ability is still recharging.");
            return GENERALERROR;
        }
        if (VluCommandoCombat::weaponAttack(ability.hashCode())) {
            auto weapon = actor->getWeapon();
            const uint32 mask = SharedWeaponObjectTemplate::HEAVYWEAPON | SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON;
            if (weapon == nullptr || (weapon->getWeaponBitmask() & mask) == 0) return INVALIDWEAPON;
            // Reserve before combat observers: reentrant attempts cannot fire twice.
            // Failed admission still consumes recharge rather than risking a refund
            // after a partial observer/combat operation.
            ghost->setScreenPlayData("VluCommandoCooldown", ability, String::valueOf(now + VluCommandoCombat::recharge(ability)));
            return doCombatAction(actor, target, arguments);
        }
        if (actor->getHAM(CreatureAttribute::ACTION) <= 200 || actor->getHAM(CreatureAttribute::MIND) <= 150)
            return INSUFFICIENTHAM;
        ManagedReference<Buff*> effect = new Buff(actor, ability.hashCode(), ability == "blastshield" ? 12 : 20, BuffType::SKILL);
        Locker lock(effect);
        if (ability == "entrenchedgunner") {
            effect->setSkillModifier("knockdown_defense", 50);
            effect->setSkillModifier("intimidate_defense", 50);
        }
        ghost->setScreenPlayData("VluCommandoCooldown", ability, String::valueOf(now + VluCommandoCombat::recharge(ability)));
        actor->inflictDamage(actor, CreatureAttribute::ACTION, 200, true);
        actor->inflictDamage(actor, CreatureAttribute::MIND, 150, true);
        actor->addBuff(effect);
        actor->sendSystemMessage(ability == "blastshield" ?
            "Blast Shield: 50% less direct blast damage and 20% less other direct damage for 12 seconds." :
            "Entrenched Gunner: 25% less direct damage while stationary, and +50 knockdown and intimidation defense for 20 seconds.");
        return SUCCESS;
    }
};
