#pragma once
#include <ctime>
#include "SquadLeaderCommand.h"
#include "VluPikemanCombat.h"
#include "server/zone/managers/faction/BlackSunCombat.h"

class VluPikemanCommand : public SquadLeaderCommand {
    String ability;
    void line(CreatureObject* p) const {
        ManagedReference<Buff*> b=new Buff(p,STRING_HASHCODE("holdtheline"),20,BuffType::SKILL);
        Locker lock(b); b->setSkillModifier("knockdown_defense",40);
        b->setSkillModifier("posture_change_down_defense",40); p->addBuff(b);
    }
public:
    VluPikemanCommand(const String& name,ZoneProcessServer* serv)
        : SquadLeaderCommand(name,serv),ability(name.toLowerCase()) {}
    int doQueueCommand(CreatureObject* p,const uint64& target,const UnicodeString& args) const override {
        String skill=VluPikemanCombat::skill(ability);
        if (!VluPikemanCombat::trained(p) || skill.isEmpty() || !p->hasSkill(skill)) return INVALIDWEAPON;
        auto ghost=p->getPlayerObject();
        if (!ghost || !ghost->isOnline() || ghost->isLoading() || ghost->isAFK() ||
            !p->getZone() || p->isDead() || p->isIncapacitated() || p->isRidingMount() ||
            !checkStateMask(p) || !checkInvalidLocomotions(p)) return INVALIDSTATE;
        if (p->getActiveSession(SessionFacadeType::TRADE) || p->getActiveSession(SessionFacadeType::CRAFTING))
            return GENERALERROR;
        bool stance=ability.endsWith("stance");
        String key=stance ? "stance" : ability;
        std::int64_t ready=0,now=std::time(nullptr);
        if (!BlackSunCombat::number(ghost->getScreenPlayData("VluPikemanCooldown",key),ready) || ready>now) {
            p->sendSystemMessage("That Pikeman technique is still recovering."); return GENERALERROR;
        }
        int recharge=stance ? 3 : ability=="spearhead" ? 180 : ability=="holdtheline" ? 90 :
            ability=="brace" ? 30 : ability=="vaultingadvance" ? 25 :
            ability=="longthrust" ? 6 : ability=="sweepingarc" ? 12 : 25;
        if (VluPikemanCombat::attack(ability.hashCode())) {
            ghost->setScreenPlayData("VluPikemanCooldown",key,String::valueOf(now+recharge));
            return doCombatAction(p,target,args);
        }
        if (p->getHAM(CreatureAttribute::ACTION)<=150 || p->getHAM(CreatureAttribute::MIND)<=100)
            return INSUFFICIENTHAM;
        auto reserve=[&]() {
            ghost->setScreenPlayData("VluPikemanCooldown",key,String::valueOf(now+recharge));
            p->inflictDamage(p,CreatureAttribute::ACTION,150,true);
            p->inflictDamage(p,CreatureAttribute::MIND,100,true);
        };
        if (ability!="vaultingadvance") reserve();
        if (ability=="vaultingadvance") {
            // Optional ground coordinates: /vaultingAdvance x y. Without
            // coordinates advance four metres along the current facing.
            float angle=p->getDirectionAngle(),x=p->getPositionX()+std::sin(angle)*4,
                y=p->getPositionY()+std::cos(angle)*4;
            if (!args.isEmpty()) {
                StringTokenizer tokens(args.toString());
                try {
                    if (!tokens.hasMoreTokens()) return GENERALERROR;
                    x=tokens.getFloatToken();
                    if (!tokens.hasMoreTokens()) return GENERALERROR;
                    y=tokens.getFloatToken();
                    if (tokens.hasMoreTokens()) return GENERALERROR;
                }
                catch (...) { return GENERALERROR; }
            }
            if (!VluPikemanCombat::move(p,x,y,false)) {
                p->sendSystemMessage("No safe ground route: remain upright, unrooted and outdoors.");
                return GENERALERROR;
            }
            reserve();
            if (!VluPikemanCombat::move(p,x,y)) return GENERALERROR;
        } else if (stance) {
            for (const char* n: {"phalanxstance","reaverstance","pursuerstance"})
                p->removeBuff(String(n).hashCode());
            ManagedReference<Buff*> b=new Buff(p,ability.hashCode(),300,BuffType::SKILL);
            Locker lock(b);
            if (ability=="phalanxstance") b->setSpeedMultiplierMod(.85f);
            if (ability=="pursuerstance") b->setSpeedMultiplierMod(1.15f);
            p->addBuff(b);
            p->sendSystemMessage("Pikeman stance active for five minutes. Switching replaces the previous stance.");
        } else if (ability=="holdtheline") {
            line(p);
            // Group targeting preserves established range, LOS, loading and TEF rules.
            auto group=p->getGroup();
            if (group) {
                Locker groupLock(group,p);
                for (int i=0;i<group->getGroupSize();++i) {
                    auto member=group->getGroupMember(i);
                    if (!member || member==p || !member->isPlayerCreature()) continue;
                    Locker memberLock(member,p);
                    auto other=member->getPlayerObject();
                    if (member->getGroup()!=group || !other || !other->isOnline() ||
                        other->isLoading() || other->isAFK() || !p->isInRange(member,16) ||
                        !isValidGroupAbilityTarget(p,member,false) ||
                        !CollisionManager::checkLineOfSight(p,member)) continue;
                    line(member); checkForTef(p,member);
                }
            }
        } else if (ability=="brace" || ability=="spearhead") {
            VluPikemanCombat::mod(p,ability,ability=="brace" ? 8 : 20,
                "knockdown_defense",ability=="brace" ? 25 : 40);
            if (ability=="spearhead") p->removeBuff(STRING_HASHCODE("vluPikeMomentum"));
        } else return GENERALERROR;
        return SUCCESS;
    }
};
