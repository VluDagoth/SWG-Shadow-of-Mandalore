#include "VluBountyCustody.h"
#include "VluSmugglerBounty.h"
#include "server/zone/managers/mission/MissionManager.h"
#include "engine/lua/Lua.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/BountyMissionObjective.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include <mutex>
#include <map>
#include <chrono>
#include <ctime>
#include <cmath>
using namespace server::zone::objects::creature;
using namespace server::zone::objects::mission;
namespace VluBountyCustody {
namespace {
struct Custody {
    ManagedReference<CreatureObject*> hunter,target;
    ManagedReference<MissionObject*> mission;
    ManagedReference<BountyMissionObjective*> objective;
    ManagedReference<TangibleObject*> pickup;
    uint64 token=0,started=0,deadline=0,lease=0,escape=0;
    float x=0,y=0,z=0;
};
std::mutex gate;
std::map<uint64,Custody> captives;
uint64 sequence=0;
uint64 now() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
bool online(CreatureObject* player) {
    auto ghost=player ? player->getPlayerObject() : nullptr;
    return ghost && ghost->isOnline() && !ghost->isOnLoadScreen();
}
bool ready(CreatureObject* player) {
    return online(player) && !player->isDead() && !player->isIncapacitated() && !player->isRidingMount() &&
        !player->isInvisible() && !player->isInvulnerable() && player->getParentID()==0 && player->getZoneUnsafe();
}
bool ownsPickup(const Custody& c) {
    return c.pickup && !c.pickup->isPersistent() && c.pickup->getParentID()==0 &&
        c.pickup->getServerObjectCRC()==STRING_HASHCODE("object/tangible/furniture/all/vlu_adventure_interior_console.iff") &&
        c.pickup->getLuaStringData("vlu_custody_pickup")==String::valueOf(c.hunter->getObjectID());
}
bool pickupValid(const Custody& c) {
    return ownsPickup(c) && c.pickup->getZoneUnsafe()==c.hunter->getZoneUnsafe();
}
bool valid(const Custody& c) {
    auto server=c.hunter->getZoneServer();auto manager=server ? server->getMissionManager() : nullptr;
    return ready(c.hunter) && online(c.target) && !c.target->isDead() && !c.target->isRidingMount() &&
        !c.target->isInvisible() && !c.target->isInvulnerable() &&
        c.target->getParentID()==0 && c.target->getZoneUnsafe()==c.hunter->getZoneUnsafe() &&
        c.hunter->isInRange(c.target,20) && c.objective && !c.objective->isBountySettled() &&
        manager && manager->getBountyHunterMission(c.hunter)==c.mission &&
        manager->hasBountyHunterInPlayerBounty(c.target->getObjectID(),c.hunter->getObjectID()) &&
        VluSmugglerBounty::valid(c.mission,c.target) && pickupValid(c);
}
void release(const Custody& c,const String& reason) {
    {
        std::lock_guard<std::mutex> lock(gate);
        auto i=captives.find(c.target->getObjectID());
        if (i==captives.end() || i->second.token!=c.token) return;
        captives.erase(i);
    }
    // No persistent movement/state bit is ever set. Removing this transient
    // lease immediately restores movement; process restart clears every lease.
    c.target->setScreenPlayState("vluCaptureProtectedUntil",uint64(std::time(nullptr))+300);
    c.target->sendSystemMessage(reason);c.hunter->sendSystemMessage(reason);
    if (ownsPickup(c) && c.pickup->getZoneUnsafe()) c.pickup->destroyObjectFromWorld(true);
}
void pulse(uint64 targetID,uint64 token) {
    Custody c;
    {
        std::lock_guard<std::mutex> lock(gate);
        auto i=captives.find(targetID);if(i==captives.end() || i->second.token!=token)return;
        c=i->second;
    }
    Locker hunterLock(c.hunter);Locker targetLock(c.target,c.hunter);
    const auto time=now();
    if(time>=c.deadline || time>=c.lease || !valid(c)) {release(c,"Bounty custody ended. You are free to move.");return;}
    if(c.escape && time>=c.escape) {release(c,"The captive escaped the bounty restraints.");return;}
    const float x=c.hunter->getWorldPositionX(),y=c.hunter->getWorldPositionY(),z=c.hunter->getWorldPositionZ();
    if(!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || std::abs(z-c.z)>5 || (x-c.x)*(x-c.x)+(y-c.y)*(y-c.y)>144 ||
        !CollisionManager::checkLineOfSight(c.hunter,c.target)) {release(c,"The escort was interrupted; bounty custody ended.");return;}
    if(c.hunter->isInRange(c.pickup,8) && c.target->isInRange(c.pickup,8) && !c.hunter->isInCombat()) {
        if(c.objective->settlePlayerBounty(true)) {release(c,"Live bounty delivered. The contract was settled once, without a death penalty.");return;}
        // Busy persistence leaves the live contract and custody intact for a
        // bounded retry. Never release as delivered before the commit succeeds.
    }
    if((x-c.x)*(x-c.x)+(y-c.y)*(y-c.y)>1) {
        // The destination is the hunter's currently validated position and
        // the line between both actors was checked above. No guessed terrain.
        c.target->teleport(x,z,y,0);
    }
    {
        std::lock_guard<std::mutex> lock(gate);
        auto i=captives.find(targetID);if(i==captives.end() || i->second.token!=token)return;
        i->second.x=x;i->second.y=y;i->second.z=z;i->second.lease=time+3000;
    }
    Core::getTaskManager()->scheduleTask([targetID,token]{pulse(targetID,token);},"VluBountyCustodyPulse",1000);
}
}
bool restrained(uint64 id) {
    std::lock_guard<std::mutex> lock(gate);auto i=captives.find(id);const auto time=now();
    return i!=captives.end() && i->second.deadline>time && i->second.lease>time;
}
bool travelLocked(uint64 id) {
    std::lock_guard<std::mutex> lock(gate);const auto time=now();
    for(const auto& row:captives)if(row.second.deadline>time && row.second.lease>time &&
        (row.first==id || row.second.hunter->getObjectID()==id))return true;
    return false;
}
int action(lua_State* state) {
    auto result=[&](const char* text){lua_pushstring(state,text);return 1;};
    if(lua_gettop(state)!=3 || lua_type(state,1)!=LUA_TSTRING || !lua_islightuserdata(state,2) ||
        (!lua_isnil(state,3) && !lua_islightuserdata(state,3)))return result("invalid");
    auto actor=static_cast<CreatureObject*>(lua_touserdata(state,2));
    if(!actor || !actor->isPlayerCreature())return result("invalid");
    const String command(lua_tostring(state,1));
    if(command=="status") return result(restrained(actor->getObjectID()) ? "captive" : "free");
    if(command=="escape") {
        std::lock_guard<std::mutex> lock(gate);auto i=captives.find(actor->getObjectID());const auto time=now();
        if(i==captives.end() || time>=i->second.lease || time>=i->second.deadline)return result("not_captive");
        if(time<i->second.started+15000)return result("too_soon");
        if(i->second.escape)return result("escaping");
        i->second.escape=time+8000;return result("escaping");
    }
    if(command!="capture" || lua_isnil(state,3))return result("invalid");
    Locker actorLock(actor);
    if(!ready(actor) || travelLocked(actor->getObjectID()))return result("unavailable");
    auto server=actor->getZoneServer();auto manager=server ? server->getMissionManager() : nullptr;
    ManagedReference<MissionObject*> mission=manager ? manager->getBountyHunterMission(actor) : nullptr;
    ManagedReference<CreatureObject*> target=server ? server->getObject(actor->getTargetID()).castTo<CreatureObject*>() : nullptr;
    if(!mission || !target || !target->isPlayerCreature() || mission->getTargetObjectId()!=target->getObjectID() || target==actor)return result("no_mission");
    Locker targetLock(target,actor);
    auto targetGhost=target->getPlayerObject();auto ghost=actor->getPlayerObject();
    if(!targetGhost || !ghost || !online(target) || target->isDead() || !target->isIncapacitated() || target->isInvulnerable() || target->isInvisible() ||
        target->getZoneUnsafe()!=actor->getZoneUnsafe() || target->getParentID()!=0 || target->isRidingMount() ||
        ghost->getAccountID()==targetGhost->getAccountID() || !actor->isInRange(target,8) ||
        !CollisionManager::checkLineOfSight(actor,target) || !target->isAttackableBy(actor,true) ||
        target->getScreenPlayState("vluCaptureProtectedUntil")>uint64(std::time(nullptr)) || travelLocked(target->getObjectID()))return result("ineligible");
    auto objective=cast<BountyMissionObjective*>(mission->getMissionObjective());
    auto pickup=static_cast<SceneObject*>(lua_touserdata(state,3));
    Custody c;c.hunter=actor;c.target=target;c.mission=mission;c.objective=objective;
    c.pickup=pickup ? pickup->asTangibleObject() : nullptr;
    if(!valid(c) || !actor->isInRange(c.pickup,150) || actor->isInRange(c.pickup,30))return result("unavailable");
    c.started=now();c.deadline=c.started+180000;c.lease=c.started+3000;
    c.x=actor->getWorldPositionX();c.y=actor->getWorldPositionY();c.z=actor->getWorldPositionZ();
    {
        std::lock_guard<std::mutex> lock(gate);
        if(captives.size()>=64 || captives.count(target->getObjectID()))return result("busy");
        // Recheck hunter exclusivity under the insertion gate.
        for(const auto& row:captives) if(row.second.hunter==actor || row.first==actor->getObjectID() || row.second.hunter==target)return result("busy");
        c.token=++sequence;captives.emplace(target->getObjectID(),c);
    }
    // Protection survives a restart while custody itself never does.
    target->setScreenPlayState("vluCaptureProtectedUntil",uint64(std::time(nullptr))+480);
    actor->sendSystemMessage("Live bounty captured. Walk to the marked pickup within three minutes; combat, blocked paths and separation can interrupt delivery.");
    target->sendSystemMessage("You have been captured for an active bounty. Custody lasts at most three minutes. After fifteen seconds use Escape bounty restraints in your Activity Journal; escape takes eight seconds. Disconnecting releases custody.");
    Core::getTaskManager()->scheduleTask([id=target->getObjectID(),token=c.token]{pulse(id,token);},"VluBountyCustodyPulse",1000);
    return result("captured");
}
}
