#include "gtest/gtest.h"
#include "server/zone/packets/player/FactionResponseMessage.h"
#include <map>
#include <string>

TEST(IndependentMembership, DisplayAliasesPreserveReputationAndGcw) {
	for (bool deathWatch : {false, true}) {
		for (bool blackSun : {false, true}) {
			FactionStandingList standing;
			standing.setFactionRank("private");
			standing.put("rebel", 123);
			standing.put("imperial", -456);
			standing.put("death_watch", -2500);
			standing.put("black_sun", 5100);
			standing.put("hutt", 42);
			FactionResponseMessage wire(&standing, deathWatch, blackSun);
			wire.setOffset(0);
			ASSERT_EQ(0x0900, int(wire.parseShort()));
			ASSERT_EQ(0, int(wire.parseShort()));
			ASSERT_EQ(7, int(wire.parseShort()));
			ASSERT_EQ(0x5DD53957u, wire.parseInt());
			String rank;
			wire.parseAscii(rank);
			EXPECT_EQ(String("private"), rank);
			EXPECT_EQ(123, int(wire.parseInt()));
			EXPECT_EQ(-456, int(wire.parseInt()));
			EXPECT_EQ(0, int(wire.parseInt()));
			ASSERT_EQ(5, int(wire.parseInt()));
			String keys[5];
			for (auto& key : keys) wire.parseAscii(key);
			ASSERT_EQ(5, int(wire.parseInt()));
			std::map<std::string, float> rows;
			for (const auto& key : keys) rows[key.toCharArray()] = wire.parseFloat();
			EXPECT_EQ(-2500, rows.at(deathWatch ? "0_vlu_3_death_watch_member" : "0_vlu_3_death_watch"));
			EXPECT_EQ(5100, rows.at(blackSun ? "0_vlu_4_black_sun_member" : "0_vlu_4_black_sun"));
			EXPECT_EQ(123, rows.at("0_vlu_2_rebel"));
			EXPECT_EQ(-456, rows.at("0_vlu_1_imperial"));
			int row = 0;
			for (const auto& entry : rows) {
				if (row++ < 4) {
					EXPECT_EQ(0u, entry.first.find("0_vlu_"));
				}
			}
			EXPECT_EQ(42, rows.at("hutt"));
			EXPECT_EQ(3, standing.size());
			EXPECT_EQ(-2500, standing.get("death_watch"));
			EXPECT_EQ(5100, standing.get("black_sun"));
			EXPECT_FALSE(standing.contains("vlu_death_watch_member"));
			EXPECT_FALSE(standing.contains("vlu_black_sun_member"));
		}
	}
}

TEST(IndependentMembership, EmptyStandingProjectsBothGroupsWithoutPersistingRows) {
	FactionStandingList standing;
	FactionResponseMessage wire(&standing);
	wire.setOffset(0);
	ASSERT_EQ(0x0900, int(wire.parseShort()));
	ASSERT_EQ(0, int(wire.parseShort()));
	ASSERT_EQ(7, int(wire.parseShort()));
	ASSERT_EQ(0x5DD53957u, wire.parseInt());
	String rank;
	wire.parseAscii(rank);
	for (int i = 0; i < 3; ++i) EXPECT_EQ(0, int(wire.parseInt()));
	ASSERT_EQ(4, int(wire.parseInt()));
	std::map<std::string, bool> keys;
	for (int i = 0; i < 4; ++i) {
		String key;
		wire.parseAscii(key);
		keys[key.toCharArray()] = true;
	}
	EXPECT_TRUE(keys.count("0_vlu_1_imperial"));
	EXPECT_TRUE(keys.count("0_vlu_2_rebel"));
	EXPECT_TRUE(keys.count("0_vlu_3_death_watch"));
	EXPECT_TRUE(keys.count("0_vlu_4_black_sun"));
	ASSERT_EQ(4, int(wire.parseInt()));
	for (int i = 0; i < 4; ++i) EXPECT_EQ(0, wire.parseFloat());
	EXPECT_EQ(0, standing.size());
}
