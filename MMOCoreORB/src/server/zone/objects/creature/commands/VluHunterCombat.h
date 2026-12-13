#pragma once
#include <ctime>
#include <set>
#include "VluHunterPolicy.h"
#include "VluPikemanCombat.h"
#include "server/zone/managers/faction/BlackSunCombat.h"
namespace VluHunterCombat {
inline std::int64_t value(CreatureObject* p,const String& k) {
    std::int64_t n=0;
    auto g=p ? p->getPlayerObject() : nullptr;
    return g && BlackSunCombat::number(g->getScreenPlayData("VluHunterGuild",k),n) ? n : -1;
}
inline void save(CreatureObject* p,const String& k,std::int64_t n) {
    auto g=p ? p->getPlayerObject() : nullptr;
    if (g) g->setScreenPlayData("VluHunterGuild",k,String::valueOf(n));
}
inline bool trained(CreatureObject* p) {
    if (!p || !p->isPlayerCreature() || !p->hasSkill("combat_bountyhunter_master")) return false;
    auto g=p->getPlayerObject();
    const auto rep=value(p,"rep");
    return g && g->isOnline() && !g->isLoading() && !g->isAFK() && rep>=0 && rep<=10000;
}
inline int rank(CreatureObject* p) { return trained(p) ? VluHunterPolicy::rank(value(p,"rep")) : 0; }
inline int specialization(CreatureObject* p) {
    auto n=value(p,"specialization"); return n>=1 && n<=3 ? n : 0;
}
inline bool quarry(CreatureObject* p,CreatureObject* t) {
    if (!trained(p) || !t || p==t || !p->getZone() || p->getZone()!=t->getZone() ||
        p->getParentID()!=t->getParentID() || p->isDead() || p->isIncapacitated() ||
        t->isDead() || t->isIncapacitated() || t->isInvisible()) return false;
    auto g=p->getPlayerObject();
    return value(p,"markUntil")>=std::time(nullptr) &&
        g->getScreenPlayData("VluHunterGuild","quarry")==String::valueOf(t->getObjectID());
}
inline int analysis(CreatureObject* p,CreatureObject* t) {
    return VluHunterPolicy::analysis(value(p,"analysis"),value(p,"analysisAt"),
        std::time(nullptr),quarry(p,t));
}
inline bool equipped(CreatureObject* p,int technique) {
    int r=rank(p);
    if (!r || technique<1 || technique>7 || r<VluHunterPolicy::requiredRank(technique)) return false;
    for (int i=1;i<=VluHunterPolicy::slots(r);++i) {
        auto g=p->getPlayerObject();String k="slot"+String::valueOf(i);
        String raw=g->getScreenPlayData("VluHunterGuild",k);
        int n=raw.isEmpty() ? (i==1 ? 1 : i==2 ? 5 : 0) : value(p,k);
        if (n==technique) return true;
    }
    return false;
}
inline bool armorSet(CreatureObject* p) {
    if (!trained(p)) return false;
    std::set<uint64> pieces;
    for (int i=0;i<p->getSlottedObjectsSize();++i) {
        auto item=p->getSlottedObject(i);
        if (!item || !item->asTangibleObject() || item->asTangibleObject()->isBroken()) continue;
        for (const char* part: {"helmet","chest_plate","leggings","boots","gloves",
             "bicep_l","bicep_r","bracer_l","bracer_r","belt"}) {
            String path=String("object/tangible/wearables/armor/bounty_hunter/vlu_hunter_")+part+".iff";
            if (item->getServerObjectCRC()==path.hashCode()) pieces.insert(item->getObjectID());
        }
    }
    return pieces.size()>=4;
}
inline bool module(CreatureObject* p,int n) {
    return trained(p) && n>=1 && n<=3 && value(p,"module")==n &&
        value(p,"unlockModule"+String::valueOf(n))==1;
}
inline bool trackingUpgrade(CreatureObject* p) {
    return trained(p) && value(p,"unlockTracking")==1;
}
inline int accuracy(CreatureObject* p,CreatureObject* t) {
    if (!quarry(p,t)) return 0;
    int bonus=module(p,1) ? 5 : 0;
    if (value(p,"armorBonus")==1 && armorSet(p)) bonus+=10;
    return std::min(45,analysis(p,t)/5+rank(p)*2+bonus);
}
inline int defense(CreatureObject* p) {
    if (!trained(p)) return 0;
    return (specialization(p)==VluHunterPolicy::ENFORCER ? 20 : 0)+
        (value(p,"armorBonus")==2 && armorSet(p) ? 10 : 0);
}
inline void awardPvp(CreatureObject* p,CreatureObject* target) {
    if (!trained(p) || !target || !target->isPlayerCreature() || p==target) return;
    auto a=p->getPlayerObject(),b=target->getPlayerObject();
    if (!a || !b || !a->getAccountID() || !b->getAccountID() || a->getAccountID()==b->getAccountID() ||
        (p->getGroupID()!=0 && p->getGroupID()==target->getGroupID())) return;
    const auto now=std::time(nullptr),day=now/86400;
    String pair="pvpAccount:"+String::valueOf(b->getAccountID());
    auto until=value(p,pair),lastDay=value(p,"pvpDay"),count=value(p,"pvpCount"),rep=value(p,"rep");
    if (until<0 || until>now || lastDay<0 || lastDay>day || count<0 || count>3 || rep<0 || rep>10000) return;
    if (lastDay!=day) count=0;
    if (count>=3) return;
    // Reserve before award; multiple objectives and same-account alts cannot
    // duplicate progression. Paid bounty balances/payouts remain untouched.
    save(p,pair,now+7*86400);save(p,"pvpDay",day);save(p,"pvpCount",count+1);
    save(p,"rep",VluHunterPolicy::reputation(rep,15));
    p->sendSystemMessage("Hunter's Guild: +15 reputation. This target account cannot grant reputation again for seven days; three PvP reputation awards per day.");
}
inline float resistance(TangibleObject* a,CreatureObject* t,uint32 command,float resistance) {
    auto p=a ? a->asCreatureObject() : nullptr;
    if (command!=STRING_HASHCODE("breachshot") || !quarry(p,t)) return resistance;
    return VluHunterPolicy::penetration(resistance,analysis(p,t),
        specialization(p)==VluHunterPolicy::EXECUTIONER);
}
inline int absorb(CreatureObject* p,int damage) {
    if (!trained(p) || !p->hasBuff(STRING_HASHCODE("adaptiveshield"))) return damage;
    auto remaining=value(p,"shieldRemaining");
    int absorbed=VluHunterPolicy::shield(damage,std::min<std::int64_t>(30000,std::max<std::int64_t>(0,remaining)));
    save(p,"shieldRemaining",std::max<std::int64_t>(0,remaining-absorbed));
    if (remaining<=absorbed) p->removeBuff(STRING_HASHCODE("adaptiveshield"));
    return damage-absorbed;
}
inline void onHit(CreatureObject* p,CreatureObject* t,uint32 c) {
    if (!quarry(p,t)) return;
    const auto now=std::time(nullptr);
    if (c==STRING_HASHCODE("breachshot") || c==STRING_HASHCODE("executionprotocol")) {
        save(p,"analysis",0);save(p,"analysisAt",now);
    } else if (p->checkCooldownRecovery("vluHunterAnalysisGain")) {
        p->updateCooldownTimer("vluHunterAnalysisGain",1000);
        const int gain=(specialization(p)==VluHunterPolicy::PURSUER ? 7 : 5)+(module(p,2) ? 1 : 0);
        save(p,"analysis",std::min(100,analysis(p,t)+gain));save(p,"analysisAt",now);
    }
    if (c==STRING_HASHCODE("neuraldisruptor") && t->checkCooldownRecovery("vluHunterDisruption")) {
        t->updateCooldownTimer("vluHunterDisruption",20000);
        if (System::random(99)<std::max(20,std::min(80,80-t->getSkillMod("stun_defense")/5))) {
            VluPikemanCombat::mod(t,"vluHunterNeural",8,"private_hunter_cost_penalty",15);
            VluPikemanCombat::mod(t,"vluHunterHealing",8,"private_hunter_healing_penalty",20);
        }
    }
    if ((c==STRING_HASHCODE("capturecable") || c==STRING_HASHCODE("concussionrocket")) &&
        !t->hasBuff(STRING_HASHCODE("countermeasureburst"))) {
        int seconds=VluPikemanCombat::control(t);
        if (seconds) {
            if (c==STRING_HASHCODE("capturecable")) t->setSnaredState(seconds);
            else t->setNextAttackDelay(0,std::min(2,seconds));
        }
    }
}
}
