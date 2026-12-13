#include "gtest/gtest.h"
#include <cstdlib>
#include "conf/ConfigManager.h"
#include "server/db/ServerDatabase.h"

// The runner supplies a disposable MariaDB inside a private network namespace.
// Never load the normal server configuration or use real account/player data.
TEST(KillHistorySchemaTest, UpgradesAndPreservesHistoryAcrossRestart) {
	if (std::getenv("VLU_KILL_HISTORY_SQL_TEST") == nullptr)
		GTEST_SKIP() << "Requires isolated synthetic MariaDB fixture";

	conf::ConfigManager config;
	String error;
	ASSERT_TRUE(config.parseConfigJSON(String(
		"{\"Core3\":{\"DBHost\":\"127.0.0.1\",\"DBPort\":34761,"
		"\"DBName\":\"vlu_kill_history_fixture\",\"DBUser\":\"vlu_fixture\","
		"\"DBPass\":\"\",\"DBInstances\":1}}"), error, false));
	auto scalar = [](const char* sql) {
		UniqueReference<ResultSet*> result(ServerDatabase::instance()->executeQuery(sql));
		return result != nullptr && result->next() ? result->getLong(0) : -1L;
	};
	{
		ServerDatabase database(&config);
		ASSERT_EQ(1007, database.getSchemaVersion());
		EXPECT_EQ(1007, scalar("SELECT schema_version FROM db_metadata"));
		EXPECT_EQ(3, scalar("SELECT COUNT(*) FROM information_schema.tables WHERE table_schema=DATABASE() AND table_name IN ('gcw_kills','bh_kills','frs_kills')"));
		for (const char* sql : {
			"INSERT INTO gcw_kills(killer,killer_rating,victim,victim_rating,winner) VALUES ('Fixture Hunter',1263,'Fixture Jedi',1317,'Imperial')",
			"INSERT INTO bh_kills(bh,opponent,reward,winner) VALUES ('Fixture Hunter','Fixture Jedi',933800,'BH')",
			"INSERT INTO bh_kills(bh,opponent,reward,winner) VALUES ('Fixture Hunter','Fixture Jedi',933800,'BH Target')",
			"INSERT INTO frs_kills(killer,xpchange,victim) VALUES ('Fixture Hunter',-123,'Fixture Jedi')"}) {
			UniqueReference<ResultSet*> result(ServerDatabase::instance()->executeQuery(sql));
			ASSERT_NE(nullptr, result.get());
		}
		EXPECT_EQ(1, scalar("SELECT COUNT(*) FROM gcw_kills"));
		EXPECT_EQ(2, scalar("SELECT COUNT(*) FROM bh_kills"));
		EXPECT_EQ(-123, scalar("SELECT xpchange FROM frs_kills"));
	}
	{
		ServerDatabase database(&config);
		EXPECT_EQ(1007, database.getSchemaVersion());
		EXPECT_EQ(1, scalar("SELECT COUNT(*) FROM gcw_kills"));
		EXPECT_EQ(2, scalar("SELECT COUNT(*) FROM bh_kills"));
		EXPECT_EQ(1, scalar("SELECT COUNT(*) FROM frs_kills"));
		EXPECT_EQ(777, scalar("SELECT value FROM preserved_fixture"));
	}
}
