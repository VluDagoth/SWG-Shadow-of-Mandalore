#pragma once
#include "VluPikemanPolicy.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "server/zone/Zone.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "terrain/manager/TerrainManager.h"

namespace VluPikemanCombat {
inline bool trained(CreatureObject* p) {
    return p && p->isPlayerCreature() && p->hasSkill("combat_polearm_novice") &&
        p->getWeapon() && p->getWeapon()->isPolearmWeaponObject();
}
inline String skill(const String& name) {
    if (name=="longthrust" || name=="phalanxstance" || name=="reaverstance" || name=="pursuerstance")
        return "combat_polearm_novice";
    if (name=="sweepingarc") return "combat_polearm_accuracy_02";
    if (name=="hookanddrag") return "combat_polearm_accuracy_04";
    if (name=="brace") return "combat_polearm_ability_02";
    if (name=="impalingthrust") return "combat_polearm_support_04";
    if (name=="hamstringsweep") return "combat_polearm_ability_04";
    if (name=="disruptingjab") return "combat_polearm_speed_04";
    if (name=="vaultingadvance") return "combat_polearm_speed_02";
    if (name=="holdtheline") return "combat_polearm_support_03";
    if (name=="spearhead") return "combat_polearm_master";
    return "";
}
inline bool attack(uint32 c) {
    return c==STRING_HASHCODE("longthrust") || c==STRING_HASHCODE("sweepingarc") ||
        c==STRING_HASHCODE("hookanddrag") || c==STRING_HASHCODE("impalingthrust") ||
        c==STRING_HASHCODE("hamstringsweep") || c==STRING_HASHCODE("disruptingjab");
}
inline bool finisher(uint32 c) {
    return c==STRING_HASHCODE("longthrust") || c==STRING_HASHCODE("impalingthrust") ||
        c==STRING_HASHCODE("sweepingarc");
}
inline void mod(CreatureObject* p, const String& key, int duration, const String& name, int value) {
    ManagedReference<Buff*> b=new Buff(p,key.hashCode(),duration,BuffType::SKILL);
    Locker lock(b); b->setSkillModifier(name,value); p->addBuff(b);
}
inline int stance(CreatureObject* p) {
    if (!trained(p)) return 0;
    if (p->hasBuff(STRING_HASHCODE("phalanxstance"))) return VluPikemanPolicy::PHALANX;
    if (p->hasBuff(STRING_HASHCODE("reaverstance"))) return VluPikemanPolicy::REAVER;
    if (p->hasBuff(STRING_HASHCODE("pursuerstance"))) return VluPikemanPolicy::PURSUER;
    return 0;
}
inline float outgoing(CreatureObject* p,uint32 c) {
    float weakened=p ? 1.f-std::max(0,std::min(10,p->getSkillMod("private_pike_weaken")))/100.f : 1.f;
    if (!trained(p)) return weakened;
    int stacks=p->hasBuff(STRING_HASHCODE("spearhead")) ? p->getSkillMod("private_pike_momentum") : 0;
    return weakened*VluPikemanPolicy::outgoing(stance(p),stacks,finisher(c),
        p->hasBuff(STRING_HASHCODE("vluPikeCounter")));
}
inline float incoming(CreatureObject* p) {
    return trained(p) ? VluPikemanPolicy::incoming(stance(p),p->hasBuff(STRING_HASHCODE("brace"))) : 1.f;
}
inline bool playerControlled(CreatureObject* p) {
    if (!p) return false;
    auto owner=p->getLinkedCreature().get();
    return p->isPlayerCreature() || (p->isPet() && owner && owner->isPlayerCreature());
}
inline bool boss(CreatureObject* p) { return p && !playerControlled(p) && p->getLevel()>=300; }
inline void defended(CreatureObject* p) {
    if (!trained(p) || !p->hasBuff(STRING_HASHCODE("brace"))) return;
    p->removeBuff(STRING_HASHCODE("brace"));
    mod(p,"vluPikeCounter",8,"private_pike_counter",1);
    if (p->hasBuff(STRING_HASHCODE("spearhead")))
        mod(p,"vluPikeMomentum",20,"private_pike_momentum",
            VluPikemanPolicy::momentum(p->getSkillMod("private_pike_momentum"),true));
}
inline int control(CreatureObject* p) {
    if (!p || p->isDead() || p->isIncapacitated()) return 0;
    if (p->hasBuff(STRING_HASHCODE("countermeasureburst"))) return 0;
    if (boss(p)) {
        if (p->checkCooldownRecovery("vluPikeBossWeakness")) {
            p->updateCooldownTimer("vluPikeBossWeakness",20000);
            mod(p,"vluPikeBossWeakness",8,"private_pike_weaken",10);
        }
        return 0;
    }
    // Shared across every new Pikeman/Handler control, not per attacker.
    if (!p->checkCooldownRecovery("vluBeastPikeControl")) return 0;
    if (trained(p) && p->hasSkill("combat_polearm_master") &&
        p->hasBuff(STRING_HASHCODE("spearhead")) && System::random(99)<50) return 0;
    int count=p->getSkillMod("private_beast_pike_dr");
    int seconds=VluPikemanPolicy::controlSeconds(playerControlled(p),count,false);
    if (!seconds) return 0;
    p->updateCooldownTimer("vluBeastPikeControl",12000);
    mod(p,"vluBeastPikeDR",45,"private_beast_pike_dr",std::min(2,count+1));
    return seconds;
}
inline bool move(CreatureObject* p,float x,float y,bool perform=true) {
    if (!p || !p->getZone() || !std::isfinite(x) || !std::isfinite(y) ||
        std::abs(x)>8100 || std::abs(y)>8100 || p->getParentID()!=0 ||
        p->isRidingMount() || p->isSwimming() || p->isDead() || p->isIncapacitated() ||
        p->hasState(CreatureState::FROZEN) || p->hasState(CreatureState::IMMOBILIZED) ||
        p->getPosture()!=CreaturePosture::UPRIGHT) return false;
    Zone* zone=p->getZone();
    auto planet=zone->getPlanetManager();
    auto terrain=planet ? planet->getTerrainManager() : nullptr;
    if (!terrain) return false;
    float ox=p->getPositionX(),oy=p->getPositionY(),oz=p->getPositionZ();
    float distance=std::hypot(x-ox,y-oy),z=zone->getHeight(x,y);
    if (!VluPikemanPolicy::validMove(distance,z-oz,true,true,true,true)) return false;
    // Sweep overlapping capsules along the entire route; no endpoint-only leap.
    int steps=static_cast<int>(std::ceil(distance/.25f));
    float last=oz;
    for (int i=1;i<=steps;++i) {
        float sx=ox+(x-ox)*i/steps,sy=oy+(y-oy)*i/steps,sz=zone->getHeight(sx,sy);
        float water=0;
        if (!std::isfinite(sz) || std::abs(sz-last)>.5f ||
            (terrain->getWaterHeight(sx,sy,water) && water>sz+.25f) ||
            CollisionManager::checkSphereCollision(Vector3(sx,sy,sz+.75f),.6f,zone) ||
            CollisionManager::checkSphereCollision(Vector3(sx,sy,sz+1.4f),.6f,zone))
            return false;
        last=sz;
    }
    if (perform) p->teleport(x,z,y,0);
    return true;
}
inline void onHit(CreatureObject* actor,CreatureObject* target,uint32 c) {
    if (!trained(actor) || !target || target->isDead()) return;
    if (finisher(c)) {
        actor->removeBuff(STRING_HASHCODE("vluPikeMomentum"));
        actor->removeBuff(STRING_HASHCODE("vluPikeCounter"));
    } else if (actor->hasBuff(STRING_HASHCODE("spearhead")) &&
               actor->hasSkill("combat_polearm_master") && actor->checkCooldownRecovery("vluPikeGain")) {
        actor->updateCooldownTimer("vluPikeGain",1000);
        mod(actor,"vluPikeMomentum",20,"private_pike_momentum",
            VluPikemanPolicy::momentum(actor->getSkillMod("private_pike_momentum"),false));
    }
    if (c==STRING_HASHCODE("impalingthrust")) {
        target->addDotState(actor,CreatureState::BLEEDING,c,
            stance(actor)==VluPikemanPolicy::REAVER ? 900 : 750,CreatureAttribute::HEALTH,12,80,
            target->getSkillMod("bleeding_defense"));
    }
    if (c!=STRING_HASHCODE("hookanddrag") && c!=STRING_HASHCODE("hamstringsweep") &&
        c!=STRING_HASHCODE("disruptingjab")) return;
    int seconds=control(target);
    if (!seconds) return;
    if (c==STRING_HASHCODE("disruptingjab")) {
        // Interrupt combat scheduling only; never cancel trading/crafting/travel.
        target->setNextAttackDelay(0,std::min(2,seconds));
        return;
    }
    if (c==STRING_HASHCODE("hookanddrag") && !target->hasBuff(STRING_HASHCODE("holdtheline"))) {
        float dx=actor->getPositionX()-target->getPositionX(),dy=actor->getPositionY()-target->getPositionY();
        float d=std::hypot(dx,dy);
        if (d>3 && actor->getParentID()==0 && target->getZone()==actor->getZone()) {
            float length=std::min(2.f,d-3.f);
            move(target,target->getPositionX()+dx/d*length,target->getPositionY()+dy/d*length);
        }
    }
    target->setSnaredState(seconds);
}
}
