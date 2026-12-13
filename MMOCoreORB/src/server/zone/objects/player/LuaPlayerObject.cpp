/*
 * LuaPlayerObject.cpp
 *
 *  Created on: 13/01/2012
 *      Author: victor
 */

#include "server/zone/objects/player/FactionPointBalance.h"
#include "LuaPlayerObject.h"
#include <cmath>
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/objects/guild/GuildObject.h"
#include "server/zone/objects/creature/VluGcwCampaignPolicy.h"
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <string>
#include "engine/engine.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/crafting/schematicmap/SchematicMap.h"
#include "server/zone/objects/tangible/deed/eventperk/EventPerkDeed.h"
#include "server/zone/objects/tangible/eventperk/Jukebox.h"
#include "server/zone/objects/tangible/eventperk/ShuttleBeacon.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/region/CityRegion.h"
#include "server/zone/objects/player/sessions/SlicingSession.h"
#include "server/zone/objects/player/VluSquadBaseSite.h"
#include "server/zone/objects/player/VluSquadBaseSupport.h"

const char LuaPlayerObject::className[] = "LuaPlayerObject";

namespace {
bool parseOpaqueTrainingNonce(lua_State* L, int index, uint64& nonce) {
	if (lua_type(L, index) != LUA_TSTRING)
		return false;
	const char* value = lua_tostring(L, index);
	if (value == nullptr || *value == '\0')
		return false;
	errno = 0;
	char* end = nullptr;
	const unsigned long long parsed = std::strtoull(value, &end, 10);
	if (errno != 0 || end == value || *end != '\0' || parsed == ULLONG_MAX ||
			std::to_string(parsed) != value)
		return false;
	nonce = static_cast<uint64>(parsed);
	return nonce != 0;
}
}

Luna<LuaPlayerObject>::RegType LuaPlayerObject::Register[] = {
		{ "_setObject", &LuaPlayerObject::_setObject },
		{ "_getObject", &LuaSceneObject::_getObject },
		{ "getFactionStandingText", &LuaPlayerObject::getFactionStandingText },
		{ "getFactionStanding", &LuaPlayerObject::getFactionStanding },
		{ "increaseFactionStanding", &LuaPlayerObject::increaseFactionStanding },
		{ "decreaseFactionStanding", &LuaPlayerObject::decreaseFactionStanding },
		{ "setFactionStanding", &LuaPlayerObject::setFactionStanding },
		{ "addWaypoint", &LuaPlayerObject::addWaypoint },
		{ "removeWaypoint", &LuaPlayerObject::removeWaypoint },
		{ "removeWaypointBySpecialType", &LuaPlayerObject::removeWaypointBySpecialType },
		{ "getWaypointAt", &LuaPlayerObject::getWaypointAt },
		{ "updateWaypoint", &LuaPlayerObject::updateWaypoint },
		{ "addRewardedSchematic", &LuaPlayerObject::addRewardedSchematic },
		{ "removeRewardedSchematic", &LuaPlayerObject::removeRewardedSchematic },
		{ "hasSchematic", &LuaPlayerObject::hasSchematic },
		{ "addPermissionGroup", &LuaPlayerObject::addPermissionGroup },
		{ "removePermissionGroup", &LuaPlayerObject::removePermissionGroup },
		{ "hasPermissionGroup", &LuaPlayerObject::hasPermissionGroup },
		{ "awardBadge", &LuaPlayerObject::awardBadge },
		{ "removeNonProfessionBadges", &LuaPlayerObject::removeNonProfessionBadges },
		{ "hasBadge", &LuaPlayerObject::hasBadge },
		{ "addHologrindProfession", &LuaPlayerObject::addHologrindProfession },
		{ "getHologrindProfessions", &LuaPlayerObject::getHologrindProfessions },
		{ "getForcePower", &LuaPlayerObject::getForcePower },
		{ "getForcePowerMax", &LuaPlayerObject::getForcePowerMax },
		{ "setForcePower", &LuaPlayerObject::setForcePower },
		{ "isJedi", &LuaPlayerObject::isJedi },
		{ "isJediLight", &LuaPlayerObject::isJediLight },
		{ "isJediDark", &LuaPlayerObject::isJediDark },
		{ "setJediState", &LuaPlayerObject::setJediState },
		{ "getJediState", &LuaPlayerObject::getJediState },
		{ "isOnline", &LuaPlayerObject::isOnline },
		{ "setActiveQuestsBit", &LuaPlayerObject::setActiveQuestsBit },
		{ "clearActiveQuestsBit", &LuaPlayerObject::clearActiveQuestsBit },
		{ "hasActiveQuestBitSet", &LuaPlayerObject::hasActiveQuestBitSet },
		{ "hasCompletedQuestsBitSet", &LuaPlayerObject::hasCompletedQuestsBitSet },
		{ "setCompletedQuestsBit", &LuaPlayerObject::setCompletedQuestsBit },
		{ "clearCompletedQuestsBit", &LuaPlayerObject::clearCompletedQuestsBit },
		{ "hasAbility", &LuaPlayerObject::hasAbility},
		{ "addAbility", &LuaPlayerObject::addAbility},
		{ "getExperience", &LuaPlayerObject::getExperience },
		{ "commitVluGcwPurchaseState", &LuaPlayerObject::commitVluGcwPurchaseState },
		{ "getVluRequisitionBalance", &LuaPlayerObject::getVluRequisitionBalance },
		{ "deliverVluGcwPurchaseItem", &LuaPlayerObject::deliverVluGcwPurchaseItem },
		{ "commitVluAdventureState", &LuaPlayerObject::commitVluAdventureState },
		{ "deliverVluAdventureItem", &LuaPlayerObject::deliverVluAdventureItem },
		{ "redeemVluFactionVoucher", &LuaPlayerObject::redeemVluFactionVoucher },
		{ "openVluLootCrate", &LuaPlayerObject::openVluLootCrate },
		{ "applyVluGcwPurchaseUpgrade", &LuaPlayerObject::applyVluGcwPurchaseUpgrade },
		{ "commitVluSquadBase", &LuaPlayerObject::commitVluSquadBase },
		{ "canPlaceVluSquadBase", &LuaPlayerObject::canPlaceVluSquadBase },
		{ "useVluSquadBaseSupport", &LuaPlayerObject::useVluSquadBaseSupport },
		{ "getVluGcwProgress", &LuaPlayerObject::getVluGcwProgress },
		{ "contributeVluGcwGuild", &LuaPlayerObject::contributeVluGcwGuild },
		{ "addEventPerk", &LuaPlayerObject::addEventPerk},
		{ "getEventPerkCount", &LuaPlayerObject::getEventPerkCount},
		{ "hasEventPerk", &LuaPlayerObject::hasEventPerk},
		{ "getCharacterAgeInDays", &LuaPlayerObject::getCharacterAgeInDays},
		{ "hasGodMode", &LuaPlayerObject::hasGodMode},
		{ "isPrivileged", &LuaPlayerObject::isPrivileged},
		{ "closeSuiWindowType", &LuaPlayerObject::closeSuiWindowType},
		{ "getExperienceList", &LuaPlayerObject::getExperienceList},
		{ "getExperienceCap", &LuaPlayerObject::getExperienceCap},
		{ "activateQuest", &LuaPlayerObject::activateQuest },
		{ "canActivateQuest", &LuaPlayerObject::canActivateQuest },
		{ "getSuiBox", &LuaPlayerObject::getSuiBox },
		{ "addSuiBox", &LuaPlayerObject::addSuiBox },
		{ "removeSuiBox", &LuaPlayerObject::removeSuiBox },
		{ "isJediTrainer", &LuaPlayerObject::isJediTrainer },
		{ "canDiscussEarnedFrsTraining", &LuaPlayerObject::canDiscussEarnedFrsTraining },
		{ "getEarnedFrsTrainingQuote", &LuaPlayerObject::getEarnedFrsTrainingQuote },
		{ "commitEarnedFrsTraining", &LuaPlayerObject::commitEarnedFrsTraining },
		{ "getVisibility", &LuaPlayerObject::getVisibility },
		{ "setFrsCouncil", &LuaPlayerObject::setFrsCouncil },
		{ "setFrsRank", &LuaPlayerObject::setFrsRank },
		{ "getFrsRank", &LuaPlayerObject::getFrsRank },
		{ "getFrsCouncil", &LuaPlayerObject::getFrsCouncil },
		{ "startSlicingSession", &LuaPlayerObject::startSlicingSession },
		{ "setVisibility", &LuaPlayerObject::setVisibility },
		{ "getPlayedTimeString", &LuaPlayerObject::getPlayedTimeString },
		{ 0, 0 }
};


LuaPlayerObject::LuaPlayerObject(lua_State *L) : LuaIntangibleObject(L) {
#ifdef DYNAMIC_CAST_LUAOBJECTS
	realObject = dynamic_cast<PlayerObject*>(_getRealSceneObject());

	E3_ASSERT(!_getRealSceneObject() || realObject != nullptr);
#else
	realObject = reinterpret_cast<PlayerObject*>(lua_touserdata(L, 1));
#endif
}

LuaPlayerObject::~LuaPlayerObject() {
}

int LuaPlayerObject::_setObject(lua_State* L) {
	LuaIntangibleObject::_setObject(L);

#ifdef DYNAMIC_CAST_LUAOBJECTS
	realObject = dynamic_cast<PlayerObject*>(_getRealSceneObject());

	E3_ASSERT(!_getRealSceneObject() || realObject != nullptr);
#else
	realObject = (PlayerObject*)lua_touserdata(L, -1);
#endif

	return 0;
}

int LuaPlayerObject::getFactionStanding(lua_State* L) {
	//String faction = lua_tostring(L, -1);

	const char* str = lua_tostring(L, -1);

	String faction(str);

	double standing = FactionPointBalance::number(realObject, faction);

	lua_pushnumber(L, standing);

	return 1;
}

int LuaPlayerObject::getFactionStandingText(lua_State* L) {
	auto text = FactionPointBalance::text(realObject, luaL_checkstring(L, -1));
	lua_pushstring(L, text.toCharArray());
	return 1;
}

int LuaPlayerObject::increaseFactionStanding(lua_State* L) {
	float val = lua_tonumber(L, -1);
	const char* str = lua_tostring(L, -2);

	realObject->increaseFactionStanding(str, val);

	return 0;
}

int LuaPlayerObject::decreaseFactionStanding(lua_State* L) {
	float val = lua_tonumber(L, -1);
	const char* str = lua_tostring(L, -2);

	realObject->decreaseFactionStanding(str, val);

	return 0;
}

int LuaPlayerObject::setFactionStanding(lua_State* L) {
	float val = lua_tonumber(L, -1);
	const char* str = lua_tostring(L, -2);

	realObject->setFactionStanding(str, val);

	return 0;
}

//addWaypoint(planet, name, desc, x, y, color, active, notifyClient, specialTypeID, persistence = 1)
int LuaPlayerObject::addWaypoint(lua_State* L) {
	int numberOfArguments = lua_gettop(L) - 1;

	String planet, customName, desc;
	float x, y;
	int color, persistence = 1, specialTypeID;
	bool active, notifyClient;

	if (numberOfArguments == 9) {
		planet = lua_tostring(L, -9);
		customName = lua_tostring(L, -8);
		desc = lua_tostring(L, -7);
		x = lua_tonumber(L, -6);
		y = lua_tonumber(L, -5);
		color = lua_tointeger(L, -4);
		active = lua_toboolean(L, -3);
		notifyClient = lua_toboolean(L, -2);
		specialTypeID = lua_tointeger(L, -1);
	} else {
		planet = lua_tostring(L, -10);
		customName = lua_tostring(L, -9);
		desc = lua_tostring(L, -8);
		x = lua_tonumber(L, -7);
		y = lua_tonumber(L, -6);
		color = lua_tointeger(L, -5);
		active = lua_toboolean(L, -4);
		notifyClient = lua_toboolean(L, -3);
		specialTypeID = lua_tointeger(L, -2);
		persistence = lua_tonumber(L, -1);
	}

	ManagedReference<WaypointObject*> waypoint = realObject->getZoneServer()->createObject(0xc456e788, persistence).castTo<WaypointObject*>();

	Locker locker(waypoint);

	waypoint->setPlanetCRC(planet.hashCode());
	waypoint->setPosition(x, 0, y);
	waypoint->setSpecialTypeID(specialTypeID);
	waypoint->setCustomObjectName(customName, false);
	waypoint->setColor(color);
	waypoint->setActive(active);

	if (!desc.isEmpty())
		waypoint->setDetailedDescription(desc);

	realObject->addWaypoint(waypoint, false, notifyClient);

	lua_pushinteger(L, waypoint->getObjectID());

	return 1;
}

int LuaPlayerObject::removeWaypoint(lua_State* L) {
	unsigned long long int waypointID = lua_tointeger(L, -2);
	bool notifyClient = lua_toboolean(L, -1);

	realObject->removeWaypoint(waypointID, notifyClient);

	return 0;
}

int LuaPlayerObject::removeWaypointBySpecialType(lua_State* L) {
	int specialTypeID = lua_tointeger(L, -1);

	realObject->removeWaypointBySpecialType(specialTypeID);

	return 0;
}

int LuaPlayerObject::getWaypointAt(lua_State* L) {
	float x = lua_tonumber(L, -3);
	float y = lua_tonumber(L, -2);
	String planet = lua_tostring(L, -1);

	WaypointObject* waypoint = realObject->getWaypointAt(x, y, planet);

	if (waypoint != nullptr)
		lua_pushlightuserdata(L, waypoint);
	else
		lua_pushnil(L);

	return 1;
}

int LuaPlayerObject::updateWaypoint(lua_State* L) {
	unsigned long long int waypointID = lua_tointeger(L, -1);

	realObject->updateWaypoint(waypointID);

	return 0;
}

int LuaPlayerObject::addRewardedSchematic(lua_State* L){
	String templateString = lua_tostring(L, -4);
	short type = lua_tointeger(L, -3);
	int quantity = lua_tointeger(L, -2);
	bool notifyClient = lua_toboolean(L, -1);

	DraftSchematic* schematic = SchematicMap::instance()->get(templateString.hashCode());

	if (schematic == nullptr) {
		lua_pushboolean(L, false);
		return 1;
	}

	bool result = realObject->addRewardedSchematic(schematic, type, quantity, notifyClient);

	lua_pushboolean(L, result);

	return 1;
}

int LuaPlayerObject::hasSchematic(lua_State* L) {
	String templateString = lua_tostring(L, -1);
	DraftSchematic* schematic = SchematicMap::instance()->get(templateString.hashCode());

	if (schematic == nullptr) {
		lua_pushboolean(L, false);
		return 1;
	}

	lua_pushboolean(L, realObject->hasSchematic(schematic));

	return 1;
}

int LuaPlayerObject::removeRewardedSchematic(lua_State* L){
	String templateString = lua_tostring(L, -2);
	bool notifyClient = lua_toboolean(L, -1);

	DraftSchematic* schematic = SchematicMap::instance()->get(templateString.hashCode());

	if (schematic != nullptr)
		realObject->removeRewardedSchematic(schematic, notifyClient);

	return 0;
}

int LuaPlayerObject::addPermissionGroup(lua_State* L){
	String permissionGroup = lua_tostring(L, -2);
	bool updateBuildings = lua_toboolean(L, -1);

	realObject->addPermissionGroup(permissionGroup, updateBuildings);

	return 0;
}

int LuaPlayerObject::removePermissionGroup(lua_State* L){
	String permissionGroup = lua_tostring(L, -2);
	bool updateBuildings = lua_toboolean(L, -1);

	realObject->removePermissionGroup(permissionGroup, updateBuildings);

	return 0;
}

int LuaPlayerObject::hasPermissionGroup(lua_State* L){
	String permissionGroup = lua_tostring(L, -1);

	lua_pushboolean(L, realObject->hasPermissionGroup(permissionGroup));

	return 1;
}

int LuaPlayerObject::awardBadge(lua_State* L){
	int badgeId = lua_tointeger(L, -1);

	realObject->awardBadge(badgeId);

	return 0;
}

int LuaPlayerObject::removeNonProfessionBadges(lua_State* L){
	lua_pushinteger(L, realObject->removeNonProfessionBadges());

	return 1;
}

int LuaPlayerObject::hasBadge(lua_State* L){
	int badgeId = lua_tointeger(L, -1);

	lua_pushboolean(L, realObject->hasBadge(badgeId));

	return 1;
}

int LuaPlayerObject::addHologrindProfession(lua_State* L){
	byte profession = lua_tointeger(L, -1);

	realObject->addHologrindProfession(profession);

	return 0;
}

int LuaPlayerObject::getHologrindProfessions(lua_State* L) {
	const Vector<byte>* professions = realObject->getHologrindProfessions();

	lua_newtable(L);

	for (int i = 0; i < professions->size(); i++) {
		lua_pushnumber(L, professions->get(i));

		lua_rawseti(L, -2, i + 1);
	}

	return 1;
}

int LuaPlayerObject::getForcePower(lua_State* L) {
	lua_pushinteger(L, realObject->getForcePower());

	return 1;
}

int LuaPlayerObject::getForcePowerMax(lua_State* L) {
	lua_pushinteger(L, realObject->getForcePowerMax());

	return 1;
}

int LuaPlayerObject::setForcePower(lua_State* L) {
	int forcePower = lua_tointeger(L, -1);

	realObject->setForcePower(forcePower, true);

	return 0;
}

int LuaPlayerObject::isJedi(lua_State* L) {
	lua_pushboolean(L, realObject->isJedi());

	return 1;
}

int LuaPlayerObject::isJediLight(lua_State* L) {
	lua_pushboolean(L, realObject->isJediLight());

	return 1;
}

int LuaPlayerObject::isJediDark(lua_State* L) {
	lua_pushboolean(L, realObject->isJediDark());

	return 1;
}

int LuaPlayerObject::setJediState(lua_State* L) {
	int jediState = lua_tointeger(L, -1);

	realObject->setJediState(jediState);

	return 0;
}

int LuaPlayerObject::getJediState(lua_State* L) {
	lua_pushinteger(L, realObject->getJediState());

	return 1;
}

int LuaPlayerObject::isOnline(lua_State* L) {
	lua_pushboolean(L, realObject->isOnline());

	return 1;
}

int LuaPlayerObject::setActiveQuestsBit(lua_State* L) {
	int quest = lua_tointeger(L, -2);
	byte value = lua_tointeger(L, -1);

	realObject->setActiveQuestsBit(quest, value, true);

	return 0;
}

int LuaPlayerObject::clearActiveQuestsBit(lua_State* L) {
	int quest = lua_tointeger(L, -1);

	realObject->clearActiveQuestsBit(quest, true);

	return 0;
}

int LuaPlayerObject::hasActiveQuestBitSet(lua_State* L) {
	int quest = lua_tointeger(L, -1);

	lua_pushboolean(L, realObject->hasActiveQuestBitSet(quest));

	return 1;
}

int LuaPlayerObject::hasCompletedQuestsBitSet(lua_State* L) {
	int quest = lua_tointeger(L, -1);

	lua_pushboolean(L, realObject->hasCompletedQuestsBitSet(quest));

	return 1;
}

int LuaPlayerObject::setCompletedQuestsBit(lua_State* L) {
	int quest = lua_tointeger(L, -2);
	byte value = lua_tointeger(L, -1);

	realObject->setCompletedQuestsBit(quest, value, true);

	return 0;
}

int LuaPlayerObject::clearCompletedQuestsBit(lua_State* L) {
	int quest = lua_tointeger(L, -1);

	realObject->clearCompletedQuestsBit(quest, true);

	return 0;
}

int LuaPlayerObject::activateQuest(lua_State* L) {
	int quest = lua_tointeger(L, -1);

	realObject->activateQuest(quest);

	return 0;
}

int LuaPlayerObject::canActivateQuest(lua_State* L) {
	int quest = lua_tointeger(L, -1);

	lua_pushboolean(L, realObject->canActivateQuest(quest));

	return 1;
}


int LuaPlayerObject::hasAbility(lua_State* L) {
	String value = lua_tostring(L, -1);

	bool check = realObject->hasAbility(value);

	lua_pushboolean(L, check);

	return 1;

}

int LuaPlayerObject::addAbility(lua_State* L) {
	String value = lua_tostring(L, -1);

	SkillManager* skillManager = SkillManager::instance();

	if (!realObject->hasAbility(value))
		skillManager->addAbility(realObject, value);

	return 1;

}

int LuaPlayerObject::redeemVluFactionVoucher(lua_State* L) {
	if (lua_gettop(L) != 2 || !lua_istable(L, 1) || !lua_islightuserdata(L, 2)) {
		lua_pushinteger(L, 0); return 1;
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	auto voucher = static_cast<SceneObject*>(lua_touserdata(L, 2));
	lua_pushinteger(L, ObjectManager::instance()->redeemVluFactionVoucher(player, voucher));
	return 1;
}

int LuaPlayerObject::openVluLootCrate(lua_State* L) {
	if (lua_gettop(L) != 2 || !lua_istable(L, 1) || !lua_islightuserdata(L, 2)) {
		lua_pushinteger(L, 0); return 1;
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	lua_pushinteger(L, ObjectManager::instance()->openVluLootCrate(player,
		static_cast<SceneObject*>(lua_touserdata(L, 2))));
	return 1;
}

int LuaPlayerObject::deliverVluGcwPurchaseItem(lua_State* L) {
	// Luna retains the colon-call receiver at index 1. Validate and remove it
	// before applying the strict, argument-only transaction boundary below.
	if (lua_gettop(L) != 4 || !lua_istable(L, 1)) { lua_pushnil(L); return 1; }
	lua_remove(L, 1);
	if (lua_gettop(L) != 3) { lua_pushnil(L); return 1; }
	for (int i = 1; i <= 3; ++i) {
		if (lua_type(L, i) != LUA_TSTRING) { lua_pushnil(L); return 1; }
		size_t size = 0; const char* value = lua_tolstring(L, i, &size);
		if (size == 0 || size > 16384 || memchr(value, 0, size) != nullptr) { lua_pushnil(L); return 1; }
	}
	ManagedReference<CreatureObject*> player = realObject->getParentRecursively(
			SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	const uint64 id = ObjectManager::instance()->deliverVluGcwPurchaseItem(player,
			String(lua_tostring(L, 1)), String(lua_tostring(L, 2)), String(lua_tostring(L, 3)));
	if (id == 0) lua_pushnil(L);
	else {
		const std::string encoded = std::to_string(id);
		lua_pushlstring(L, encoded.data(), encoded.size());
	}
	return 1;
}

int LuaPlayerObject::commitVluAdventureState(lua_State* L) {
	if (lua_gettop(L) != 3 || !lua_istable(L, 1)) { lua_pushboolean(L, false); return 1; }
	for (int i = 2; i <= 3; ++i) {
		if (lua_type(L, i) != LUA_TSTRING) { lua_pushboolean(L, false); return 1; }
		size_t size = 0; const char* value = lua_tolstring(L, i, &size);
		if ((i == 3 && size == 0) || size > 16384 || memchr(value, 0, size) != nullptr) {
			lua_pushboolean(L, false); return 1;
		}
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	lua_pushboolean(L, ObjectManager::instance()->commitVluAdventureState(player,
		String(lua_tostring(L, 2)), String(lua_tostring(L, 3))));
	return 1;
}

int LuaPlayerObject::deliverVluAdventureItem(lua_State* L) {
	if (lua_gettop(L) != 4 || !lua_istable(L, 1)) { lua_pushnil(L); return 1; }
	for (int i = 2; i <= 4; ++i) {
		if (lua_type(L, i) != LUA_TSTRING) { lua_pushnil(L); return 1; }
		size_t size = 0; const char* value = lua_tolstring(L, i, &size);
		if (size == 0 || size > (i == 2 ? 256 : 16384) || memchr(value, 0, size) != nullptr) {
			lua_pushnil(L); return 1;
		}
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	const uint64 id = ObjectManager::instance()->deliverVluAdventureItem(player,
		String(lua_tostring(L, 2)), String(lua_tostring(L, 3)), String(lua_tostring(L, 4)));
	if (id == 0) lua_pushnil(L);
	else {
		const std::string encoded = std::to_string(id);
		lua_pushlstring(L, encoded.data(), encoded.size());
	}
	return 1;
}

int LuaPlayerObject::getVluGcwProgress(lua_State* L) {
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	if (player == nullptr || (!player->isImperial() && !player->isRebel())) { lua_pushnil(L); return 1; }
	Locker playerLocker(player);
	Locker ghostLocker(realObject, player);
	const bool imperial = player->isImperial();
	const String faction = imperial ? "imperial" : "rebel";
	const String text = realObject->getScreenPlayData("VluGcwCampaign", faction);
	VluGcwCampaignPolicy::State state;
	if (!text.isEmpty() && !VluGcwCampaignPolicy::decode(text.toCharArray(), state)) { lua_pushnil(L); return 1; }
	lua_newtable(L);
	auto number = [&](const char* key, int value) { lua_pushinteger(L, value); lua_setfield(L, -2, key); };
	number("campaignPoints", state.points);
	number("campaignRank", VluGcwCampaignPolicy::rank(state.points));
	number("guildPoints", 0); number("guildRank", 0);
	ManagedReference<GuildObject*> guild = player->getGuildObject().get();
	if (guild != nullptr) {
		Locker guildLocker(guild, player);
		if (player->getGuildObject().get() == guild && guild->hasMember(player->getObjectID())) {
			const int points = guild->getVluGcwProjectPoints(imperial);
			number("guildPoints", points); number("guildRank", VluGcwCampaignPolicy::guildRank(points));
			const std::string id = std::to_string(guild->getObjectID());
			lua_pushlstring(L, id.data(), id.size()); lua_setfield(L, -2, "guildID");
		}
	}
	return 1;
}

int LuaPlayerObject::contributeVluGcwGuild(lua_State* L) {
	if (lua_gettop(L) != 6 || !lua_istable(L, 1)) { lua_pushboolean(L, false); return 1; }
	lua_remove(L, 1);
	uint64 guildID = 0;
	if (lua_gettop(L) != 5 || !parseOpaqueTrainingNonce(L, 1, guildID) || lua_type(L, 2) != LUA_TNUMBER ||
		(lua_tonumber(L, 2) != 10000 && lua_tonumber(L, 2) != 100000)) { lua_pushboolean(L, false); return 1; }
	for (int i : {3, 4, 5}) {
		if (lua_type(L, i) != LUA_TSTRING) { lua_pushboolean(L, false); return 1; }
		size_t size = 0; const char* value = lua_tolstring(L, i, &size);
		if (size == 0 || size > 16384 || memchr(value, 0, size) != nullptr) { lua_pushboolean(L, false); return 1; }
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	lua_pushboolean(L, ObjectManager::instance()->contributeVluGcwGuild(player, guildID, lua_tointeger(L, 2),
		String(lua_tostring(L, 3)), String(lua_tostring(L, 4)), String(lua_tostring(L, 5))));
	return 1;
}

int LuaPlayerObject::canPlaceVluSquadBase(lua_State* L) {
	if (lua_gettop(L) != 1 || !lua_istable(L, 1)) { lua_pushboolean(L, false); return 1; }
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	if (player == nullptr) { lua_pushboolean(L, false); return 1; }
	Locker playerLocker(player);
	lua_pushboolean(L, VluSquadBaseSite::valid(player));
	return 1;
}

int LuaPlayerObject::useVluSquadBaseSupport(lua_State* L) {
	if (lua_gettop(L) != 3 || !lua_istable(L, 1) || lua_type(L, 2) != LUA_TLIGHTUSERDATA || lua_type(L, 3) != LUA_TSTRING) {
		lua_pushboolean(L, false); return 1;
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	auto object = static_cast<SceneObject*>(lua_touserdata(L, 2));
	lua_pushboolean(L, object != nullptr && object->isTangibleObject() &&
		VluSquadBaseSupport::apply(player, object->asTangibleObject(), String(lua_tostring(L, 3))));
	return 1;
}

int LuaPlayerObject::commitVluSquadBase(lua_State* L) {
	if (lua_gettop(L) != 2 || !lua_istable(L, 1) || lua_type(L, 2) != LUA_TLIGHTUSERDATA) {
		lua_pushboolean(L, false); return 1;
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	auto kit = static_cast<SceneObject*>(lua_touserdata(L, 2));
	lua_pushboolean(L, ObjectManager::instance()->commitVluSquadBase(player, kit));
	return 1;
}

int LuaPlayerObject::applyVluGcwPurchaseUpgrade(lua_State* L) {
	if (lua_gettop(L) != 5 || !lua_istable(L, 1)) { lua_pushboolean(L, false); return 1; }
	lua_remove(L, 1);
	if (lua_gettop(L) != 4 || lua_type(L, 1) != LUA_TLIGHTUSERDATA) {
		lua_pushboolean(L, false); return 1;
	}
	for (int i = 2; i <= 4; ++i) {
		if (lua_type(L, i) != LUA_TSTRING) { lua_pushboolean(L, false); return 1; }
		size_t size = 0; const char* value = lua_tolstring(L, i, &size);
		if ((i == 2 && size == 0) || size > 16384 || memchr(value, 0, size) != nullptr) {
			lua_pushboolean(L, false); return 1;
		}
	}
	auto player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	auto target = static_cast<SceneObject*>(lua_touserdata(L, 1));
	lua_pushboolean(L, ObjectManager::instance()->applyVluGcwPurchaseUpgrade(player, target,
		String(lua_tostring(L, 2)), String(lua_tostring(L, 3)), String(lua_tostring(L, 4))));
	return 1;
}

int LuaPlayerObject::commitVluGcwPurchaseState(lua_State* L) {
	if (lua_gettop(L) != 6 || !lua_istable(L, 1)) { lua_pushboolean(L, false); return 1; }
	lua_remove(L, 1);
	// currency, expectedBalance, replacementBalance, expectedLedger, replacementLedger
	if (lua_gettop(L) != 5 || lua_type(L, 1) != LUA_TSTRING ||
			lua_type(L, 2) != LUA_TNUMBER || lua_type(L, 3) != LUA_TNUMBER ||
			lua_type(L, 4) != LUA_TSTRING || lua_type(L, 5) != LUA_TSTRING) {
		lua_pushboolean(L, false);
		return 1;
	}
	const double expected = lua_tonumber(L, 2), replacement = lua_tonumber(L, 3);
	if (!std::isfinite(expected) || !std::isfinite(replacement) || expected < 0 ||
			expected > 2000000000 || replacement < 0 || replacement > expected ||
			std::floor(expected) != expected || std::floor(replacement) != replacement) {
		lua_pushboolean(L, false);
		return 1;
	}
	for (int index : {1, 4, 5}) {
		size_t size = 0;
		const char* value = lua_tolstring(L, index, &size);
		if (size > 16384 || memchr(value, 0, size) != nullptr) {
			lua_pushboolean(L, false);
			return 1;
		}
	}
	ManagedReference<CreatureObject*> player = realObject->getParentRecursively(
			SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	lua_pushboolean(L, ObjectManager::instance()->commitVluGcwPurchaseState(player,
			String(lua_tostring(L, 1)), static_cast<int>(expected), static_cast<int>(replacement),
			String(lua_tostring(L, 4)), String(lua_tostring(L, 5))));
	return 1;
}

int LuaPlayerObject::getVluRequisitionBalance(lua_State* L) {
	if (lua_gettop(L) != 2 || !lua_istable(L, 1) || lua_type(L, 2) != LUA_TSTRING) {
		lua_pushnil(L); return 1;
	}
	const String currency(lua_tostring(L, 2));
	Locker locker(realObject);
	if (currency == "faction_points_imperial") lua_pushinteger(L, realObject->getFactionStandingList()->getImperialPoints());
	else if (currency == "faction_points_rebel") lua_pushinteger(L, realObject->getFactionStandingList()->getRebelPoints());
	else if (currency == "gcw_currency_imperial" || currency == "gcw_currency_rebel") lua_pushinteger(L, realObject->getExperience(currency));
	else lua_pushnil(L);
	return 1;
}

int LuaPlayerObject::getExperience(lua_State* L) {
	String type = lua_tostring(L, -1);

	lua_pushinteger(L, realObject->getExperience(type));

	return 1;
}

int LuaPlayerObject::getEventPerkCount(lua_State* L) {
	lua_pushinteger(L, realObject->getEventPerkCount());

	return 1;
}

int LuaPlayerObject::hasEventPerk(lua_State* L) {
	String templateString = lua_tostring(L, -1);

	lua_pushboolean(L, realObject->hasEventPerk(templateString));

	return 1;
}

int LuaPlayerObject::addEventPerk(lua_State* L) {
	SceneObject* item = (SceneObject*) lua_touserdata(L, -1);

	if (item == nullptr) {
		return 0;
	}

	Locker locker(item);

	ManagedReference<CreatureObject*> creature = dynamic_cast<CreatureObject*>(realObject->getParent().get().get());

	if (creature != nullptr) {
		if (item->isEventPerkDeed()) {
			EventPerkDeed* deed = cast<EventPerkDeed*>(item);
			deed->setOwner(creature);
		} else if (item->isEventPerkItem()) {
			if (item->getServerObjectCRC() == 0x46BD798B) { // Jukebox
				Jukebox* jbox = cast<Jukebox*>(item);

				if (jbox != nullptr)
					jbox->setOwner(creature);
			} else if (item->getServerObjectCRC() == 0x255F612C) { // Shuttle Beacon
				ShuttleBeacon* beacon = cast<ShuttleBeacon*>(item);

				if (beacon != nullptr)
					beacon->setOwner(creature);
			}
		}
	}

	realObject->addEventPerk(item);

	return 0;
}

int LuaPlayerObject::getCharacterAgeInDays(lua_State* L) {
	lua_pushinteger(L, realObject->getCharacterAgeInDays());

	return 1;
}

int LuaPlayerObject::hasGodMode(lua_State* L) {
	lua_pushboolean(L, realObject->hasGodMode());

	return 1;
}

int LuaPlayerObject::isPrivileged(lua_State* L) {
	lua_pushboolean(L, realObject->isPrivileged());

	return 1;
}

int LuaPlayerObject::closeSuiWindowType(lua_State* L) {
	int type = lua_tointeger(L, -1);
	unsigned suiType = (unsigned)type;

	realObject->closeSuiWindowType( suiType );

	return 0;
}

int LuaPlayerObject::getExperienceList(lua_State* L) {
	const DeltaVectorMap<String, int>* expList = realObject->getExperienceList();

	lua_newtable(L);

	for (int i = 0; i < expList->size(); i++) {
		const auto& value = expList->getKeyAt(i);

		lua_pushstring(L, value.toCharArray());
		lua_rawseti(L, -2, i + 1);
	}

	return 1;
}

int LuaPlayerObject::getExperienceCap(lua_State* L) {
	String type = lua_tostring(L, -1);
	lua_pushinteger(L, realObject->getXpCap(type));

	return 1;
}

int LuaPlayerObject::getSuiBox(lua_State* L) {
	uint32 pageId = lua_tointeger(L, -1);
	Reference<SuiBox*> object = realObject->getSuiBox(pageId);

	if (object == nullptr) {
		lua_pushnil(L);
	} else {
		lua_pushlightuserdata(L, object.get());
		object->_setUpdated(true); //mark updated so the GC doesnt delete it while in LUA
	}

	return 1;
}

int LuaPlayerObject::addSuiBox(lua_State* L) {
	Reference<SuiBox*> box = (SuiBox*) lua_touserdata(L, -1);

	if (box == nullptr)
		return 0;

	realObject->addSuiBox(box);

	return 0;
}

int LuaPlayerObject::removeSuiBox(lua_State* L) {
	uint32 pageId = lua_tointeger(L, -1);
	realObject->removeSuiBox(pageId, true);

	return 1;
}


int LuaPlayerObject::isJediTrainer(lua_State* L) {
	CreatureObject* trainer = (CreatureObject*)lua_touserdata(L, -1);

	Vector3 npc(trainer->getWorldPositionX(), trainer->getWorldPositionY(), 0);
	Vector3 playerCoord = realObject->getTrainerCoordinates();
	Vector3 player(playerCoord.getX(), playerCoord.getY(), 0);

	bool result = (npc == player) && (realObject->getTrainerZoneName() == trainer->getZone()->getZoneName());

	lua_pushboolean(L, result);

	return 1;
}

int LuaPlayerObject::getEarnedFrsTrainingQuote(lua_State* L) {
	CreatureObject* trainer = (CreatureObject*)lua_touserdata(L, -1);
	ManagedReference<CreatureObject*> player = realObject->getParentRecursively(
			SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	ZoneServer* zoneServer = realObject->getZoneServer();
	FrsManager* frsManager = zoneServer == nullptr ? nullptr : zoneServer->getFrsManager();
	EarnedFrsState::TrainingQuote quote = EarnedFrsState::prepareTraining(
			frsManager, player, trainer);

	lua_pushinteger(L, static_cast<int>(quote.code));
	const std::string nonce = std::to_string(quote.nonce);
	lua_pushlstring(L, nonce.data(), nonce.size());
	lua_pushinteger(L, quote.council);
	lua_pushinteger(L, quote.currentRank);
	lua_pushinteger(L, quote.nextRank);
	lua_pushinteger(L, quote.cost);
	lua_pushinteger(L, quote.experience);
	return 7;
}

int LuaPlayerObject::canDiscussEarnedFrsTraining(lua_State* L) {
	CreatureObject* trainer = (CreatureObject*)lua_touserdata(L, -1);
	ManagedReference<CreatureObject*> player = realObject->getParentRecursively(
			SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	lua_pushboolean(L, EarnedFrsState::canDiscussTraining(player, trainer));
	return 1;
}

int LuaPlayerObject::commitEarnedFrsTraining(lua_State* L) {
	CreatureObject* trainer = (CreatureObject*)lua_touserdata(L, -2);
	uint64 nonce = 0;
	if (!parseOpaqueTrainingNonce(L, -1, nonce)) {
		lua_pushinteger(L, static_cast<int>(EarnedFrsState::TrainingCode::STALE_QUOTE));
		lua_pushinteger(L, -1);
		lua_pushinteger(L, -1);
		return 3;
	}

	ManagedReference<CreatureObject*> player = realObject->getParentRecursively(
			SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();
	ZoneServer* zoneServer = realObject->getZoneServer();
	FrsManager* frsManager = zoneServer == nullptr ? nullptr : zoneServer->getFrsManager();
	EarnedFrsState::TrainingResult result = EarnedFrsState::commitTraining(
			frsManager, player, trainer, nonce);
	lua_pushinteger(L, static_cast<int>(result.code));
	lua_pushinteger(L, result.currentRank);
	lua_pushinteger(L, result.experience);
	return 3;
}

int LuaPlayerObject::getVisibility(lua_State* L) {
	lua_pushnumber(L, realObject->getVisibility());

	return 1;
}

int LuaPlayerObject::setFrsCouncil(lua_State* L) {
	int councilType = lua_tointeger(L, -1);

	FrsData* frsData = realObject->getFrsData();

	frsData->setCouncilType(councilType);

	return 0;
}

int LuaPlayerObject::setVisibility(lua_State* L) {
	int visValue = lua_tointeger(L, -1);

	realObject->setVisibility(visValue);

	return 0;
}


int LuaPlayerObject::setFrsRank(lua_State* L) {
	int rank = lua_tointeger(L, -1);

	FrsManager* frsManager = realObject->getZoneServer()->getFrsManager();

	ManagedReference<CreatureObject*> player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();

	if (frsManager != nullptr && player != nullptr) {
		Locker locker(player);

		frsManager->setPlayerRank(player, rank);
	}

	return 0;
}

int LuaPlayerObject::getFrsRank(lua_State* L) {
	FrsData* frsData = realObject->getFrsData();

	lua_pushinteger(L, frsData->getRank());

	return 1;
}

int LuaPlayerObject::getFrsCouncil(lua_State* L) {
	FrsData* frsData = realObject->getFrsData();

	lua_pushinteger(L, frsData->getCouncilType());

	return 1;
}

int LuaPlayerObject::startSlicingSession(lua_State* L) {
	TangibleObject* objToSlice = (TangibleObject*) lua_touserdata(L, -2);
	bool isKeypadSlice = lua_toboolean(L, -1);

	if (objToSlice == nullptr)
		return 0;

	ManagedReference<CreatureObject*> player = realObject->getParentRecursively(SceneObjectType::PLAYERCREATURE).castTo<CreatureObject*>();

	if (player == nullptr)
		return 0;

	if (player->containsActiveSession(SessionFacadeType::SLICING)) {
		player->sendSystemMessage("@slicing/slicing:already_slicing");
		return 0;
	}

	//Create Session
	ManagedReference<SlicingSession*> session = new SlicingSession(player);
	session->setKeypadSlice(isKeypadSlice);
	session->initalizeSlicingMenu(player, objToSlice);

	return 0;
}

int LuaPlayerObject::getPlayedTimeString(lua_State* L) {
	int argc = lua_gettop(L) - 1;

	bool verbose = false;

	if (argc == 1) {
		verbose = lua_toboolean(L, -1);
	}

	Locker locker(realObject);

	lua_pushstring(L, realObject->getPlayedTimeString(verbose).toCharArray());

	return 1;
}
