#pragma once
#include "engine/engine.h"
#include "VluStrongholdPolicy.h"
#include <mutex>
#include <memory>
struct lua_State;
namespace server { namespace zone { namespace objects {
namespace creature { class CreatureObject; }
namespace tangible { class TangibleObject; }
}}}
namespace VluStronghold {
using server::zone::objects::creature::CreatureObject;
using server::zone::objects::tangible::TangibleObject;
// Internal trusted-screenplay binding, never a client command.
int sync(lua_State*);
int presence(lua_State*);
int close(lua_State*);
int canEnroll(lua_State*);
Access interaction(TangibleObject* target, TangibleObject* actor, bool support=false);
bool travelLocked(uint64 playerID);
String generation(CreatureObject* target, CreatureObject* actor);
struct DamageSession;
class DamageLease {
    std::shared_ptr<DamageSession> session;
    bool permitted;
public:
    DamageLease(CreatureObject* target, CreatureObject* actor, const String& origin);
    ~DamageLease();
    DamageLease(const DamageLease&)=delete;
    DamageLease& operator=(const DamageLease&)=delete;
    bool allowed() const { return permitted; }
    bool scoped() const { return session != nullptr; }
};
}
