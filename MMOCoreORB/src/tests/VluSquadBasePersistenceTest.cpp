#include "gtest/gtest.h"
#include "server/zone/objects/player/VluSquadBaseTransaction.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "engine/db/ObjectDatabase.h"
#include <cstdlib>
#include <unistd.h>
#include <fstream>
#include <iterator>
#include <vector>

using namespace engine::db;
namespace {
constexpr uint16 TABLE_ID = 0x5351;
constexpr uint64 KIT_ID = (uint64(TABLE_ID) << 48) | 1;
constexpr uint64 GHOST_ID = (uint64(TABLE_ID) << 48) | 2;

struct CommitAdapter {
	ObjectDatabaseManager* manager;
	bool fail;
	auto startTransaction() { return manager->startTransaction(); }
	int commitTransaction(engine::db::berkeley::Transaction* transaction) {
		if (fail) { transaction->abort(); return EIO; }
		return manager->commitTransaction(transaction);
	}
};

void serializePair(bool spent, ObjectOutputStream& kitData, ObjectOutputStream& ghostData) {
	Reference<TangibleObject*> kit = new TangibleObject();
	Reference<PlayerObject*> ghost = new PlayerObject();
	kit->initializeContainerObjectsMap(); ghost->initializeContainerObjectsMap();
	kit->_setObjectID(KIT_ID); ghost->_setObjectID(GHOST_ID);
	if (spent) {
		kit->setLuaStringData("vlu_squad_base_spent", "1");
		ghost->setScreenPlayData("VluSquadBase", "nextDeploy", "2000000000");
	}
	kit->writeObject(&kitData); ghost->writeObject(&ghostData);
}
}

// Run writer and reader in separate, network-isolated processes inside a fresh
// fixture directory. Fault injection never targets a game database.
TEST(VluSquadBasePersistence, Scenario) {
	const char* phaseEnv = std::getenv("VLU_SQUAD_DB_PHASE");
	const char* scenarioEnv = std::getenv("VLU_SQUAD_DB_SCENARIO");
	ASSERT_NE(nullptr, phaseEnv); ASSERT_NE(nullptr, scenarioEnv);
	const String phase(phaseEnv), scenario(scenarioEnv);
	ASSERT_TRUE(phase == "write" || phase == "read");
	ASSERT_TRUE(scenario == "success" || scenario == "first_failure" || scenario == "second_failure" ||
		scenario == "commit_failure" || scenario == "crash_before_commit" || scenario == "crash_after_commit");
	DatabaseManager::CONVERT_DATABASES = false;
	auto manager = ObjectDatabaseManager::instance();
	manager->loadDatabases(false);
	auto table = manager->loadObjectDatabase("vlu_squad_pair_test", true, TABLE_ID, false);
	ASSERT_NE(nullptr, table);
	manager->commitLocalTransaction();
	ObjectOutputStream oldKit, oldGhost, newKit, newGhost;
	serializePair(false, oldKit, oldGhost); serializePair(true, newKit, newGhost);
	const bool success = scenario == "success" || scenario == "crash_after_commit";
	if (phase == "write") {
		// Retain the exact expected serialized bytes. Reopening the database
		// must not require starting a world just to deserialize ZoneReference.
		auto saveExpected = [](const char* name, ObjectOutputStream& data) {
			std::ofstream file(name, std::ios::binary | std::ios::trunc);
			file.write(data.getBuffer(), data.size()); file.flush(); return file.good();
		};
		ASSERT_TRUE(saveExpected("expected-kit.bin", success ? newKit : oldKit));
		ASSERT_TRUE(saveExpected("expected-ghost.bin", success ? newGhost : oldGhost));
		ASSERT_EQ(0, VluSquadBaseTransaction::commitPair(manager,
			[&](auto transaction) { return table->tryPutData(KIT_ID, &oldKit, transaction); },
			[&](auto transaction) { return table->tryPutData(GHOST_ID, &oldGhost, transaction); }));
		CommitAdapter adapter{manager, scenario == "commit_failure"};
		const int result = VluSquadBaseTransaction::commitPair(&adapter,
			[&](auto transaction) {
				return scenario == "first_failure" ? EIO : table->tryPutData(KIT_ID, &newKit, transaction);
			},
			[&](auto transaction) {
				if (scenario == "crash_before_commit") _exit(77);
				return scenario == "second_failure" ? EIO : table->tryPutData(GHOST_ID, &newGhost, transaction);
			});
		if (scenario == "crash_after_commit" && result == 0) _exit(78);
		EXPECT_EQ(success, result == 0);
	}
	// Compare exact real kit/player records after a fresh database reopen.
	// Full world/ZoneReference reconstruction is outside this fixture's scope.
	ObjectInputStream kitData, ghostData;
	ASSERT_EQ(0, table->getData(KIT_ID, &kitData)); ASSERT_EQ(0, table->getData(GHOST_ID, &ghostData));
	auto matches = [](const char* name, ObjectInputStream& observed) {
		std::ifstream file(name, std::ios::binary);
		std::vector<char> expected((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		return !expected.empty() && expected.size() == observed.size() &&
			memcmp(expected.data(), observed.getBuffer(), expected.size()) == 0;
	};
	EXPECT_TRUE(matches("expected-kit.bin", kitData));
	EXPECT_TRUE(matches("expected-ghost.bin", ghostData));
}
