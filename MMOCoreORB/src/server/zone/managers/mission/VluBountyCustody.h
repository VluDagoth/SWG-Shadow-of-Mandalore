#pragma once
#include "engine/engine.h"
struct lua_State;
namespace VluBountyCustody {
int action(lua_State*);
bool restrained(uint64 playerID);
bool travelLocked(uint64 playerID);
}
