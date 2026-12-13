#pragma once
#include "CombatQueueCommand.h"
#include "VluHunterCombat.h"
#include "PropellingBootsCleanse.h"
#include "server/zone/managers/director/DirectorManager.h"
class VluHunterCommand : public CombatQueueCommand {
    String ability;
public:
    VluHunterCommand(const String& n,ZoneProcessServer* s):CombatQueueCommand(n,s),ability(n.toLowerCase()) {}
    int doQueueCommand(CreatureObject* p,const uint64& target,const UnicodeString& args) const override {
        using namespace VluHunterCombat;
        if (!trained(p)) {
            if (p) p->sendSystemMessage("You must be an active Master Bounty Hunter to use this Guild ability.");
            return GENERALERROR;
        }
        if (!p->getZone() || p->isDead() || p->isIncapacitated() || p->isRidingMount() ||
            p->isInvisible() || !checkStateMask(p) || !checkInvalidLocomotions(p) ||
            p->getActiveSession(SessionFacadeType::TRADE) || p->getActiveSession(SessionFacadeType::CRAFTING))
            return INVALIDSTATE;
        if (ability=="huntersdossier") {
            Lua* lua=DirectorManager::instance()->getLuaInstance();
            Reference<LuaFunction*> f=lua->createFunction("VluHunterGuild","showMenu",0);*f<<p;f->callFunction();
            return SUCCESS;
        }
        const auto now=std::time(nullptr);
        const String cd="cooldown:"+ability;
        if (value(p,cd)<0 || value(p,cd)>now) return GENERALERROR;
        if (ability=="targetanalysis") {
            auto obj=p->getZoneServer()->getObject(target);
            auto t=obj ? obj->asCreatureObject() : nullptr;
            if (!t || t==p) return INVALIDTARGET;
            Locker lock(t,p);
            if (!t->isAttackableBy(p) || t->isDead() || t->isIncapacitated() || t->isInvisible() ||
                p->getZone()!=t->getZone() || p->getParentID()!=t->getParentID() ||
                !p->isInRange(t,64) || !CollisionManager::checkLineOfSight(p,t)) return INVALIDTARGET;
            auto g=p->getPlayerObject();String id=String::valueOf(t->getObjectID());
            if (g->getScreenPlayData("VluHunterGuild","quarry")!=id || value(p,"markUntil")<now) {
                save(p,"analysis",0);save(p,"analysisAt",now);
                p->removeBuff(STRING_HASHCODE("vluHunterExecutionTell"));
            }
            g->setScreenPlayData("VluHunterGuild","quarry",id);
            save(p,"markUntil",now+300);save(p,cd,now+5);
            p->sendSystemMessage("Quarry marked for five minutes. Successful non-Force hits build analysis; switching quarry resets it. Marking grants no combat rights.");
            return SUCCESS;
        }
        int tech=ability=="breachshot" ? 1 : ability=="neuraldisruptor" ? 2 :
            ability=="concussionrocket" ? 3 : ability=="capturecable" ? 4 :
            ability=="countermeasureburst" ? 5 : ability=="adaptiveshield" ? 6 :
            ability=="executionprotocol" ? 7 : 0;
        if (!equipped(p,tech)) {
            p->sendSystemMessage("Unlock and equip this technique through the Hunter's Dossier.");return GENERALERROR;
        }
        int recharge=tech==1 ? 12 : tech==2 ? 30 : tech==3 ? 30 : tech==4 ? 25 : tech==5 ? 90 : tech==6 ? 120 : 60;
        if (tech==5 || tech==6) {
            if (p->getHAM(CreatureAttribute::ACTION)<=200 || p->getHAM(CreatureAttribute::MIND)<=150) return INSUFFICIENTHAM;
            // Boots and Countermeasure share escape recovery; neither bypasses the other's lock.
            if (tech==5 && (value(p,"escapeReady")<0 || value(p,"escapeReady")>now ||
                !p->checkCooldownRecovery("propellingBoots"))) return GENERALERROR;
            save(p,cd,now+recharge);
            p->inflictDamage(p,CreatureAttribute::ACTION,200,true);p->inflictDamage(p,CreatureAttribute::MIND,150,true);
            if (tech==5) {
                save(p,"escapeReady",now+60);
                for (uint64 state: {CreatureState::IMMOBILIZED,CreatureState::FROZEN,CreatureState::DIZZY,CreatureState::STUNNED}) {
                    p->removeBuff(Long::hashCode(state));p->clearState(state);
                }
                VluPikemanCombat::mod(p,"countermeasureburst",6,"knockdown_defense",50);
            } else {
                save(p,"shieldRemaining",std::min(30000,p->getMaxHAM(CreatureAttribute::HEALTH)/(module(p,3) ? 4 : 5)));
                VluPikemanCombat::mod(p,"adaptiveshield",20,"private_hunter_shield",1);
            }
            return SUCCESS;
        }
        auto obj=p->getZoneServer()->getObject(target);auto t=obj ? obj->asCreatureObject() : nullptr;
        if (!t || t==p) return INVALIDTARGET;
        Locker lock(t,p);
        if (!quarry(p,t) || !t->isAttackableBy(p) || !CollisionManager::checkLineOfSight(p,t)) return INVALIDTARGET;
        if (tech==7) {
            if (!VluHunterPolicy::execution(t->getHAM(CreatureAttribute::HEALTH),t->getMaxHAM(CreatureAttribute::HEALTH),analysis(p,t)))
                return INVALIDTARGET;
            if (!p->hasBuff(STRING_HASHCODE("vluHunterExecutionTell"))) {
                VluPikemanCombat::mod(p,"vluHunterExecutionTell",5,"private_hunter_execution_tell",1);
                save(p,"executionAt",now+2);
                t->sendSystemMessage("Your hunter is preparing Execution Protocol! Break line of sight or disrupt the attack.");
                p->sendSystemMessage("Execution Protocol charging: activate again in two seconds, within five seconds.");
                return SUCCESS;
            }
            if (value(p,"executionAt")>now) return GENERALERROR;
            p->removeBuff(STRING_HASHCODE("vluHunterExecutionTell"));
        }
        save(p,cd,now+recharge);
        lock.release();
        return doCombatAction(p,target,args);
    }
};
