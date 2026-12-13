#pragma once
#include <ctime>
#include "VluBeastmasterPolicy.h"
#include "VluPikemanCombat.h"
#include "server/zone/objects/creature/ai/Creature.h"
#include "server/zone/objects/intangible/CreaturePetControlPolicy.h"
#include "server/zone/managers/faction/BlackSunCombat.h"

namespace VluBeastmasterCombat {
inline bool handler(CreatureObject* p) {
    return p && p->isPlayerCreature() && p->hasSkill("outdoors_creaturehandler_novice") &&
        p->getPlayerObject() && p->getPlayerObject()->isOnline() &&
        !p->getPlayerObject()->isLoading() && !p->getPlayerObject()->isAFK();
}
inline String key(CreatureObject* pet,const String& suffix) {
    return String::valueOf(pet->getObjectID())+":"+suffix;
}
inline std::int64_t number(CreatureObject* owner,const String& k) {
    std::int64_t value=0;
    if (!owner || !owner->getPlayerObject() ||
        !BlackSunCombat::number(owner->getPlayerObject()->getScreenPlayData("VluBeastmaster",k),value))
        return -1;
    return value;
}
inline void save(CreatureObject* owner,const String& k,std::int64_t value) {
    owner->getPlayerObject()->setScreenPlayData("VluBeastmaster",k,String::valueOf(value));
}
inline ManagedReference<CreatureObject*> owner(CreatureObject* pet) {
    if (!pet || !pet->isAiAgent() ||
        !CreaturePetControlPolicy::countsForCreatureHandler(pet->asAiAgent())) return nullptr;
    auto p=pet->getLinkedCreature().get();
    if (!handler(p)) return nullptr;
    return p;
}
inline bool active(CreatureObject* p,CreatureObject* pet,float range=48) {
    return handler(p) && owner(pet)==p && p->getZone() && pet->getZone()==p->getZone() &&
        p->getParentID()==pet->getParentID() && !pet->isDead() && !pet->isIncapacitated() &&
        !p->isDead() && !p->isIncapacitated() && p->isInRange(pet,range) &&
        CollisionManager::checkLineOfSight(p,pet);
}
inline ManagedReference<AiAgent*> selected(CreatureObject* p) {
    if (!handler(p)) return nullptr;
    auto ghost=p->getPlayerObject();
    auto id=number(p,"selected");
    for (int i=0;i<ghost->getActivePetsSize();++i) {
        auto pet=ghost->getActivePet(i);
        if (pet && (id==0 || id==static_cast<std::int64_t>(pet->getObjectID())) && active(p,pet))
            return pet;
    }
    return nullptr;
}
inline int role(CreatureObject* p,CreatureObject* pet) {
    auto value=number(p,key(pet,"role"));
    return value>=1 && value<=5 ? static_cast<int>(value) : 0;
}
inline int bond(CreatureObject* p,CreatureObject* pet) {
    return static_cast<int>(std::max<std::int64_t>(0,std::min<std::int64_t>(2500,number(p,key(pet,"bond")))));
}
inline int technique(CreatureObject* p,CreatureObject* pet,int slot) {
    if (number(p,key(pet,"techInitialized"))==0) return slot==1 ? 1 : 0;
    auto value=number(p,key(pet,"tech"+String::valueOf(slot)));
    return value>=1 && value<=5 ? static_cast<int>(value) : 0;
}
inline int training(CreatureObject* p,CreatureObject* pet,int kind) {
    if(kind<1 || kind>6) return 0;
    int ranks[6];
    for(int i=0;i<6;++i) {
        auto n=number(p,key(pet,"trainingRank"+String::valueOf(i+1)));
        if(n<0 || n>3) return 0;
        ranks[i]=static_cast<int>(n);
    }
    return VluBeastmasterPolicy::validTraining(ranks,bond(p,pet)) ? ranks[kind-1] : 0;
}
inline int doctrine(CreatureObject* p,CreatureObject* pet) {
    if(!active(p,pet) || !p->hasSkill("outdoors_creaturehandler_master")) return 0;
    auto savedMode=number(p,"doctrine");
    if(savedMode<1 || savedMode>2) return 0;
    int mode=static_cast<int>(savedMode);
    if(mode!=VluBeastmasterPolicy::ALPHA && mode!=VluBeastmasterPolicy::PACK) return 0;
    if(mode==VluBeastmasterPolicy::ALPHA && number(p,"alpha")!=static_cast<std::int64_t>(pet->getObjectID())) return 0;
    int count=0,used=0,largest=0;
    auto ghost=p->getPlayerObject();
    for(int i=0;i<ghost->getActivePetsSize();++i) {
        auto other=ghost->getActivePet(i);
        if(!other || !CreaturePetControlPolicy::countsForCreatureHandler(other)) continue;
        ++count;int cost=other->getLevel();
        if(cost<1 || cost>1000) return 0;
        used+=cost;largest=std::max(largest,cost);
    }
    return VluBeastmasterPolicy::doctrineEligible(mode,count,used,p->getSkillMod("tame_level"),
        largest,p->getSkillMod("keep_creature")) ? mode : 0;
}
inline int accuracy(CreatureObject* pet) {
    auto p=owner(pet);if(!p || !active(p,pet)) return 0;
    int mode=doctrine(p,pet);
    return training(p,pet,VluBeastmasterPolicy::ACCURACY)*5+(mode==1?10:mode==2?5:0);
}
inline float attackTime(CreatureObject* pet) {
    auto p=owner(pet);
    return p && active(p,pet) ? 1.f-.03f*training(p,pet,VluBeastmasterPolicy::SPEED) : 1.f;
}
inline int stateDefense(CreatureObject* pet) {
    auto p=owner(pet);
    return p && active(p,pet) ? 6*training(p,pet,VluBeastmasterPolicy::RESOLVE) : 0;
}
inline float recoveryRate(CreatureObject* pet) {
    auto p=owner(pet);
    return p && active(p,pet) && !p->isInCombat() && !pet->isInCombat() && pet->isHealableBy(p) ?
        1.f+.10f*training(p,pet,VluBeastmasterPolicy::RECOVERY) : 1.f;
}
inline float resistance(CreatureObject* target,float value) {
    return VluBeastmasterPolicy::rendResistance(value,target->getSkillMod("private_beast_rend"),
        VluPikemanCombat::playerControlled(target));
}
inline const char* title(int points) {
    switch(VluBeastmasterPolicy::bondLevel(points)) {
        case 2:return "Trusted Companion";
        case 3:return "Bonded Companion";
        case 4:return "Veteran Companion";
        case 5:return "Legendary Companion";
        default:return "Companion";
    }
}
inline void award(CreatureObject* p,CreatureObject* pet,int amount) {
    auto now=std::time(nullptr),day=now/86400;
    auto oldDay=number(p,"bondDay"),total=number(p,"bondDaily");
    if (oldDay<0 || total<0) return;
    if (oldDay!=day) { total=0; save(p,"bondDay",day); }
    amount=std::max(0,std::min(amount,250-static_cast<int>(std::min<std::int64_t>(250,total))));
    if (!amount) return;
    int old=bond(p,pet),next=VluBeastmasterPolicy::addBond(old,amount);
    save(p,key(pet,"bond"),next); save(p,"bondDaily",total+amount);
    if (VluBeastmasterPolicy::bondLevel(next)>VluBeastmasterPolicy::bondLevel(old))
        p->sendSystemMessage("Your companion has reached a new bond level. Open the Beast Journal to review its training.");
}
inline float outgoing(CreatureObject* pet) {
    auto p=owner(pet);
    if (!p || !active(p,pet)) return 1.f;
    bool apex=pet->hasBuff(STRING_HASHCODE("apexinstinct"));
    float factor=role(p,pet)==VluBeastmasterPolicy::RAVAGER ? (apex ? 1.20f : 1.10f) : 1.f;
    int mode=doctrine(p,pet);
    if(mode==VluBeastmasterPolicy::ALPHA) factor*=1.10f;
    if(mode==VluBeastmasterPolicy::PACK) {
        int count=0;auto ghost=p->getPlayerObject();
        for(int i=0;i<ghost->getActivePetsSize();++i)
            if(ghost->getActivePet(i) && CreaturePetControlPolicy::countsForCreatureHandler(ghost->getActivePet(i))) ++count;
        factor*=1.f+.10f/std::max(2,count);
    }
    if(pet->hasBuff(STRING_HASHCODE("primalfury"))) factor*=1.20f;
    if(role(p,pet)==VluBeastmasterPolicy::RAVAGER)
        factor*=1.f+.02f*training(p,pet,VluBeastmasterPolicy::SPECIALIST);
    return factor;
}
inline float incoming(CreatureObject* pet) {
    float pressure=pet && pet->hasBuff(STRING_HASHCODE("vluBeastArmorPressure")) ? 1.05f : 1.f;
    if(handler(pet)) {
        auto companion=selected(pet);
        if(companion && doctrine(pet,companion)==VluBeastmasterPolicy::ALPHA) pressure*=.95f;
        return pressure;
    }
    auto p=owner(pet);
    if(!p || !active(p,pet)) return pressure;
    if(pet->hasBuff(STRING_HASHCODE("primalfury"))) pressure*=1.15f;
    return role(p,pet)==VluBeastmasterPolicy::GUARDIAN ? pressure*
        ((pet->hasBuff(STRING_HASHCODE("apexinstinct")) ? .75f : .85f)-
         .02f*training(p,pet,VluBeastmasterPolicy::SPECIALIST)) : pressure;
}
inline void onHit(CreatureObject* attacker,CreatureObject* victim,int dealt) {
    if (!attacker || !victim || dealt<=0 || victim->isDead()) return;
    // Coordinated Assault uses the pet's normal legal combat path; it does not
    // deliver unmitigated scripted damage or bypass range/line-of-sight checks.
    if (handler(attacker) && attacker->hasBuff(STRING_HASHCODE("coordinatedassault"))) {
        auto pet=selected(attacker);
        attacker->removeBuff(STRING_HASHCODE("coordinatedassault"));
        if (pet && victim->isAttackableBy(attacker) && victim->isAttackableBy(pet) &&
            pet->isInRange(victim,6) && CollisionManager::checkLineOfSight(pet,victim)) {
            Locker lock(pet,attacker);
            if (!active(attacker,pet) || !victim->isAttackableBy(pet) ||
                !pet->isInRange(victim,6) || !CollisionManager::checkLineOfSight(pet,victim)) return;
            VluPikemanCombat::mod(pet,"vluBeastCoordination",5,"private_accuracy_bonus",25);
            pet->executeObjectControllerAction(STRING_HASHCODE("attack"),victim->getObjectID(),"");
        }
    }
    auto p=owner(attacker);
    if (!p || !active(p,attacker) || !victim->isAttackableBy(p)) return;
    Locker ownerLock(p,attacker);
    if (!active(p,attacker) || !victim->isAttackableBy(p)) return;
    bool wild=victim->isCreature() && !victim->isPet();
    if (VluBeastmasterPolicy::eligibleProgress(true,true,wild,victim->getLevel(),
        attacker->getLevel(),true,p->checkCooldownRecovery("vluBeastCombatBond"))) {
        p->updateCooldownTimer("vluBeastCombatBond",60000); award(p,attacker,5);
    }
    int r=role(p,attacker);
    bool apex=attacker->hasBuff(STRING_HASHCODE("apexinstinct"));
    if (r==VluBeastmasterPolicy::GUARDIAN && victim->isAiAgent() && !victim->isPet() &&
        victim->checkCooldownRecovery("vluBeastAttention")) {
        victim->updateCooldownTimer("vluBeastAttention",apex ? 15000 : 30000);
        victim->asAiAgent()->setDefender(attacker);
    }
    if (r==VluBeastmasterPolicy::RAVAGER && attacker->checkCooldownRecovery("vluBeastPressure")) {
        attacker->updateCooldownTimer("vluBeastPressure",20000);
        VluPikemanCombat::mod(victim,"vluBeastArmorPressure",apex ? 12 : 8,"private_beast_pressure",1);
    }
    if(r==VluBeastmasterPolicy::RAVAGER && victim->checkCooldownRecovery("vluBeastRendStack")) {
        victim->updateCooldownTimer("vluBeastRendStack",5000);
        VluPikemanCombat::mod(victim,"vluBeastRend",12,"private_beast_rend",
            std::min(3,std::max(0,victim->getSkillMod("private_beast_rend"))+1));
    }
    if (r==VluBeastmasterPolicy::VENOMOUS && attacker->checkCooldownRecovery("vluBeastVenom")) {
        attacker->updateCooldownTimer("vluBeastVenom",20000);
        victim->addDotState(attacker,CreatureState::POISONED,STRING_HASHCODE("vluBeastVenom"),
            (apex ? 750 : 500)+50*training(p,attacker,VluBeastmasterPolicy::SPECIALIST),CreatureAttribute::HEALTH,12,75,
            victim->getSkillMod("resistance_poison")+victim->getSkillMod("poison_disease_resist"));
        VluPikemanCombat::mod(victim,"vluBeastVenomHealing",8,"private_beast_healing_penalty",15);
    }
    if (r==VluBeastmasterPolicy::STALKER && attacker->hasBuff(STRING_HASHCODE("savagepursuit"))) {
        attacker->removeBuff(STRING_HASHCODE("savagepursuit"));
        int seconds=VluPikemanCombat::control(victim);
        if (seconds) {
            victim->setSnaredState(seconds);
            victim->setNextAttackDelay(0,apex ? 2 : 1);
            victim->removeBuff(STRING_HASHCODE("skill_buff_mask_scent"));
        }
    }
    if (r==VluBeastmasterPolicy::SUPPORT && p->isHealableBy(attacker) && attacker->checkCooldownRecovery("vluBeastSupport")) {
        attacker->updateCooldownTimer("vluBeastSupport",30000);
        for (int pool: {CreatureAttribute::HEALTH,CreatureAttribute::ACTION,CreatureAttribute::MIND})
            p->healDamage(attacker,pool,std::min(apex ? 10000 : 5000,
                p->getMaxHAM(pool)*((apex?10:5)+training(p,attacker,VluBeastmasterPolicy::SPECIALIST))/100));
    }
}
inline int intercept(CreatureObject* defender,int damage,CreatureObject* enemy) {
    if (!handler(defender) || !enemy || !defender->hasBuff(STRING_HASHCODE("guardiansbond"))) return damage;
    auto pet=selected(defender);
    if (!pet || role(defender,pet)!=VluBeastmasterPolicy::GUARDIAN ||
        !pet->isAttackableBy(enemy)) return damage;
    Locker lock(pet,defender);
    if (!active(defender,pet) || !pet->isAttackableBy(enemy)) return damage;
    auto spent=number(defender,"guardianSpent");
    if (spent<0 || spent>=10000) return damage;
    int transfer=VluBeastmasterPolicy::interception(damage,pet->getHAM(CreatureAttribute::HEALTH),10000-spent);
    save(defender,"guardianSpent",spent+transfer);
    if (transfer) pet->inflictDamage(enemy,CreatureAttribute::HEALTH,transfer,true);
    return damage-transfer;
}
void showJournal(CreatureObject* player,uint64 control=0,int slot=0);
bool useSupply(CreatureObject* player,uint64 item);
}
