/*
 * LuaBuildingObject.cpp
 *
 *  Created on: 27/05/2011
 *      Author: victor
 */

#include "LuaBuildingObject.h"
#include "server/zone/objects/building/components/DestructibleBuildingDataComponent.h"
#include "server/zone/objects/installation/InstallationObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/FactionStatus.h"
#include "server/zone/ZoneServer.h"
#include "templates/params/creature/CreatureFlag.h"
#include "server/zone/objects/creature/credits/CreditObject.h"
#include <limits>
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/managers/gcw/GCWManager.h"

const char LuaBuildingObject::className[] = "LuaBuildingObject";

Luna<LuaBuildingObject>::RegType LuaBuildingObject::Register[] = {
		{ "_setObject", &LuaBuildingObject::_setObject },
		{ "_getObject", &LuaSceneObject::_getObject },
		{ "getCell", &LuaBuildingObject::getCell },
		{ "getTotalCellNumber", &LuaBuildingObject::getTotalCellNumber },
		{ "getNamedCell", &LuaBuildingObject::getNamedCell },
		{ "getOwnerID", &LuaBuildingObject::getOwnerID },
		{ "useHeadquartersStores", &LuaBuildingObject::useHeadquartersStores },
		{ "getParent", &LuaSceneObject::getParent },
		{ "getObjectID", &LuaSceneObject::getObjectID },
		{ "getPositionX", &LuaSceneObject::getPositionX },
		{ "getPositionY", &LuaSceneObject::getPositionY },
		{ "getPositionZ", &LuaSceneObject::getPositionZ },
		{ "getParentID", &LuaSceneObject::getParentID },
		{ "getServerObjectCRC", &LuaSceneObject::getServerObjectCRC },
		{ "getFaction", &LuaTangibleObject::getFaction },
		{ "grantPermission", &LuaBuildingObject::grantPermission },
		{ "broadcastSpecificCellPermissions", &LuaBuildingObject::broadcastSpecificCellPermissions },
		{ "spawnChildCreature", &LuaBuildingObject::spawnChildCreature },
		{ "spawnChildSceneObject", &LuaBuildingObject::spawnChildSceneObject },
		{ "destroyChildObjects", &LuaBuildingObject::destroyChildObjects },
		{ "initializeStaticGCWBase", &LuaBuildingObject::initializeStaticGCWBase },
		{ "isPrivateStructure", &LuaBuildingObject::isPrivateStructure },
		{ "isAllowedEntry", &LuaBuildingObject::isAllowedEntry },
		{ "getCellName", &LuaBuildingObject::getCellName },
		{ "getLivingMissionDefenderCount", &LuaBuildingObject::getLivingMissionDefenderCount },
		{ 0, 0 }
};

LuaBuildingObject::LuaBuildingObject(lua_State *L) : LuaTangibleObject(L) {
#ifdef DYNAMIC_CAST_LUAOBJECTS
	realObject = dynamic_cast<BuildingObject*>(_getRealSceneObject());

	E3_ASSERT(!_getRealSceneObject() || realObject != nullptr);
#else
	realObject = reinterpret_cast<BuildingObject*>(lua_touserdata(L, 1));
#endif
}

LuaBuildingObject::~LuaBuildingObject(){
}

int LuaBuildingObject::_setObject(lua_State* L) {
	LuaTangibleObject::_setObject(L);

#ifdef DYNAMIC_CAST_LUAOBJECTS
	realObject = dynamic_cast<BuildingObject*>(_getRealSceneObject());

	E3_ASSERT(!_getRealSceneObject() || realObject != nullptr);
#else
	realObject = reinterpret_cast<BuildingObject*>(lua_touserdata(L, -1));
#endif

	return 0;
}

int LuaBuildingObject::getCell(lua_State* L) {
	int number = lua_tonumber(L, -1);

	lua_pushlightuserdata(L, realObject->getCell(number));

	return 1;
}

int LuaBuildingObject::isAllowedEntry(lua_State* L) {
	auto object = static_cast<SceneObject*>(lua_touserdata(L, -1));
	CreatureObject* player = object == nullptr ? nullptr : object->asCreatureObject();
	lua_pushboolean(L, realObject != nullptr && player != nullptr &&
		player->isPlayerCreature() && realObject->isAllowedEntry(player));
	return 1;
}

int LuaBuildingObject::getNamedCell(lua_State* L) {
	String name = lua_tostring(L, -1);

	CellObject* cell = realObject->getCell(name);

	if (cell == nullptr) {
		lua_pushnil(L);
	} else {
		lua_pushlightuserdata(L, cell);
	}

	return 1;
}

int LuaBuildingObject::getTotalCellNumber(lua_State* L) {
	lua_pushinteger(L, realObject->getTotalCellNumber());

	return 1;
}

int LuaBuildingObject::getOwnerID(lua_State* L) {
	lua_pushinteger(L, realObject->getOwnerObjectID());

	return 1;
}

int LuaBuildingObject::grantPermission(lua_State* L) {
	String list = lua_tostring(L, -2);
	uint64 playerid = lua_tointeger(L, -1);

	int i = 0;

	if (list == "ADMIN" || list == "BAN" || list == "ENTRY") {
		realObject->grantPermission(list, playerid);
		i = 1;
	}

	lua_pushnumber(L, i);

	return 1;
}

int LuaBuildingObject::broadcastSpecificCellPermissions(lua_State* L) {
	uint64 cellid = lua_tointeger(L, -1);

	realObject->broadcastCellPermissions(cellid);

	return 0;
}

int LuaBuildingObject::spawnChildCreature(lua_State* L) {
	uint64 parentID = lua_tointeger(L, -1);
	float heading = lua_tonumber(L, -2);
	float y = lua_tonumber(L, -3);
	float z = lua_tonumber(L, -4);
	float x = lua_tonumber(L, -5);
	int respawnTimer = lua_tointeger(L, -6);
	String mobile = lua_tostring(L, -7);

	Locker locker(realObject);

	realObject->spawnChildCreature(mobile, respawnTimer, x, z, y, heading, parentID);

	return 0;
}

int LuaBuildingObject::spawnChildSceneObject(lua_State* L) {
	float dz = lua_tonumber(L, -1);
	float dy = lua_tonumber(L, -2);
	float dx = lua_tonumber(L, -3);
	float dw = lua_tonumber(L, -4);
	uint64 cellID = lua_tointeger(L, -5);
	float y = lua_tonumber(L, -6);
	float z = lua_tonumber(L, -7);
	float x = lua_tonumber(L, -8);
	String script = lua_tostring(L, -9);

	realObject->spawnChildSceneObject(script, x, z, y, cellID, dw, dx, dy, dz);

	return 0;
}

int LuaBuildingObject::destroyChildObjects(lua_State* L) {
	realObject->destroyChildObjects();

	return 0;
}

int LuaBuildingObject::initializeStaticGCWBase(lua_State* L) {
	unsigned int faction = lua_tointeger(L, -1);

	Zone* zone = realObject->getZone();

	if (zone == nullptr)
		return 0;

	GCWManager* gcwMan = zone->getGCWManager();

	if (gcwMan == nullptr)
		return 0;

	gcwMan->unregisterGCWBase(realObject);

	Locker locker(realObject);

	realObject->setFaction(faction);
	gcwMan->initializeNewVulnerability(realObject);
	gcwMan->registerGCWBase(realObject, false);

	return 0;
}

int LuaBuildingObject::isPrivateStructure(lua_State* L) {
	bool ret = realObject->isPrivateStructure();

	lua_pushboolean(L, ret);

	return 1;
}

int LuaBuildingObject::getLivingMissionDefenderCount(lua_State* L) {
	Locker locker(realObject);
	lua_pushinteger(L, realObject->getLivingMissionDefenderCount());
	return 1;
}

int LuaBuildingObject::getCellName(lua_State* L) {
	uint64 cellNum = lua_tointeger(L, -1);

	String text = realObject->getCellName(cellNum);
	lua_pushstring(L, text.toCharArray());
	return 1;
}

int LuaBuildingObject::useHeadquartersStores(lua_State* L) {
	auto player = static_cast<CreatureObject*>(lua_touserdata(L, -3));
	auto crate = static_cast<SceneObject*>(lua_touserdata(L, -2));
	const char* command = lua_tostring(L, -1);
	if (!realObject || !player || !player->isPlayerCreature() || !crate || !command || !realObject->isGCWBase())
		return 0;
	Locker playerLock(player);
	Locker baseLock(realObject, player);
	if (crate->getServerObjectCRC() != STRING_HASHCODE("object/tangible/camp/vlu_headquarters_munitions.iff") ||
			!realObject->getZone() || !realObject->containsChildObject(crate) || crate->getRootParent() != realObject ||
			crate->getParentID() != player->getParentID() || !player->isInRange(crate, 6) ||
			player->isDead() || player->isIncapacitated() || player->isInCombat() ||
			player->getActiveSession(SessionFacadeType::TRADE) || !player->getFaction() ||
			player->getFaction() != realObject->getFaction() || player->getFactionStatus() == FactionStatus::ONLEAVE ||
			((realObject->getPvpStatusBitmask() & CreatureFlag::OVERT) && player->getFactionStatus() != FactionStatus::OVERT))
		return 0;
	auto inventory = player->getSlottedObject("inventory");
	auto ghost = player->getPlayerObject();
	if (!inventory || !ghost || !ghost->isOnline())
		return 0;

	const String action(command);
	const String hqID = String::valueOf(realObject->getObjectID());
	if (action == "contract") {
		if (ghost->getScreenPlayData("FieldFreight", "destination") != hqID)
			ghost->setScreenPlayData("FieldFreight", "sealedPack", "");
		ghost->setScreenPlayData("FieldFreight", "destination", hqID);
		player->sendSystemMessage("Freight manifest issued. Take a crafted Squad Supply Pack to a friendly field base manifest crate or to your faction's Alderaan coordinator on Tatooine for sealing. Return it here for 500 credits. The HQ earns 25 maintenance credits.");
		return 0;
	}
	if (action != "mine" && action != "deliver")
		return 0;
	const String sealedPack = ghost->getScreenPlayData("FieldFreight", "sealedPack");
	ManagedReference<TangibleObject*> item;
	for (int i = 0; i < inventory->getContainerObjectsSize(); ++i) {
		auto candidate = inventory->getContainerObject(i).castTo<TangibleObject*>();
		if (!candidate) continue;
		if ((action == "mine" && candidate->getGameObjectType() == SceneObjectType::MINE) ||
				(action == "deliver" && String::valueOf(candidate->getObjectID()) == sealedPack &&
				candidate->getServerObjectCRC() == STRING_HASHCODE("object/tangible/loot/misc/vlu_squad_supplies.iff") &&
				candidate->getLuaStringData("freightSeal") == hqID + ":" + String::valueOf(player->getObjectID()))) {
			item = candidate;
			break;
		}
	}
	if (!item) {
		player->sendSystemMessage(action == "mine" ? "Bring a mine in your main inventory." : "Bring the supply pack sealed for this headquarters and courier.");
		return 0;
	}
	Locker itemLock(item, player);
	if (item->getParentID() != inventory->getObjectID()) return 0;
	if (action == "deliver") {
		if (item->getLuaStringData("freightSeal") != hqID + ":" + String::valueOf(player->getObjectID()) ||
				ghost->getScreenPlayData("FieldFreight", "destination") != hqID ||
				ghost->getScreenPlayData("FieldFreight", "sealedPack") != String::valueOf(item->getObjectID()))
			return 0;
		if (player->getBankCredits() > CreditObject::CREDITCAP - 500 ||
				realObject->getSurplusMaintenance() > std::numeric_limits<int>::max() - 25) {
			player->sendSystemMessage("The payment would exceed the bank or headquarters account limit. Your freight is still sealed.");
			return 0;
		}
		item->setLuaStringData("freightSeal", "");
		ghost->setScreenPlayData("FieldFreight", "destination", "");
		ghost->setScreenPlayData("FieldFreight", "sealedPack", "");
		item->decreaseUseCount();
		realObject->setSurplusMaintenance(realObject->getSurplusMaintenance() + 25);
		player->addBankCredits(500, true);
		player->sendSystemMessage("Delivery accepted. 500 credits deposited. Your headquarters received 25 maintenance credits.");
		return 0;
	}

	auto data = realObject->getDataObjectComponent();
	auto defenses = data ? dynamic_cast<DestructibleBuildingDataComponent*>(data->get()) : nullptr;
	auto server = realObject->getZoneServer();
	if (!defenses || !server) return 0;
	for (int i = 0; i < defenses->getTotalMinefieldCount(); ++i) {
		auto field = server->getObject(defenses->getMinefieldOID(i)).castTo<InstallationObject*>();
		if (!field || !field->isMinefield() || field->getOwnerObjectID() != realObject->getObjectID()) continue;
		Locker fieldLock(field, player);
		String reason;
		if (item->getParentID() != inventory->getObjectID()) return 0;
		if (field->getContainerObjectsSize() >= field->getContainerVolumeLimit()) continue;
		if (field->getFaction() == player->getFaction() && field->checkContainerPermission(player, ContainerPermissions::MOVEIN) &&
				field->canAddObject(item, -1, reason) == 0 && field->transferObject(item, -1, true)) {
			player->sendSystemMessage("Mine transferred to the headquarters perimeter.");
			return 0;
		}
	}
	player->sendSystemMessage("No friendly minefield at this headquarters has room. Your mine is still in your inventory.");
	return 0;
}
