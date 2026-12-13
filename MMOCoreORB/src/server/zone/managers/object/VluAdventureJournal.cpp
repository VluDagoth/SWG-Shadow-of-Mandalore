#include "VluAdventureJournal.h"
#include "ObjectManager.h"
#include "server/zone/packets/DeltaMessage.h"
#include "engine/db/ObjectDatabase.h"
#include "engine/db/ObjectDatabaseManager.h"
#include "engine/lua/Lua.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/creature/credits/CreditObject.h"
#include "server/zone/objects/guild/GuildObject.h"
#include <memory>

using namespace engine::db;
using namespace server::zone::managers::object;
using namespace server::zone::objects::creature;
using namespace server::zone::objects::player;

namespace {
const char* const databaseName = "vlu_adventure";
constexpr int worldLimit = 1024 * 1024;
constexpr int playerLimit = 16384;

bool readRecord(ObjectDatabase* table, uint64 key, String& result) {
	ObjectInputStream input;
	const int status = table->getData(key, &input);
	if (status == DB_NOTFOUND) { result = ""; return true; }
	if (status != 0 || input.size() > worldLimit + 64) return false;
	try { TypeInfo<String>::parseFromBinaryStream(&result, &input); }
	catch (...) { return false; }
	return input.getOffset() == input.size() && result.length() <= worldLimit;
}

bool checkedString(lua_State* state, int index, size_t limit) {
	if (lua_type(state, index) != LUA_TSTRING) return false;
	size_t size = 0;
	const char* value = lua_tolstring(state, index, &size);
	return size <= limit && memchr(value, 0, size) == nullptr;
}

bool checkpoint(CreatureObject* player, const String& oldWorld, const String& newWorld,
		const String& oldPlayer, const String& newPlayer, uint64 slot) {
	if (newWorld.isEmpty() || oldWorld == newWorld ||
			(player == nullptr && (!oldPlayer.isEmpty() || !newPlayer.isEmpty())) ||
			(player != nullptr && (!player->isPlayerCreature() || !player->isPersistent() ||
				newPlayer.isEmpty() || oldPlayer == newPlayer))) return false;
	std::unique_ptr<Locker> playerLock(player == nullptr ? nullptr : new Locker(player));
	PlayerObject* ghost = player == nullptr ? nullptr : player->getPlayerObject();
	if (player != nullptr && (ghost == nullptr || !ghost->isPersistent() || !ghost->isOnline())) return false;
	std::unique_ptr<Locker> ghostLock(ghost == nullptr ? nullptr : new Locker(ghost, player));
	if (ghost != nullptr && ghost->getScreenPlayData("VluAdventure", "ledger") != oldPlayer) return false;
	auto manager = ObjectManager::instance();
	Locker managerLock(manager);
	auto databases = ObjectDatabaseManager::instance();
	if (manager->isObjectUpdateInProgress() || databases == nullptr) return false;
	auto local = databases->getCurrentTransaction();
	if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return false;
	auto table = databases->loadObjectDatabase(databaseName, false);
	if (table == nullptr || !table->isObjectDatabase()) return false;
	const uint64 key = (uint64(databases->getDatabaseID(databaseName)) << 48) | slot;
	String observed;
	if (!readRecord(table, key, observed) || observed != oldWorld) return false;
	auto ghostTable = ghost == nullptr ? nullptr : dynamic_cast<ObjectDatabase*>(
		databases->getDatabase(static_cast<uint16>(ghost->getObjectID() >> 48)));
	if (ghost != nullptr && (ghostTable == nullptr || !ghostTable->isObjectDatabase())) return false;
	const bool dirty = ghost != nullptr && ghost->_isUpdated();
	auto restore = [&]() {
		if (ghost == nullptr) return;
		if (oldPlayer.isEmpty()) ghost->deleteScreenPlayData("VluAdventure", "ledger");
		else ghost->setScreenPlayData("VluAdventure", "ledger", oldPlayer);
		ghost->_setUpdated(dirty);
	};
	ObjectOutputStream worldData(4096,4096), playerData(4096,4096);
	String writable = newWorld;
	try {
		TypeInfo<String>::toBinaryStream(&writable, &worldData);
		if (ghost != nullptr) {
			ghost->setScreenPlayData("VluAdventure", "ledger", newPlayer);
			ghost->writeObject(&playerData);
		}
	} catch (...) { restore(); return false; }
	auto transaction = databases->startTransaction();
	if (transaction == nullptr) { restore(); return false; }
	const int first = table->tryPutData(key, &worldData, transaction);
	const int second = first == 0 && ghost != nullptr ?
		ghostTable->tryPutData(ghost->getObjectID(), &playerData, transaction) : first;
	if (first != 0 || second != 0) {
		const int aborted = transaction->abort(); restore();
		if (first == DB_RUNRECOVERY || second == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
			manager->fatal("Vlu adventure world checkpoint requires database recovery");
		return false;
	}
	const int committed = databases->commitTransaction(transaction);
	if (committed != 0) {
		restore();
		if (committed == DB_RUNRECOVERY) manager->fatal("Vlu adventure world commit requires database recovery");
		return false;
	}
	if (!readRecord(table, key, observed) || observed != newWorld)
		manager->fatal("Vlu adventure world durable readback failed");
	if (ghost != nullptr) {
		ObjectInputStream input;
		if (ghostTable->getData(ghost->getObjectID(), &input) != 0 || input.size() != playerData.size() ||
				memcmp(input.getBuffer(), playerData.getBuffer(), playerData.size()) != 0)
			manager->fatal("Vlu adventure participant durable readback failed");
		ghost->setLastCRCSave(BaseProtocol::generateCRC(&playerData));
		ghost->_setUpdated(false);
	}
	return true;
}
}

namespace {
int readSlot(lua_State* state, uint64 slot) {
	if (lua_gettop(state) != 0) { lua_pushnil(state); return 1; }
	Locker lock(ObjectManager::instance());
	auto databases = ObjectDatabaseManager::instance();
	auto table = databases == nullptr ? nullptr : databases->loadObjectDatabase(databaseName, false);
	String result;
	if (table == nullptr || !table->isObjectDatabase() || !readRecord(table,
		(uint64(databases->getDatabaseID(databaseName)) << 48) | slot, result)) {
		lua_pushnil(state); return 1;
	}
	lua_pushlstring(state, result.toCharArray(), result.length()); return 1;
}

int commitSlot(lua_State* state, uint64 slot) {
	if (lua_gettop(state) != 5 || (!lua_isnil(state, 1) && !lua_islightuserdata(state, 1)) ||
		!checkedString(state, 2, worldLimit) || !checkedString(state, 3, worldLimit) ||
		!checkedString(state, 4, playerLimit) || !checkedString(state, 5, playerLimit)) {
		lua_pushboolean(state, false); return 1;
	}
	auto player = lua_isnil(state, 1) ? nullptr : static_cast<CreatureObject*>(lua_touserdata(state, 1));
	lua_pushboolean(state, checkpoint(player, String(lua_tostring(state, 2)), String(lua_tostring(state, 3)),
		String(lua_tostring(state, 4)), String(lua_tostring(state, 5)), slot));
	return 1;
}
}

int VluAdventureJournal::read(lua_State* state) { return readSlot(state, 1); }
int VluAdventureJournal::commit(lua_State* state) { return commitSlot(state, 1); }
// These slots are server-selected, not exposed as caller-controlled keys.
int VluAdventureJournal::readUnderworld(lua_State* state) { return readSlot(state, 2); }
int VluAdventureJournal::commitUnderworld(lua_State* state) { return commitSlot(state, 2); }

int VluAdventureJournal::guild(lua_State* state) {
	if (lua_gettop(state) != 1 || !lua_islightuserdata(state, 1)) { lua_pushnil(state); return 1; }
	auto player = static_cast<CreatureObject*>(lua_touserdata(state, 1));
	if (player == nullptr || !player->isPlayerCreature()) { lua_pushnil(state); return 1; }
	Locker playerLock(player);
	ManagedReference<server::zone::objects::guild::GuildObject*> guild = player->getGuildObject().get();
	if (guild == nullptr) { lua_pushnil(state); return 1; }
	Locker guildLock(guild, player);
	if (player->getGuildObject().get() != guild || !guild->hasMember(player->getObjectID())) {
		lua_pushnil(state); return 1;
	}
	const std::string identity = std::to_string(guild->getObjectID());
	lua_pushlstring(state, identity.data(), identity.size()); return 1;
}

// Fixed-price inspection payment. The screenplay supplies exact old/new ledger
// bytes, never a client-controlled price or currency namespace.
int VluAdventureJournal::paySmugglerInspection(lua_State* state) {
	if (lua_gettop(state) != 3 || !lua_islightuserdata(state, 1) ||
		!checkedString(state, 2, playerLimit) || !checkedString(state, 3, playerLimit)) {
		lua_pushboolean(state, false); return 1;
	}
	auto player = static_cast<CreatureObject*>(lua_touserdata(state, 1));
	const String before(lua_tostring(state, 2)), after(lua_tostring(state, 3));
	bool success = false;
	const auto pay = [&]() -> bool {
		if (player == nullptr || !player->isPlayerCreature() || !player->isPersistent() ||
			before.isEmpty() || after.isEmpty() || before == after) return false;
		Locker playerLock(player);
		auto ghost = player->getPlayerObject();
		auto credits = player->getCreditObject();
		if (ghost == nullptr || credits == nullptr || !ghost->isPersistent() || !credits->isPersistent() ||
			!ghost->isOnline() || player->isDead() || player->isIncapacitated() || player->isInCombat() ||
			player->getParentID() != 0) return false;
		Locker ghostLock(ghost, player);
		Locker creditLock(credits, player);
		if (ghost->getScreenPlayData("VluSmuggler", "ledger") != before ||
			credits->getOwnerObjectID() != player->getObjectID()) return false;
		const int bank = credits->getBankCredits(), cash = credits->getCashCredits();
		constexpr int cost = 200000;
		if (bank < 0 || cash < 0 || int64(bank) + cash < cost) return false;
		auto manager = ObjectManager::instance();
		Locker managerLock(manager);
		auto databases = ObjectDatabaseManager::instance();
		if (manager->isObjectUpdateInProgress() || databases == nullptr) return false;
		auto local = databases->getCurrentTransaction();
		if (local == nullptr || local->getCurrentSize() != 0 || local->getUpdateVector()->size() != 0) return false;
		auto tableFor = [&](uint64 id) { return dynamic_cast<ObjectDatabase*>(databases->getDatabase(static_cast<uint16>(id >> 48))); };
		auto ghostTable = tableFor(ghost->getObjectID());
		auto creditTable = tableFor(credits->_getObjectID());
		if (ghostTable == nullptr || creditTable == nullptr || !ghostTable->isObjectDatabase() || !creditTable->isObjectDatabase()) return false;
		const bool ghostDirty = ghost->_isUpdated(), creditDirty = credits->_isUpdated();
		auto restore = [&]() {
			ghost->setScreenPlayData("VluSmuggler", "ledger", before);
			credits->setBankCredits(bank, false); credits->setCashCredits(cash, false);
			ghost->_setUpdated(ghostDirty); credits->_setUpdated(creditDirty);
		};
		const int bankDebit = Math::min(bank, cost);
		ObjectOutputStream ghostData(4096,4096), creditData(4096,4096);
		try {
			ghost->setScreenPlayData("VluSmuggler", "ledger", after);
			credits->setBankCredits(bank - bankDebit, false);
			credits->setCashCredits(cash - (cost - bankDebit), false);
			ghost->writeObject(&ghostData); credits->writeObject(&creditData);
		} catch (...) { restore(); return false; }
		auto transaction = databases->startTransaction();
		if (transaction == nullptr) { restore(); return false; }
		const int first = ghostTable->tryPutData(ghost->getObjectID(), &ghostData, transaction);
		const int second = first == 0 ? creditTable->tryPutData(credits->_getObjectID(), &creditData, transaction) : first;
		if (first != 0 || second != 0) {
			const int aborted = transaction->abort(); restore();
			if (first == DB_RUNRECOVERY || second == DB_RUNRECOVERY || aborted == DB_RUNRECOVERY)
				manager->fatal("Vlu inspection payment requires database recovery");
			return false;
		}
		const int committed = databases->commitTransaction(transaction);
		if (committed != 0) {
			restore();
			if (committed == DB_RUNRECOVERY) manager->fatal("Vlu inspection payment commit requires recovery");
			return false;
		}
		ObjectInputStream observedGhost, observedCredit;
		if (ghostTable->getData(ghost->getObjectID(), &observedGhost) != 0 || observedGhost.size() != ghostData.size() ||
			memcmp(observedGhost.getBuffer(), ghostData.getBuffer(), ghostData.size()) != 0 ||
			creditTable->getData(credits->_getObjectID(), &observedCredit) != 0 || observedCredit.size() != creditData.size() ||
			memcmp(observedCredit.getBuffer(), creditData.getBuffer(), creditData.size()) != 0)
			manager->fatal("Vlu inspection payment durable readback failed");
		ghost->setLastCRCSave(BaseProtocol::generateCRC(&ghostData)); ghost->_setUpdated(false);
		credits->setLastCRCSave(BaseProtocol::generateCRC(&creditData)); credits->_setUpdated(false);
		auto delta = new DeltaMessage(player->getObjectID(), 'CREO', 1);
        delta->startUpdate(0x00); delta->insertInt(bank - bankDebit);
        delta->startUpdate(0x01); delta->insertInt(cash - (cost - bankDebit));
        delta->close(); player->sendMessage(delta);
		return true;
	};
	success = pay();
	lua_pushboolean(state, success); return 1;
}
