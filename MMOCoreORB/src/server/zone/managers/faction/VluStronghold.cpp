#include "VluStronghold.h"
#include "engine/lua/Lua.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "templates/params/creature/CreatureFlag.h"
#include <chrono>
#include <map>
#include <set>
#include <sstream>
#include <cmath>
#include <condition_variable>

namespace VluStronghold {
struct DamageSession { unsigned int active=0;std::condition_variable_any drained; };
namespace {
struct Event {
    ZoneServer* server=nullptr;
    std::shared_ptr<DamageSession> damage;
    String generation,zone;
    float x=0,y=0;
    uint64 deadline=0,lease=0;
    bool active=false;
    std::map<uint64,int> roster;
};
std::recursive_mutex gate;
std::map<uint64,Event> events;
std::map<uint64,uint64> travel;
std::map<std::string,uint64> retired;
bool dedicated(TangibleObject* object) {
    auto creature=object ? object->asCreatureObject() : nullptr;
    auto ai=creature ? creature->asAiAgent() : nullptr;
    if(!ai || !ai->getCreatureTemplate())return false;
    const auto& name=ai->getCreatureTemplate()->getTemplateName();
    return name=="vlu_stronghold_guard" || name=="vlu_stronghold_commander";
}
uint64 now() { return std::chrono::duration_cast<std::chrono::milliseconds>(
    std::chrono::steady_clock::now().time_since_epoch()).count(); }
void prune(uint64 time) {
    for (auto i=travel.begin();i!=travel.end();) { if(i->second<=time)i=travel.erase(i);else ++i; }
    for (auto i=retired.begin();i!=retired.end();) { if(i->second<=time)i=retired.erase(i);else ++i; }
    // Expired sessions stay addressable until explicitly closed. A delayed
    // heartbeat must never turn the same generation into a fresh event.
}
CreatureObject* owner(CreatureObject* object) {
    std::set<uint64> visited;
    for (int depth=0;object && depth<8;++depth) {
        if(object->isPlayerCreature())return object;
        if(!object->isPet() || !visited.insert(object->getObjectID()).second)return nullptr;
        object=object->getLinkedCreature().get();
    }
    return nullptr;
}
bool member(CreatureObject* player,int side) {
    auto ghost=player ? player->getPlayerObject() : nullptr;
    return ghost && ghost->getScreenPlayData("VluFactionMembership",side==1 ? "black_sun" : "death_watch")=="1";
}
bool ready(CreatureObject* player) {
    auto ghost=player ? player->getPlayerObject() : nullptr;
    return ghost && ghost->isOnline() && !ghost->isOnLoadScreen() && !player->isDead() &&
        !player->isIncapacitated() && !player->isInvisible() && !player->isInvulnerable() && !player->isRidingMount();
}
bool inside(const Event& e, TangibleObject* object) {
    if(!object || !object->getZoneUnsafe() || object->getParentID()!=0 ||
        object->getZoneUnsafe()->getZoneName()!=e.zone)return false;
    const double dx=object->getWorldPositionX()-e.x,dy=object->getWorldPositionY()-e.y;
    return std::isfinite(dx) && std::isfinite(dy) && dx*dx+dy*dy<=160.*160.;
}
struct Participant { CreatureObject* actual=nullptr;CreatureObject* player=nullptr;int side=0;bool tracked=false;bool valid=false; };
Participant participant(const Event& e,TangibleObject* object,bool supportTarget=false) {
    Participant p;p.actual=object ? object->asCreatureObject() : nullptr;
    if(!p.actual)return p;
    p.player=owner(p.actual);
    const auto found=e.roster.find(p.player ? p.player->getObjectID() : p.actual->getObjectID());
    if(found==e.roster.end())return p;
    p.side=found->second;p.tracked=true;
    if(p.side==3) p.valid=!p.player && !p.actual->isPet() && !p.actual->isDead() &&
        !p.actual->isIncapacitated() && !p.actual->isInvisible() && !p.actual->isInvulnerable() &&
        (p.actual->getPvpStatusBitmask() & CreatureFlag::ATTACKABLE) && inside(e,p.actual);
    else {
        auto ghost=p.player ? p.player->getPlayerObject() : nullptr;
        const bool eligible=ghost && ghost->isOnline() && !ghost->isOnLoadScreen() &&
            !p.player->isInvisible() && !p.player->isInvulnerable() && !p.player->isRidingMount();
        p.valid=eligible && (supportTarget || ready(p.player)) && member(p.player,p.side) && inside(e,p.player) &&
            (supportTarget || (!p.actual->isDead() && !p.actual->isIncapacitated())) &&
            !p.actual->isInvisible() && !p.actual->isInvulnerable() &&
            (p.actual==p.player || (p.actual->getPvpStatusBitmask() & CreatureFlag::ATTACKABLE)) && inside(e,p.actual);
    }
    return p;
}
Access evaluate(const Event& e,TangibleObject* target,TangibleObject* actor,bool support) {
    auto a=participant(e,actor),b=participant(e,target,support);
    const bool sameOwner=a.player && a.player==b.player;
    const uint64 time=now();
    return decide(e.active && e.lease>time && e.deadline>time,
        {a.tracked && inside(e,actor),a.valid,a.side},
        {b.tracked && inside(e,target),b.valid,b.side},sameOwner,support);
}
String origin(TangibleObject* target,TangibleObject* actor) {
    for(const auto& pair:events) {
        const auto& e=pair.second;
        if(e.active && e.lease>now() && e.deadline>now() &&
            evaluate(e,target,actor,false)!=Access::PASS)return e.generation;
    }
    return "";
}
bool parse(const std::string& raw,std::map<uint64,int>& rows) {
    if(raw.size()>2048)return false;
    std::stringstream stream(raw);std::string entry;
    int sides[4]={0,0,0,0};
    while(std::getline(stream,entry,',')) {
        const auto at=entry.find('=');
        if(at==std::string::npos || at==0 || at>20 || entry.size()!=at+2 ||
            entry[0]=='0' || entry.find_first_not_of("0123456789",0)<at)return false;
        if(entry[at+1]<'1' || entry[at+1]>'3')return false;
        uint64 id=0;
        try { id=std::stoull(entry.substr(0,at)); } catch(...) {return false;}
        const int side=entry[at+1]-'0';
        if(!id || !rows.emplace(id,side).second || ++sides[side]>(side==3 ? 16 : 8))return false;
    }
    return raw.empty() || (!rows.empty() && raw.back()!=',');
}
void refresh(ZoneServer* server,const std::map<uint64,int>& roster) {
    // Packet generation calls attackability again. Never hold the registry gate
    // while traversing recipients or acquiring a creature's lock.
    if(!server)return;
    for(const auto& row:roster) {
        auto object=server->getObject(row.first).castTo<CreatureObject*>();
        if(!object)continue;
        // The screenplay controller may itself be locked. Refresh on a task
        // rather than nesting player locks under that unrelated world object.
        Core::getTaskManager()->executeTask([object] {
            Locker lock(object);
            object->broadcastPvpStatusBitmask();
            // Recompute current policy when this executes, never a cached grant.
            auto ghost=object->getPlayerObject();
            if(ghost)for(int index=0;index<ghost->getActivePetsSize();++index) {
                auto pet=ghost->getActivePet(index);
                if(pet)pet->broadcastPvpStatusBitmask();
            }
        },"VluStrongholdRefresh");
    }
}
bool closeSession(uint64 id,const String& generation) {
    std::unique_lock<std::recursive_mutex> lock(gate);
    const auto found=events.find(id);
    if(found==events.end())return true;
    if(found->second.generation!=generation)return false;
    const auto closed=found->second;
    retired[std::string(generation.toCharArray())]=now()+1800000;
    events.erase(found);
    // Disable new grants first, then let already-authorized mutations finish.
    // Waiting releases the registry gate; no actor/ghost lock is acquired here.
    if(closed.damage)closed.damage->drained.wait(lock,[&] { return closed.damage->active==0; });
    lock.unlock();refresh(closed.server,closed.roster);
    return true;
}
}
Access interaction(TangibleObject* target,TangibleObject* actor,bool support) {
    if(!target || !actor)return Access::PASS;
    std::lock_guard<std::recursive_mutex> lock(gate);
    Access result=Access::PASS;
    for(const auto& pair:events) {
        const auto access=evaluate(pair.second,target,actor,support);
        if(access==Access::DENY)return access;
        if(access==Access::ALLOW)result=access;
    }
    if(result==Access::PASS && (dedicated(target) || dedicated(actor)))return Access::DENY;
    return result;
}
bool travelLocked(uint64 id) {
    std::lock_guard<std::recursive_mutex> lock(gate);
    const auto found=travel.find(id);return found!=travel.end() && found->second>now();
}
String generation(CreatureObject* target,CreatureObject* actor) {
    std::lock_guard<std::recursive_mutex> lock(gate);return origin(target,actor);
}
DamageLease::DamageLease(CreatureObject* target,CreatureObject* actor,const String& captured) : permitted(false) {
    std::lock_guard<std::recursive_mutex> lock(gate);
    const auto access=interaction(target,actor);
    const auto current=access==Access::ALLOW ? origin(target,actor) : String("");
    permitted=captured.isEmpty() ? access!=Access::DENY :
        access==Access::ALLOW && current==captured;
    if(permitted && !current.isEmpty())for(const auto& pair:events) {
        if(pair.second.generation!=current)continue;
        session=pair.second.damage;
        if(session)++session->active;else permitted=false;
        break;
    }
}
DamageLease::~DamageLease() {
    if(!session)return;
    std::lock_guard<std::recursive_mutex> lock(gate);
    if(--session->active==0)session->drained.notify_all();
}
int presence(lua_State* state) {
    auto fail=[&] { lua_pushnil(state);return 1; };
    if(lua_gettop(state)!=2 || !lua_islightuserdata(state,1) || lua_type(state,2)!=LUA_TSTRING)return fail();
    auto anchor=static_cast<SceneObject*>(lua_touserdata(state,1));
    if(!anchor || !anchor->getZoneServer())return fail();
    size_t length=0;const char* generation=lua_tolstring(state,2,&length);
    if(length==0 || length>80 || memchr(generation,0,length))return fail();
    Event snapshot;
    {
        std::lock_guard<std::recursive_mutex> lock(gate);
        const auto found=events.find(anchor->getObjectID());
        if(found==events.end() || found->second.generation!=generation ||
            found->second.lease<=now() || found->second.deadline<=now())return fail();
        snapshot=found->second;
    }
    std::string result;
    for(const auto& row:snapshot.roster) {
        if(row.second==3)continue;
        auto player=anchor->getZoneServer()->getObject(row.first).castTo<CreatureObject*>();
        if(!player)continue;
        if(participant(snapshot,player).valid) {
            if(!result.empty())result+=',';
            result+=std::to_string(row.first);
        }
    }
    // A replacement or closed session cannot return an old snapshot as proof.
    std::lock_guard<std::recursive_mutex> lock(gate);
    const auto found=events.find(anchor->getObjectID());
    if(found==events.end() || found->second.generation!=snapshot.generation ||
        found->second.lease<=now() || found->second.deadline<=now())return fail();
    lua_pushlstring(state,result.data(),result.size());return 1;
}
int close(lua_State* state) {
    auto fail=[&] { lua_pushboolean(state,false);return 1; };
    if(lua_gettop(state)!=2 || lua_type(state,1)!=LUA_TSTRING || lua_type(state,2)!=LUA_TSTRING)return fail();
    size_t size=0,length=0;
    const char* raw=lua_tolstring(state,1,&size);const char* gen=lua_tolstring(state,2,&length);
    if(size==0 || size>20 || length==0 || length>80 || memchr(raw,0,size) || memchr(gen,0,length))return fail();
    const std::string identity(raw,size);
    if(identity[0]=='0' || identity.find_first_not_of("0123456789")!=std::string::npos)return fail();
    uint64 id=0;try { id=std::stoull(identity); } catch(...) { return fail(); }
    lua_pushboolean(state,closeSession(id,String(gen)));return 1;
}
int canEnroll(lua_State* state) {
    auto fail=[&] { lua_pushboolean(state,false);return 1; };
    if(lua_gettop(state)!=3 || !lua_islightuserdata(state,1) || !lua_islightuserdata(state,2) ||
        lua_type(state,3)!=LUA_TNUMBER)return fail();
    const double selected=lua_tonumber(state,3);
    if(selected!=1 && selected!=2)return fail();
    auto anchor=static_cast<SceneObject*>(lua_touserdata(state,1));
    auto player=static_cast<CreatureObject*>(lua_touserdata(state,2));
    if(!anchor || !player || !player->isPlayerCreature() || !anchor->getZoneUnsafe() ||
        anchor->getServerObjectCRC()!=STRING_HASHCODE("object/tangible/furniture/all/vlu_underworld_stronghold.iff") ||
        anchor->getParentID()!=0 || !ready(player) || player->isInCombat() || !member(player,int(selected)))return fail();
    Event area;area.zone=anchor->getZoneUnsafe()->getZoneName();
    area.x=anchor->getWorldPositionX();area.y=anchor->getWorldPositionY();
    lua_pushboolean(state,inside(area,player) && !travelLocked(player->getObjectID()));return 1;
}
int sync(lua_State* state) {
    auto fail=[&] { lua_pushboolean(state,false);return 1; };
    if(lua_gettop(state)!=4 || !lua_islightuserdata(state,1) || lua_type(state,2)!=LUA_TSTRING ||
        !lua_isboolean(state,3) || lua_type(state,4)!=LUA_TSTRING)return fail();
    auto anchor=static_cast<SceneObject*>(lua_touserdata(state,1));
    if(!anchor || anchor->getServerObjectCRC()!=STRING_HASHCODE("object/tangible/furniture/all/vlu_underworld_stronghold.iff") ||
        !anchor->getZoneUnsafe() || !anchor->getZoneServer() || anchor->getParentID()!=0 || !anchor->getObjectID())return fail();
    size_t gs=0,rs=0;const char* g=lua_tolstring(state,2,&gs);const char* r=lua_tolstring(state,4,&rs);
    if(gs==0 || gs>80 || rs>2048 || memchr(g,0,gs) || memchr(r,0,rs))return fail();
    const std::string gen(g,gs);
    if(gen.find_first_not_of("0123456789abcdefghijklmnopqrstuvwxyz:-")!=std::string::npos)return fail();
    Event next;next.server=anchor->getZoneServer();next.generation=g;next.zone=anchor->getZoneUnsafe()->getZoneName();
    next.x=anchor->getWorldPositionX();next.y=anchor->getWorldPositionY();next.active=lua_toboolean(state,3);
    if(!std::isfinite(next.x) || !std::isfinite(next.y) || std::abs(next.x)>7900 || std::abs(next.y)>7900 ||
        !parse(std::string(r,rs),next.roster))return fail();
    const uint64 time=now(),id=anchor->getObjectID();
    std::set<uint64> admissions,present;
    for(const auto& row:next.roster) {
        auto player=anchor->getZoneServer()->getObject(row.first).castTo<CreatureObject*>();
        if(row.second==3) {
            if(!player || !dedicated(player) || !inside(next,player))return fail();
            continue;
        }
        if(player && player->isPlayerCreature() && ready(player) && member(player,row.second) && inside(next,player)) {
            present.insert(row.first);
            if(!player->isInCombat())admissions.insert(row.first);
        }
    }
    // No creature locks are acquired under the registry lock. The caller's
    // world controller is serialized; combat reads validate current ownership.
    std::unique_lock<std::recursive_mutex> lock(gate);prune(time);
    const auto old=events.find(id);
    if(next.roster.empty() && !next.active) {
        lock.unlock();lua_pushboolean(state,closeSession(id,next.generation));return 1;
    }
    if(retired.count(gen) || (old==events.end() && (events.size()>=16 || retired.size()>=512)))return fail();
    if(old!=events.end() && (old->second.generation!=next.generation || old->second.zone!=next.zone ||
        old->second.deadline<=time || old->second.x!=next.x || old->second.y!=next.y ||
        (old->second.active && !next.active)))return fail();
    for(const auto& row:next.roster) {
        const bool existing=old!=events.end() && old->second.roster.count(row.first);
        if(existing && old->second.roster.at(row.first)!=row.second)return fail();
        if(row.second==3)continue;
        if(!existing) {
            if(travelLocked(row.first) || !admissions.count(row.first))return fail();
        }
    }
    if(old!=events.end())for(const auto& row:old->second.roster)
        if(row.second!=3 && !next.roster.count(row.first))return fail(); // no side-reset removal
    next.deadline=old==events.end() ? time+1800000 : old->second.deadline;
    next.damage=old==events.end() ? std::make_shared<DamageSession>() : old->second.damage;
    next.lease=time+15000;
    // Leaving the area ends renewal. The existing thirty-second cooldown then
    // expires instead of trapping departed/offline members for the full round.
    for(const auto player:present)travel[player]=time+30000;
    events[id]=next;lock.unlock();refresh(anchor->getZoneServer(),next.roster);
    lua_pushboolean(state,true);return 1;
}
}
