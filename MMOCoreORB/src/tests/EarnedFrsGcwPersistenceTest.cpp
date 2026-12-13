#include "gtest/gtest.h"

#include <cstdlib>
#include <sys/wait.h>
#include <unistd.h>

#include "engine/db/DatabaseManager.h"
#include "engine/db/ObjectDatabase.h"
#include "engine/db/ObjectDatabaseManager.h"
#include "server/zone/managers/frs/EarnedFrsGcwJournal.h"

using namespace engine::db;
using namespace EarnedFrsEvents;

namespace {
constexpr uint16 TABLE_ID = 0x4347;
constexpr uint64 RECORD_ID = (uint64(TABLE_ID) << 48) | 1;

ObjectDatabase* openTable(bool create) {
	auto manager = ObjectDatabaseManager::instance();
	DatabaseManager::CONVERT_DATABASES = false;
	manager->loadDatabases(false);
	ObjectDatabase* table = manager->loadObjectDatabase(
			"earned_frs_gcw_journal_test", true, TABLE_ID, false);
	if (create) manager->commitLocalTransaction();
	return table;
}

bool writeJournal(ObjectDatabase* table, const std::string& encoded) {
	String value(encoded.c_str()); ObjectOutputStream data;
	TypeInfo<String>::toBinaryStream(&value, &data);
	auto manager = ObjectDatabaseManager::instance();
	auto transaction = manager->startTransaction();
	if (transaction == nullptr || table->tryPutData(RECORD_ID, &data, transaction) != 0) {
		if (transaction != nullptr)
			transaction->abort();
		return false;
	}
	return manager->commitTransaction(transaction) == 0;
}

bool readJournal(ObjectDatabase* table, std::string& encoded) {
	ObjectInputStream data;
	if (table->getData(RECORD_ID, &data) != 0) return false;
	String value;
	try { TypeInfo<String>::parseFromBinaryStream(&value, &data); }
	catch (...) { return false; }
	if (data.getOffset() != data.size()) return false;
	encoded = value.toCharArray(); return true;
}
}

TEST(EarnedFrsGcwPersistenceTest, ZChildFreshProcessReopensExactCommittedJournal) {
	const char* phase = std::getenv("BOSSMAN_GCW_REOPEN_CHILD");
	if (phase == nullptr) GTEST_SKIP();
	if (std::string(phase) == "write") {
		GcwJournal journal; uint64_t eventID = 0;
		ASSERT_TRUE(beginGcwJournalEvent(journal, "corellia_agrilat", eventID));
		ASSERT_TRUE(writeJournal(openTable(true), encodeGcwJournal(journal)));
		return;
	}
	ASSERT_EQ(std::string("read"), std::string(phase));
	std::string encoded; ASSERT_TRUE(readJournal(openTable(false), encoded));
	GcwJournal journal; ASSERT_TRUE(decodeGcwJournal(encoded, journal));
	ASSERT_EQ(uint64(2), journal.nextEventID);
	ASSERT_EQ(size_t(1), journal.events.size());
	EXPECT_EQ("corellia_agrilat", journal.events[0].site);
}

TEST(EarnedFrsGcwPersistenceTest, WriterCommitsThenFreshProcessReopens) {
	if (std::getenv("BOSSMAN_GCW_REOPEN_CHILD") != nullptr) GTEST_SKIP();
	char executable[4096] = {};
	const ssize_t length = readlink("/proc/self/exe", executable, sizeof(executable) - 1);
	ASSERT_GT(length, 0);
	executable[length] = '\0';
	const std::string filter =
			" --gtest_filter=EarnedFrsGcwPersistenceTest.ZChildFreshProcessReopensExactCommittedJournal";
	for (const char* phase : {"write", "read"}) {
		const std::string command = std::string("BOSSMAN_GCW_REOPEN_CHILD=") + phase +
				" " + executable + " runUnitTests" + filter;
		const int status = std::system(command.c_str());
		ASSERT_NE(-1, status);
		ASSERT_TRUE(WIFEXITED(status));
		ASSERT_EQ(0, WEXITSTATUS(status));
	}
}
