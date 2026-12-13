#include "VluBeastmasterCombat.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/managers/director/DirectorManager.h"

namespace VluBeastmasterCombat {
bool useSupply(CreatureObject* p,uint64 id) {
    if (!handler(p) || !p->getZone() || p->isInCombat() || p->isDead() ||
        p->isIncapacitated() || p->isRidingMount() ||
        p->getActiveSession(SessionFacadeType::TRADE) ||
        p->getActiveSession(SessionFacadeType::CRAFTING)) return false;
    auto inventory=p->getSlottedObject("inventory");
    auto object=p->getZoneServer()->getObject(id);
    auto item=object.castTo<TangibleObject*>();
    auto pet=selected(p);
    if (!inventory || !item || !pet) {
        p->sendSystemMessage("Keep the treatment in your main inventory and call your selected creature companion.");
        return false;
    }
    Locker petLock(pet,p);
    Locker itemLock(item,p);
    if (!active(p,pet,16) || pet->isInCombat() ||
        item->getParentID()!=inventory->getObjectID() || item->getUseCount()!=1) return false;
    uint32 crc=item->getServerObjectCRC();
    int kind=(crc==STRING_HASHCODE("object/tangible/loot/misc/vlu_beast_training.iff") ||
        crc==STRING_HASHCODE("object/tangible/loot/misc/vlu_beast_manual.iff")) ? 1 :
        crc==STRING_HASHCODE("object/tangible/loot/misc/vlu_beast_recovery.iff") ? 2 :
        crc==STRING_HASHCODE("object/tangible/loot/misc/vlu_beast_conditioning.iff") ? 3 : 0;
    if (!kind) return false;
    if (kind==1 && (number(p,"bondDay")<0 || number(p,"bondDaily")<0 ||
        number(p,key(pet,"bond"))<0)) {
        p->sendSystemMessage("Your companion's training ledger needs verification. Treatment preserved.");
        return false;
    }
    auto now=std::time(nullptr),ready=number(p,"supplyReady");
    if (ready<0 || ready>now) {
        p->sendSystemMessage("Companion treatments share a five-minute recovery period.");
        return false;
    }
    if (kind==1 && (bond(p,pet)>=2500 ||
        (number(p,"bondDay")==now/86400 && number(p,"bondDaily")>=250))) {
        p->sendSystemMessage("This companion's bond or your daily training limit is already full. Treatment preserved.");
        return false;
    }
    if (kind==2 && pet->getHAM(0)>=pet->getMaxHAM(0) &&
        pet->getHAM(3)>=pet->getMaxHAM(3) && pet->getHAM(6)>=pet->getMaxHAM(6)) {
        p->sendSystemMessage("Your companion does not need HAM recovery. Treatment preserved.");
        return false;
    }
    if (kind==3 && pet->hasBuff(STRING_HASHCODE("vluBeastConditioning"))) {
        p->sendSystemMessage("Conditioning is already active. Treatments never stack.");
        return false;
    }
    // Lock and reserve before consumption/effects. No effect is granted by an
    // unconsumed or replayed item; death, transfer and client menu replay cannot
    // bypass ownership, current selected-pet or skill checks.
    save(p,"supplyReady",now+300);
    item->decreaseUseCount(1,true);
    if (kind==1) award(p,pet,25);
    if (kind==2)
        for (int pool: {CreatureAttribute::HEALTH,CreatureAttribute::ACTION,CreatureAttribute::MIND})
            pet->healDamage(p,pool,std::min(30000,pet->getMaxHAM(pool)/5));
    if (kind==3) VluPikemanCombat::mod(pet,"vluBeastConditioning",600,"private_accuracy_bonus",10);
    p->sendSystemMessage("Companion treatment applied. One dose consumed.");
    return true;
}
namespace {
const char* roles[]={"Untrained","Guardian","Ravager","Stalker","Venomous","Support"};
const char* techniques[]={"Empty","Coordinated Assault","Guardian's Bond","Savage Pursuit",
    "Break Their Grip","Primal Rally"};
const char* trainingNames[]={"Accuracy","Attack speed","Control resistance","Recovery","Role mastery","Command efficiency"};
ManagedReference<PetControlDevice*> device(CreatureObject* p,uint64 id) {
    if (!handler(p) || !p->getZone()) return nullptr;
    auto object=p->getZoneServer()->getObject(id);
    auto d=object.castTo<PetControlDevice*>();
    auto pad=p->getSlottedObject("datapad");
    if (!d || !pad || d->getParentID()!=pad->getObjectID() ||
        d->getPetType()!=PetManager::CREATUREPET) return nullptr;
    auto pet=d->getControlledObject();
    if (!pet || !pet->isCreature()) return nullptr;
    return d;
}
class JournalCallback : public SuiCallback {
    uint64 control;
    int slot;
    std::time_t expires;
    bool used=false;
public:
    JournalCallback(ZoneServer* server,uint64 id,int s)
        : SuiCallback(server),control(id),slot(s),expires(std::time(nullptr)+60) {}
    void run(CreatureObject* p,SuiBox* box,uint32 event,Vector<UnicodeString>* args) override {
        if (used || event!=0 || !box || !box->isListBox() || !args || args->size()!=1 ||
            !handler(p) || std::time(nullptr)>expires) return;
        int index=-1;
        try { index=Integer::valueOf(args->get(0).toString()); } catch (...) { return; }
        auto list=cast<SuiListBox*>(box);
        if (index<0 || index>=list->getMenuSize()) return;
        used=true;
        uint64 action=list->getMenuObjectID(index);
        if (!control) {
            if (!action) {
                auto lua=DirectorManager::instance()->getLuaInstance();
                Reference<LuaFunction*> f=lua->createFunction("VluBeastHunts","showMenu",0);
                *f << p; f->callFunction();
            } else if (action==1) {
                auto lua=DirectorManager::instance()->getLuaInstance();
                Reference<LuaFunction*> f=lua->createFunction("VluBeastContracts","showMenu",0);
                *f << p; f->callFunction();
            } else if (device(p,action)) showJournal(p,action);
            return;
        }
        auto d=device(p,control); if (!d) return;
        Locker deviceLock(d,p);
        auto pet=cast<CreatureObject*>(d->getControlledObject());
        if (!pet) return;
        if (p->isInCombat() || pet->isInCombat()) {
            p->sendSystemMessage("Beast training and role changes require both you and your companion to be out of combat.");
            return;
        }
        if (slot) {
            if (slot<1 || slot>VluBeastmasterPolicy::commandSlots(bond(p,pet)) || action<1 || action>5) return;
            // One technique cannot occupy several slots to multiply its effect.
            if (number(p,key(pet,"techInitialized"))==0) {
                save(p,key(pet,"tech1"),1);
                save(p,key(pet,"techInitialized"),1);
            }
            for (int i=1;i<=3;++i)
                if (number(p,key(pet,"tech"+String::valueOf(i)))==static_cast<std::int64_t>(action))
                    save(p,key(pet,"tech"+String::valueOf(i)),0);
            save(p,key(pet,"tech"+String::valueOf(slot)),action);
        } else if (action>=1 && action<=5) {
            if (!p->checkCooldownRecovery("vluBeastRoleTraining")) return;
            p->updateCooldownTimer("vluBeastRoleTraining",60000);
            save(p,key(pet,"role"),action);
        } else if (action>=101 && action<=103) {
            showJournal(p,control,action-100); return;
        } else if (action>=301 && action<=307) {
            if (!p->checkCooldownRecovery("vluBeastTraining")) return;
            int ranks[6];
            for (int i=0;i<6;++i) ranks[i]=training(p,pet,i+1);
            if (action==307) {
                for (int& rank:ranks) rank=0;
            } else {
                ++ranks[action-301];
                if (!VluBeastmasterPolicy::validTraining(ranks,bond(p,pet))) {
                    p->sendSystemMessage("No training points remain. Improve your bond or reset your training allocation.");
                    return;
                }
            }
            for (int i=0;i<6;++i) save(p,key(pet,"trainingRank"+String::valueOf(i+1)),ranks[i]);
            p->updateCooldownTimer("vluBeastTraining",60000);
        } else if (action==203) {
            save(p,"selected",pet->getObjectID());
        } else if (action==201) {
            auto ready=number(p,"fieldTrainingReady");
            if (!active(p,pet) || p->getParentID()!=0 || ready<0 || ready>std::time(nullptr)) return;
            save(p,"fieldTrainingReady",std::time(nullptr)+600);
            save(p,key(pet,"training"),std::time(nullptr));
            save(p,key(pet,"trainX"),static_cast<int>(p->getPositionX()));
            save(p,key(pet,"trainY"),static_cast<int>(p->getPositionY()));
            save(p,key(pet,"trainZone"),p->getZone()->getZoneName().hashCode());
            p->sendSystemMessage("Field training started: lead this companion 500 metres across this planet, then finish through its journal after at least one minute. Ten-minute deadline.");
        } else if (action==202) {
            auto start=number(p,key(pet,"training")),now=std::time(nullptr);
            if (!active(p,pet) || p->getParentID()!=0 || start<=0 || now-start<60 || now-start>600 ||
                number(p,key(pet,"trainZone"))!=p->getZone()->getZoneName().hashCode()) return;
            double dx=p->getPositionX()-number(p,key(pet,"trainX"));
            double dy=p->getPositionY()-number(p,key(pet,"trainY"));
            if (dx*dx+dy*dy<250000) {
                p->sendSystemMessage("Travel at least 500 metres from the training start with your companion.");
                return;
            }
            save(p,key(pet,"training"),0); award(p,pet,25);
            p->sendSystemMessage("Field training complete. Bond progression awarded, subject to the 250-point daily limit.");
        } else return;
        showJournal(p,control);
    }
};
}
void showJournal(CreatureObject* p,uint64 control,int slot) {
    if (!handler(p)) return;
    ManagedReference<SuiListBox*> box=new SuiListBox(p,0,SuiListBox::HANDLETWOBUTTON);
    box->setPromptTitle("Beast Journal");
    box->setCallback(new JournalCallback(p->getZoneServer(),control,slot));
    if (!control) {
        box->setPromptText("Choose a stored or active creature companion to inspect its real control cost, role, bond and technique slots. Existing names, statistics and learned pet commands are preserved.");
        auto pad=p->getSlottedObject("datapad");
        if (!pad) return;
        for (int i=0;i<pad->getContainerObjectsSize();++i) {
            auto o=pad->getContainerObject(i);
            auto d=o.castTo<PetControlDevice*>();
            if (!d || d->getPetType()!=PetManager::CREATUREPET) continue;
            auto pet=d->getControlledObject();
            if (pet && pet->isCreature()) box->addMenuItem(pet->getDisplayedName(),d->getObjectID());
        }
        box->addMenuItem("Legendary taming hunts",0);
        box->addMenuItem("Companion contracts (Master Creature Handler)",1);
    } else {
        auto d=device(p,control); if (!d) return;
        Locker lock(d,p);
        auto pet=cast<Creature*>(d->getControlledObject());
        if (!pet) return;
        int points=bond(p,pet),level=VluBeastmasterPolicy::bondLevel(points),r=role(p,pet);
        int used=0,count=0;
        auto ghost=p->getPlayerObject();
        for (int i=0;i<ghost->getActivePetsSize();++i) {
            auto called=ghost->getActivePet(i);
            if (!called || !CreaturePetControlPolicy::countsForCreatureHandler(called)) continue;
            ++count;used+=called->getLevel();
        }
        String status=active(p,pet) ? "Active and in command range" : "Stored, out of range or not ready";
        box->setPromptText(pet->getDisplayedName()+"\n"+status+
            "\nAdult control cost: "+String::valueOf(pet->getAdultLevel())+
            " | Your total control capacity: "+String::valueOf(p->getSkillMod("tame_level"))+
            "\nActive creature control currently used: "+String::valueOf(used)+
            " | Active companions: "+String::valueOf(count)+"/"+String::valueOf(p->getSkillMod("keep_creature"))+
            "\nAggressive-creature handling: "+String(p->getSkillMod("tame_aggro")>0 ? "Trained" : "Not trained")+
            "\nEarned title: "+String(title(points))+
            "\nRole: "+String(roles[r])+" | Bond: "+String::valueOf(points)+"/2500 (level "+
            String::valueOf(level)+")\nTechnique slots: "+String::valueOf(VluBeastmasterPolicy::commandSlots(points))+
            ". Shared limit: 250 bond points daily. Field training grants25; qualifying wild combat grants5/minute."+
            "\nGuardians protect; Ravagers deal sustained damage; Stalkers pursue and expose; Venomous pets poison and hinder healing; Support pets aid recovery."+
            "\nChoose training while out of combat. Original species attacks remain unchanged.");
        if (slot) {
            if (slot<1 || slot>VluBeastmasterPolicy::commandSlots(points)) return;
            for (int i=1;i<=5;++i) box->addMenuItem(String("Train slot ")+String::valueOf(slot)+": "+techniques[i],i);
        } else {
            for (int i=1;i<=5;++i) box->addMenuItem(String("Train role: ")+roles[i],i);
            for (int i=1;i<=VluBeastmasterPolicy::commandSlots(points);++i) {
                auto technique=VluBeastmasterCombat::technique(p,pet,i);
                if (technique<0 || technique>5) technique=0;
                box->addMenuItem(String("Technique slot ")+String::valueOf(i)+": "+techniques[technique],100+i);
            }
            box->addMenuItem("Begin field training",201);
            box->addMenuItem("Finish field training",202);
            box->addMenuItem("Use this companion for Handler commands",203);
            int spent=0;
            for (int i=0;i<6;++i) spent+=training(p,pet,i+1);
            for (int i=0;i<6;++i)
                box->addMenuItem(String("Train ")+trainingNames[i]+" (rank "+
                    String::valueOf(training(p,pet,i+1))+", "+
                    String::valueOf(VluBeastmasterPolicy::trainingBudget(points)-spent)+" points free)",301+i);
            box->addMenuItem("Reset training allocation (preserves bond and techniques)",307);
        }
    }
    p->getPlayerObject()->addSuiBox(box); p->sendMessage(box->generateMessage());
}
}
