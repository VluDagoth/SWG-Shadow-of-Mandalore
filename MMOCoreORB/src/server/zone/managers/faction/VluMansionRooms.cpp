#include "VluMansionRooms.h"
#include "engine/lua/Lua.h"

int VluMansionRooms::refresh(lua_State* state) {
    auto fail=[&] { lua_pushboolean(state,false);return 1; };
    if(lua_gettop(state)!=2 || !lua_islightuserdata(state,1) || !lua_islightuserdata(state,2))return fail();
    auto player=static_cast<CreatureObject*>(lua_touserdata(state,1));
    auto building=static_cast<BuildingObject*>(lua_touserdata(state,2));
    if(!player || !player->isPlayerCreature() || !building ||
        building->getServerObjectCRC()!=STRING_HASHCODE("object/building/player/vlu_black_sun_mansion.iff"))return fail();
    auto cell=player->getParent().get();
    if(!cell || !cell->isCellObject() || cell->getParent().get()!=building ||
        player->getZoneUnsafe()!=building->getZoneUnsafe())return fail();
    for(int number:{11,13}) {
        auto room=building->getCell(number);
        if(room)room->sendPermissionsTo(player,true);
    }
    lua_pushboolean(state,true);return 1;
}
