
#include "server/zone/objects/region/LuaCityRegion.h"
#include "server/zone/objects/region/CityRegion.h"
#include "server/zone/objects/structure/StructureObject.h"

const char LuaCityRegion::className[] = "LuaCityRegion";

Luna<LuaCityRegion>::RegType LuaCityRegion::Register[] = {
		{ "_setObject", &LuaCityRegion::_setObject },
		{ "_getObject", &LuaCityRegion::_getObject },
		{ "getRegisteredHallForMayor", &LuaCityRegion::getRegisteredHallForMayor },
		{ "isClientRegion", &LuaCityRegion::isClientRegion },
		{ 0, 0 }
};

LuaCityRegion::LuaCityRegion(lua_State *L) {
	realObject = reinterpret_cast<CityRegion*>(lua_touserdata(L, 1));
}

LuaCityRegion::~LuaCityRegion() {
}

int LuaCityRegion::_getObject(lua_State* L) {
	if (realObject == nullptr)
		lua_pushnil(L);
	else
		lua_pushlightuserdata(L, realObject.get());

	return 1;
}

int LuaCityRegion::_setObject(lua_State* L) {
	realObject = reinterpret_cast<CityRegion*>(lua_touserdata(L, -1));

	return 0;
}

int LuaCityRegion::isClientRegion(lua_State* L) {
	bool val = realObject->isClientRegion();

	lua_pushboolean(L, val);

	return 1;
}

int LuaCityRegion::getRegisteredHallForMayor(lua_State* L) {
	const uint64 mayorID = lua_tointeger(L, -1);
	if (realObject == nullptr || !mayorID || !realObject->isRegistered() || !realObject->isMayor(mayorID)) {
		lua_pushnil(L);
		return 1;
	}

	ManagedReference<StructureObject*> hall = realObject->getCityHall();
	if (hall == nullptr)
		lua_pushnil(L);
	else
		lua_pushlightuserdata(L, hall.get());
	return 1;
}
