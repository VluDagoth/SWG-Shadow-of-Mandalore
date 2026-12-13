#pragma once
#include <ctime>
#include "CombatQueueCommand.h"
#include "VluSmugglerCombat.h"
#include "server/zone/managers/director/DirectorManager.h"
#include "server/zone/managers/faction/BlackSunCombat.h"

class VluSmugglerCommand : public CombatQueueCommand {
    String ability;
public:
    VluSmugglerCommand(const String& name, ZoneProcessServer* server)
        : CombatQueueCommand(name, server), ability(name.toLowerCase()) {}
    int doQueueCommand(CreatureObject* actor, const uint64& target, const UnicodeString& arguments) const override {
        const String required = VluSmugglerCombat::skill(ability);
        if (actor == nullptr || !actor->isPlayerCreature() || required.isEmpty() || !actor->hasSkill(required)) return GENERALERROR;
        auto ghost = actor->getPlayerObject();
        if (ghost == nullptr || !ghost->isOnline() || ghost->isAFK() || actor->getZone() == nullptr ||
            actor->isDead() || actor->isIncapacitated() || actor->isRidingMount() ||
            !checkStateMask(actor) || !checkInvalidLocomotions(actor)) return INVALIDSTATE;
        if (ability == "underworldnetwork") {
            Lua* lua = DirectorManager::instance()->getLuaInstance();
            Reference<LuaFunction*> menu = lua->createFunction("VluSmuggler", "showMenu", 0);
            *menu << actor;
            menu->callFunction();
            return SUCCESS;
        }
        // Durable recharges: relogging must not reset an escape/offensive burst.
        std::int64_t ready = 0, now = std::time(nullptr);
        if (!BlackSunCombat::number(ghost->getScreenPlayData("VluSmugglerCooldown", ability), ready) || ready > now) {
            actor->sendSystemMessage("That Smuggler ability is still recharging.");
            return GENERALERROR;
        }
        const bool personal = ability == "loadeddice" || ability == "slipthenet";
        if (!personal) {
            if (ability == "nothingpersonal") {
                auto object = actor->getZoneServer()->getObject(target);
                auto victim = object != nullptr ? object->asCreatureObject() : nullptr;
                if (victim == nullptr) return INVALIDTARGET;
                Locker lock(victim, actor);
                if (!VluSmugglerCombat::wounded(victim)) {
                    actor->sendSystemMessage("Nothing Personal requires a target at or below 35% health.");
                    return INVALIDTARGET;
                }
            }
            const int result = doCombatAction(actor, target, arguments);
            if (result == SUCCESS)
                ghost->setScreenPlayData("VluSmugglerCooldown", ability, String::valueOf(now + VluSmugglerCombat::recharge(ability)));
            return result;
        }
        if (actor->getActiveSession(SessionFacadeType::TRADE) != nullptr || actor->getActiveSession(SessionFacadeType::CRAFTING) != nullptr)
            return GENERALERROR;
        if (actor->getHAM(CreatureAttribute::ACTION) <= 150 || actor->getHAM(CreatureAttribute::MIND) <= 100) return INSUFFICIENTHAM;
        ManagedReference<Buff*> effect = new Buff(actor, ability.hashCode(), ability == "loadeddice" ? 15 : 8, BuffType::SKILL);
        Locker lock(effect);
        if (ability == "loadeddice") {
            effect->setSkillModifier("private_pistol_accuracy", 40);
            effect->setSkillModifier("private_smuggler_critical", 20);
        } else {
            for (const uint64 state : {CreatureState::IMMOBILIZED, CreatureState::FROZEN}) {
                if (actor->hasState(state)) {
                    actor->removeBuff(Long::hashCode(state));
                    actor->clearState(state);
                }
            }
            effect->setSpeedMultiplierMod(1.5f);
            effect->setAccelerationMultiplierMod(1.5f);
        }
        ghost->setScreenPlayData("VluSmugglerCooldown", ability, String::valueOf(now + VluSmugglerCombat::recharge(ability)));
        actor->inflictDamage(actor, CreatureAttribute::ACTION, 150, true);
        actor->inflictDamage(actor, CreatureAttribute::MIND, 100, true);
        actor->addBuff(effect);
        actor->sendSystemMessage(ability == "loadeddice" ?
            "Loaded Dice: +40 pistol accuracy and a 20% chance for 50% additional pistol damage for 15 seconds." :
            "Slip the Net: movement snares removed; +50% movement speed for 8 seconds. Other harmful states remain.");
        return SUCCESS;
    }
};
