#include "VluBountyPayment.h"
#include "VluSmugglerBounty.h"
#include "server/zone/managers/mission/MissionManager.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/managers/jedi/JediManager.h"
#include "server/zone/managers/statistics/StatisticsManager.h"
#include "server/zone/packets/player/PlayMusicMessage.h"
#include "server/zone/objects/mission/BountyMissionObjective.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/credits/CreditObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/packets/DeltaMessage.h"
#include "engine/db/ObjectDatabaseManager.h"
#include "engine/db/ObjectDatabase.h"
#include <map>
#include <memory>
#include <vector>
#include <limits>
using namespace server::zone::objects::mission;
using namespace server::zone::objects::creature;
using namespace server::zone::objects::player;
using namespace server::zone::managers::object;
using namespace engine::db;

bool VluBountyPayment::cleanup(BountyMissionObjective* objective) {
    if (!objective || !objective->isBountySettled()) return false;
    // Unregister live observers as well as timers. Database deletion alone does
    // not detach observers from the hunter/target. Take the objective's own
    // synchronization lock through abort before taking the player lock, matching
    // the death callback's ordering and avoiding cleanup racing that callback.
    objective->abort();
    auto owner=objective->getPlayerOwner();
    auto mission=objective->getMissionObject().get();
    if (!owner || !mission) return true;
    Locker ownerLock(owner);
    auto server=owner->getZoneServer();
    auto manager=server ? server->getMissionManager() : nullptr;
    if (!manager) return false;
    if (mission->getParent().get()!=owner->getSlottedObject("datapad")) return true;
    manager->removeMission(mission,owner);
    return mission->getParent().get()!=owner->getSlottedObject("datapad");
}

bool VluBountyPayment::settle(BountyMissionObjective* objective, bool liveCapture) {
    if (!objective || !objective->isPersistent() || !objective->isPlayerTarget()) return false;
    ManagedReference<CreatureObject*> owner=objective->getPlayerOwner();
    ManagedReference<MissionObject*> mission=objective->getMissionObject().get();
    if (!owner || !mission || !owner->getZoneServer()) return false;
    auto missions=owner->getZoneServer()->getMissionManager();
    ManagedReference<CreatureObject*> target=owner->getZoneServer()->getObject(mission->getTargetObjectId()).castTo<CreatureObject*>();
    if (!missions || !target || !target->isPlayerCreature() || target==owner) return false;
    Locker ownerLock(owner);
    Locker targetLock(target,owner);
    Locker objectiveLock(objective,owner);
    auto ownerGhost=owner->getPlayerObject(), targetGhost=target->getPlayerObject();
    if (!ownerGhost || !targetGhost || !ownerGhost->isOnline() ||
        ownerGhost->getAccountID()==targetGhost->getAccountID() || objective->isBountySettled() ||
        missions->getBountyHunterMission(owner)!=mission ||
        !missions->hasBountyHunterInPlayerBounty(target->getObjectID(),owner->getObjectID()) ||
        !VluSmugglerBounty::valid(mission,target) || (liveCapture ? target->isDead() : !target->isDead())) return false;
    Locker targetGhostLock(targetGhost,target);
    Locker missionLock(mission,owner);
    const bool smuggler=VluSmugglerBounty::special(mission);
    const int oldReward=mission->getRewardCredits();
    const uint64 funded=target->getScreenPlayState("playerFundedBounty");
    const uint64 revenge=target->getScreenPlayState("deathBounty");
    const uint64 deposit=target->getScreenPlayState("vluSmugglerBountyCredits");
    const float visibility=targetGhost->getVisibility();
    String visibilityTime;targetGhost->getLastVisibilityUpdateTimestamp().toString(visibilityTime);
    const int reward=smuggler ? VluSmugglerBounty::deposit :
        (funded>0 ? targetGhost->calculateBhReward() : oldReward);
    if (reward<=0) return false;

    // Preserve the existing galaxy-wide, full-reward group payout. Each credit
    // object is written in the same transaction as this mission's completion.
    std::map<uint64,ManagedReference<CreatureObject*>> recipients;
    ManagedReference<server::zone::objects::group::GroupObject*> group=owner->getGroup();
    std::unique_ptr<Locker> groupLock(group ? new Locker(group,owner) : nullptr);
    if (group) for (int i=0;i<group->getGroupSize();++i) {
        auto member=group->getGroupMember(i);
        if (member && member->isPlayerCreature()) recipients.emplace(member->getObjectID(),member);
    }
    if (recipients.empty()) recipients.emplace(owner->getObjectID(),owner);
    if (recipients.size()>20) return false;
    std::vector<std::unique_ptr<Locker>> locks;
    std::map<uint64,ManagedReference<server::zone::objects::creature::credits::CreditObject*>> credits;
    std::map<uint64,int> banks;
    for (const auto& row:recipients) {
        if (row.second!=owner && row.second!=target) locks.emplace_back(new Locker(row.second,owner));
        auto credit=row.second->getCreditObject();
        if (!credit || !credit->isPersistent() || credit->getOwnerObjectID()!=row.first) return false;
        locks.emplace_back(new Locker(credit,owner));
        const int bank=credit->getBankCredits();
        if (bank<0 || bank>std::numeric_limits<int>::max()-reward) return false;
        credits.emplace(row.first,credit);banks.emplace(row.first,bank);
    }
    // Live delivery retires all other contracts against this same bounty class.
    // Their persistent settled flags prevent an old death observer or relog from
    // paying after the target has already been delivered alive.
    std::vector<ManagedReference<BountyMissionObjective*>> retired;
    if (liveCapture) {
        const auto hunters=missions->getHuntersHuntingTarget(target->getObjectID());
        if (hunters.size()>32) return false;
        for (int i=0;i<hunters.size();++i) {
            auto hunter=owner->getZoneServer()->getObject(hunters.get(i)).castTo<CreatureObject*>();
            auto otherMission=hunter ? missions->getBountyHunterMission(hunter) : nullptr;
            if (!otherMission || otherMission==mission || otherMission->getTargetObjectId()!=target->getObjectID() ||
                VluSmugglerBounty::special(otherMission)!=smuggler) continue;
            auto other=cast<BountyMissionObjective*>(otherMission->getMissionObjective());
            if (!other || !other->isPersistent()) return false;
            locks.emplace_back(new Locker(other,owner));
            if (!other->isBountySettled()) retired.emplace_back(other);
        }
    }
    auto manager=ObjectManager::instance();Locker managerLock(manager);
    auto databases=ObjectDatabaseManager::instance();
    if (!databases || manager->isObjectUpdateInProgress()) return false;
    auto local=databases->getCurrentTransaction();
    if (!local || local->getCurrentSize()!=0 || local->getUpdateVector()->size()!=0) return false;
    struct Record {
        ManagedReference<ManagedObject*> object;
        ObjectDatabase* table=nullptr;
        bool dirty=false;
        ObjectOutputStream data{4096,4096};
    };
    std::vector<std::unique_ptr<Record>> records;
    auto add=[&](ManagedObject* object) {
        if (!object || !object->isPersistent()) return false;
        for (const auto& row:records) if (row->object==object) return true;
        std::unique_ptr<Record> row(new Record());row->object=object;row->dirty=object->_isUpdated();
        row->table=dynamic_cast<ObjectDatabase*>(databases->getDatabase(uint16(object->_getObjectID()>>48)));
        if (!row->table || !row->table->isObjectDatabase()) return false;
        records.push_back(std::move(row));return true;
    };
    if (!add(objective) || !add(mission) || !add(target) || !add(targetGhost)) return false;
    for (const auto& row:credits) if (!add(row.second)) return false;
    for (const auto& other:retired) if (!add(other)) return false;
    auto rollback=[&] {
        objective->setBountySettled(false);mission->setRewardCredits(oldReward);
        for (const auto& other:retired) other->setBountySettled(false);
        target->setScreenPlayState("playerFundedBounty",funded);
        target->setScreenPlayState("deathBounty",revenge);
        target->setScreenPlayState("vluSmugglerBountyCredits",deposit);
        targetGhost->restoreBountyVisibilitySnapshot(visibility,visibilityTime);
        for (const auto& row:credits) row.second->setBankCredits(banks.at(row.first),false);
        for (const auto& row:records) row->object->_setUpdated(row->dirty);
    };
    try {
        objective->setBountySettled(true);mission->setRewardCredits(reward);
        for (const auto& other:retired) other->setBountySettled(true);
        if (smuggler) target->setScreenPlayState("vluSmugglerBountyCredits",0);
        else {
            target->setScreenPlayState("playerFundedBounty",0);target->setScreenPlayState("deathBounty",0);
            targetGhost->setVisibility(0);
        }
        for (const auto& row:credits) row.second->setBankCredits(banks.at(row.first)+reward,false);
        for (const auto& row:records) row->object->writeObject(&row->data);
    } catch (...) { rollback();return false; }
    auto transaction=databases->startTransaction();
    if (!transaction) {rollback();return false;}
    for (const auto& row:records) {
        const int result=row->table->tryPutData(row->object->_getObjectID(),&row->data,transaction);
        if (result!=0) {
            const int aborted=transaction->abort();rollback();
            if (result==DB_RUNRECOVERY || aborted==DB_RUNRECOVERY) manager->fatal("Vlu bounty payment needs database recovery");
            return false;
        }
    }
    const int committed=databases->commitTransaction(transaction);
    if (committed!=0) {
        rollback();if (committed==DB_RUNRECOVERY) manager->fatal("Vlu bounty commit needs database recovery");return false;
    }
    for (const auto& row:records) {
        ObjectInputStream actual;
        if (row->table->getData(row->object->_getObjectID(),&actual)!=0 || actual.size()!=row->data.size() ||
            memcmp(actual.getBuffer(),row->data.getBuffer(),actual.size())!=0) manager->fatal("Vlu bounty durable readback failed");
        row->object->setLastCRCSave(BaseProtocol::generateCRC(&row->data));row->object->_setUpdated(false);
    }
    managerLock.release();
    for (const auto& row:recipients) {
        auto delta=new DeltaMessage(row.first,'CREO',1);
        delta->startUpdate(0);delta->insertInt(banks.at(row.first)+reward);delta->close();row.second->sendMessage(delta);
        row.second->sendSystemMessage("Bounty settled: "+String::valueOf(reward)+" credits.");
        row.second->sendMessage(new PlayMusicMessage("sound/music_mission_complete.snd"));
    }
    // Cleanup is deliberately after the commit. Its persistent completion flag
    // makes recovery safe if this task or the server stops before removal.
    ManagedReference<BountyMissionObjective*> paid=objective;
    Core::getTaskManager()->executeTask([paid,retired,owner,target,mission,reward,liveCapture] {
        paid->cancelAllTasks();
        auto server=owner->getZoneServer();
        if (server) {
            // Live delivery has already retired precisely the matching bounty
            // class. The death cleanup also fails unrelated contracts and stamps
            // kill/debuff history, so it must not run for a living captive.
            if (!liveCapture) server->getMissionManager()->completePlayerBounty(target->getObjectID(),owner->getObjectID());
            else if (auto ghost=owner->getPlayerObject()) ghost->schedulePvpTefRemovalTask(false,true,false);
            if (server->getPlayerManager()) server->getPlayerManager()->awardExperience(owner,"bountyhunter",reward/50,true,1);
        }
        // Preserve the ordinary mission-completion progression and statistics;
        // neither path awards credits again through awardReward().
        if (server) {
            JediManager::instance()->notifyCustomMissionCompleted(owner,mission->getDifficultyLevel());
            StatisticsManager::instance()->completeMission(mission->getTypeCRC(),reward);
        }
        VluBountyPayment::cleanup(paid);
        for (const auto& other:retired) {
            auto hunter=other->getPlayerOwner();
            if (hunter && hunter->getPlayerObject()) hunter->getPlayerObject()->schedulePvpTefRemovalTask(false,true,false);
            VluBountyPayment::cleanup(other);
        }
    },"VluBountyPaidCleanup");
    return true;
}
