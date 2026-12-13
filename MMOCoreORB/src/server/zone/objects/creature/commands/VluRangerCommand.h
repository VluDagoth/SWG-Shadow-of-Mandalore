#pragma once
#include <ctime>
#include "CombatQueueCommand.h"
#include "server/zone/objects/creature/buffs/Buff.h"
#include "server/zone/managers/director/DirectorManager.h"
#include "server/zone/managers/faction/BlackSunCombat.h"
#include "server/zone/objects/area/CampSiteActiveArea.h"

class VluRangerCommand : public CombatQueueCommand {
    String ability;
public:
    static String required(const String& name) {
        if (name == "rangerambush") return "outdoors_ranger_movement_04";
        if (name == "huntersfocus") return "outdoors_ranger_master";
        if (name == "wildernessrecovery") return "outdoors_ranger_support_04";
        if (name == "expeditionjournal") return "outdoors_ranger_novice";
        return "";
    }
    VluRangerCommand(const String& name, ZoneProcessServer* server)
        : CombatQueueCommand(name, server), ability(name.toLowerCase()) {}
    int doQueueCommand(CreatureObject* actor, const uint64& target, const UnicodeString& arguments) const override {
        const String skill = required(ability);
        if (actor == nullptr || !actor->isPlayerCreature() || skill.isEmpty() || !actor->hasSkill(skill)) return GENERALERROR;
        auto ghost = actor->getPlayerObject();
        if (ghost == nullptr || !ghost->isOnline() || ghost->isAFK() || actor->getZone() == nullptr ||
            actor->isDead() || actor->isIncapacitated() || actor->isRidingMount() ||
            !checkStateMask(actor) || !checkInvalidLocomotions(actor)) return INVALIDSTATE;
        if (ability == "expeditionjournal") {
            auto lua = DirectorManager::instance()->getLuaInstance();
            Reference<LuaFunction*> menu = lua->createFunction("VluRanger", "showMenu", 0);
            *menu << actor; menu->callFunction();
            return SUCCESS;
        }
        std::int64_t ready = 0, now = std::time(nullptr);
        if (!BlackSunCombat::number(ghost->getScreenPlayData("VluRangerCooldown", ability), ready) || ready > now) {
            actor->sendSystemMessage("That Ranger ability is still recharging."); return GENERALERROR;
        }
        if (ability == "rangerambush") {
            if (actor->isInCombat() || actor->getSkillModFromBuffs("private_conceal") <= 0) {
                actor->sendSystemMessage("Ranger Ambush requires camouflage and must open combat."); return GENERALERROR;
            }
            const int result = doCombatAction(actor, target, arguments);
            if (result == SUCCESS) {
                ghost->setScreenPlayData("VluRangerCooldown", ability, String::valueOf(now + 45));
                actor->removeBuff(STRING_HASHCODE("skill_buff_mask_scent"));
            }
            return result;
        }
        if (actor->getActiveSession(SessionFacadeType::TRADE) != nullptr || actor->getActiveSession(SessionFacadeType::CRAFTING) != nullptr)
            return GENERALERROR;
        if (ability == "wildernessrecovery") {
            auto camp = actor->getCurrentCamp();
            if (camp == nullptr || actor->isInCombat() || actor->getParentID() != 0) {
                actor->sendSystemMessage("Wilderness Recovery requires an active Scout/Ranger camp and no combat."); return GENERALERROR;
            }
            Locker campLock(camp, actor);
            if (camp->isAbandoned()) return GENERALERROR;
            ghost->setScreenPlayData("VluRangerCooldown", ability, String::valueOf(now + 180));
            for (int pool : {CreatureAttribute::HEALTH, CreatureAttribute::ACTION, CreatureAttribute::MIND})
                actor->healDamage(actor, pool, std::min(10000, actor->getMaxHAM(pool) / 5));
            actor->sendSystemMessage("Wilderness Recovery restores up to 20% of each HAM pool, capped at 10,000 per pool. Recharge: three minutes.");
            return SUCCESS;
        }
        if (actor->getHAM(CreatureAttribute::ACTION) <= 150 || actor->getHAM(CreatureAttribute::MIND) <= 100) return INSUFFICIENTHAM;
        ManagedReference<Buff*> buff = new Buff(actor, ability.hashCode(), 20, BuffType::SKILL);
        Locker buffLock(buff);
        buff->setSkillModifier("private_accuracy_bonus", 40);
        buff->setSkillModifier("ranged_defense", 25);
        buff->setSkillModifier("melee_defense", 25);
        ghost->setScreenPlayData("VluRangerCooldown", ability, String::valueOf(now + 90));
        actor->inflictDamage(actor, CreatureAttribute::ACTION, 150, true);
        actor->inflictDamage(actor, CreatureAttribute::MIND, 100, true);
        actor->addBuff(buff);
        actor->sendSystemMessage("Hunter's Focus: +40 accuracy and +25 melee/ranged defense for 20 seconds.");
        return SUCCESS;
    }
};
