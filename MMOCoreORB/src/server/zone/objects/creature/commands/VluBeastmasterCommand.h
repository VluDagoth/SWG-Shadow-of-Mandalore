#pragma once
#include "SquadLeaderCommand.h"
#include "VluBeastmasterCombat.h"

class VluBeastmasterCommand : public SquadLeaderCommand {
    String ability;
    static void cleanse(CreatureObject* p) {
        for (uint64 state: {CreatureState::IMMOBILIZED,CreatureState::FROZEN,
            CreatureState::DIZZY,CreatureState::STUNNED,CreatureState::BLINDED}) {
            if (!p->hasState(state)) continue;
            p->removeBuff(Long::hashCode(state)); p->clearState(state); break;
        }
    }
public:
    static String canonical(const String& n) {
        if(n=="protectme") return "guardiansbond";
        if(n=="sicem") return "savagepursuit";
        if(n=="rallybeast") return "primalrally";
        return n;
    }
    static String skill(const String& n) {
        if(n!=canonical(n)) return skill(canonical(n));
        if(n=="alphabond" || n=="packtactics" || n=="primalfury") return "outdoors_creaturehandler_master";
        if(n=="breakfree") return "outdoors_creaturehandler_training_04";
        if(n=="emergencyrecall") return "outdoors_creaturehandler_novice";
        if (n=="beastjournal" || n=="coordinatedassault") return "outdoors_creaturehandler_novice";
        if (n=="guardiansbond") return "outdoors_creaturehandler_support_02";
        if (n=="savagepursuit") return "outdoors_creaturehandler_training_02";
        if (n=="breaktheirgrip") return "outdoors_creaturehandler_training_04";
        if (n=="primalrally") return "outdoors_creaturehandler_healing_04";
        if (n=="apexinstinct") return "outdoors_creaturehandler_master";
        return "";
    }
    VluBeastmasterCommand(const String& name,ZoneProcessServer* s)
        : SquadLeaderCommand(name,s),ability(canonical(name.toLowerCase())) {}
    int doQueueCommand(CreatureObject* p,const uint64& target,const UnicodeString& args) const override {
        using namespace VluBeastmasterCombat;
        if (!handler(p) || skill(ability).isEmpty() || !p->hasSkill(skill(ability))) return GENERALERROR;
        if (!p->getZone() || p->isDead() || p->isIncapacitated() || p->isRidingMount() ||
            !checkStateMask(p) || !checkInvalidLocomotions(p)) return INVALIDSTATE;
        if (ability=="beastjournal") {
            if (args.toString()=="supply") return useSupply(p,target) ? SUCCESS : GENERALERROR;
            showJournal(p); return SUCCESS;
        }
        if (p->getActiveSession(SessionFacadeType::TRADE) || p->getActiveSession(SessionFacadeType::CRAFTING))
            return GENERALERROR;
        auto pet=selected(p);
        if (!pet) {
            p->sendSystemMessage("Call your selected creature companion and bring it within sight and 48 metres. Choose a companion in the Beast Journal.");
            return INVALIDTARGET;
        }
        Locker petLock(pet,p);
        if (!active(p,pet)) return INVALIDTARGET;
        if ((ability=="primalrally" || ability=="breakfree") && !pet->isHealableBy(p)) return INVALIDTARGET;
        if(ability=="alphabond" || ability=="packtactics") {
            if(p->isInCombat() || pet->isInCombat() || !p->checkCooldownRecovery("vluBeastDoctrine")) return GENERALERROR;
            auto ghost=p->getPlayerObject();
            for(int i=0;i<ghost->getActivePetsSize();++i)
                if(ghost->getActivePet(i) && ghost->getActivePet(i)->isInCombat()) return GENERALERROR;
            save(p,"doctrine",ability=="alphabond"?VluBeastmasterPolicy::ALPHA:VluBeastmasterPolicy::PACK);
            save(p,"alpha",ability=="alphabond"?pet->getObjectID():0);
            p->updateCooldownTimer("vluBeastDoctrine",60000);
            p->sendSystemMessage(ability=="alphabond" ?
                "Alpha Bond selected. Its bonuses require this companion to be your only called creature, within command range and your normal control budget." :
                "Pack Tactics selected. Its bonuses require two or three called creatures, each control level 35 or less, within your normal control and pet-count limits.");
            return SUCCESS;
        }
        if(ability=="emergencyrecall") {
            if(!p->checkCooldownRecovery("vluBeastRecall") || pet->hasRidingCreature()) return GENERALERROR;
            p->updateCooldownTimer("vluBeastRecall",30000);
            // Normal follow/pathfinding attempts peace without clearing hostile
            // players' combat flags or teleporting through geometry.
            pet->executeObjectControllerAction(STRING_HASHCODE("petfollow"),p->getObjectID(),String::valueOf(p->getObjectID()));
            p->sendSystemMessage("Companion recalled using its normal follow path. Roots, obstacles and hostile attacks can prevent disengagement.");
            return SUCCESS;
        }
        int technique=ability=="coordinatedassault" ? 1 : ability=="guardiansbond" ? 2 :
            ability=="savagepursuit" ? 3 : ability=="breaktheirgrip" ? 4 : ability=="primalrally" ? 5 : 0;
        if (technique) {
            bool learned=false;
            for (int i=1;i<=VluBeastmasterPolicy::commandSlots(bond(p,pet));++i) {
                auto value=VluBeastmasterCombat::technique(p,pet,i);
                if (value==technique) learned=true;
            }
            if (!learned) {
                p->sendSystemMessage("Train this technique in an available bond slot through the Beast Journal.");
                return GENERALERROR;
            }
        }
        if (ability=="guardiansbond" && role(p,pet)!=VluBeastmasterPolicy::GUARDIAN) {
            p->sendSystemMessage("Guardian's Bond requires a Guardian-trained companion."); return GENERALERROR;
        }
        if (ability=="apexinstinct" && (!role(p,pet) || VluBeastmasterPolicy::bondLevel(bond(p,pet))<5)) {
            p->sendSystemMessage("Apex Instinct requires a trained role and bond level five."); return GENERALERROR;
        }
        if (ability=="breaktheirgrip" && !p->isInRange(pet,8)) return TOOFAR;
        auto now=std::time(nullptr),ready=number(p,"cooldown:"+ability);
        if (ready<0 || ready>now) {
            p->sendSystemMessage("That Handler technique is still recovering."); return GENERALERROR;
        }
        int efficiency=training(p,pet,VluBeastmasterPolicy::EFFICIENCY);
        int actionCost=VluBeastmasterPolicy::commandCost(150,efficiency);
        int mindCost=VluBeastmasterPolicy::commandCost(100,efficiency);
        if (p->getHAM(CreatureAttribute::ACTION)<=actionCost || p->getHAM(CreatureAttribute::MIND)<=mindCost)
            return INSUFFICIENTHAM;
        int recharge=ability=="coordinatedassault" ? 20 : ability=="savagepursuit" ? 45 :
            ability=="apexinstinct" ? 180 : 90;
        save(p,"cooldown:"+ability,now+recharge);
        p->inflictDamage(p,CreatureAttribute::ACTION,actionCost,true);
        p->inflictDamage(p,CreatureAttribute::MIND,mindCost,true);
        if (ability=="coordinatedassault")
            VluPikemanCombat::mod(p,ability,15,"private_beast_coordination",1);
        else if (ability=="guardiansbond") {
            save(p,"guardianSpent",0);
            VluPikemanCombat::mod(p,ability,12,"private_beast_guardian",1);
        } else if (ability=="savagepursuit") {
            ManagedReference<Buff*> b=new Buff(pet,ability.hashCode(),8,BuffType::SKILL);
            Locker lock(b); b->setSpeedMultiplierMod(1.5f);
            b->setSkillModifier("private_accuracy_bonus",10+3*training(p,pet,VluBeastmasterPolicy::SPECIALIST));
            pet->addBuff(b);
        } else if(ability=="breakfree") {
            for(uint64 state:{CreatureState::IMMOBILIZED,CreatureState::FROZEN}) {
                if(!pet->hasState(state)) continue;
                pet->removeBuff(Long::hashCode(state));pet->clearState(state);
            }
        } else if(ability=="primalfury") {
            VluPikemanCombat::mod(pet,ability,15,"private_beast_fury",1);
        } else if (ability=="breaktheirgrip") {
            for (uint64 state: {CreatureState::IMMOBILIZED,CreatureState::FROZEN}) {
                if (!p->hasState(state)) continue;
                p->removeBuff(Long::hashCode(state)); p->clearState(state); break;
            }
        } else if (ability=="primalrally") {
            for (int pool: {CreatureAttribute::HEALTH,CreatureAttribute::ACTION,CreatureAttribute::MIND})
                pet->healDamage(p,pool,std::min(30000,VluBeastmasterPolicy::recovery(
                    pet->getMaxHAM(pool)-pet->getHAM(pool),pet->getMaxHAM(pool),
                    pet->hasBuff(STRING_HASHCODE("apexinstinct")))+
                    pet->getMaxHAM(pool)*(VluBeastmasterPolicy::bondLevel(bond(p,pet))-1+
                    2*training(p,pet,VluBeastmasterPolicy::RECOVERY))/100));
            cleanse(pet);
            if (role(p,pet)==VluBeastmasterPolicy::SUPPORT) {
                cleanse(p);
                auto ghost=p->getPlayerObject();
                for (int i=0;i<ghost->getActivePetsSize();++i) {
                    auto other=ghost->getActivePet(i);
                    if (!other || other==pet || !active(p,other,16) || !other->isHealableBy(p)) continue;
                    Locker otherLock(other,p); cleanse(other);
                }
                auto group=p->getGroup();
                if (group) {
                    Locker groupLock(group,p);
                    for (int i=0;i<group->getGroupSize();++i) {
                        auto member=group->getGroupMember(i);
                        if (!member || member==p || !member->isPlayerCreature()) continue;
                        Locker memberLock(member,p);
                        auto other=member->getPlayerObject();
                        if (member->getGroup()!=group || !other || !other->isOnline() || other->isLoading() ||
                            other->isAFK() || !p->isInRange(member,16) ||
                            !isValidGroupAbilityTarget(p,member,false) ||
                            !CollisionManager::checkLineOfSight(p,member) ||
                            !member->checkCooldownRecovery("vluBeastGroupCleanse")) continue;
                        member->updateCooldownTimer("vluBeastGroupCleanse",90000);
                        cleanse(member); checkForTef(p,member);
                    }
                }
            }
        } else if (ability=="apexinstinct")
            VluPikemanCombat::mod(pet,ability,20,"private_accuracy_bonus",20);
        return SUCCESS;
    }
};
