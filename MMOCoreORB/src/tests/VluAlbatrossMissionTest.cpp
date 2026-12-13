#include "gtest/gtest.h"
#include "server/zone/managers/mission/VluAlbatrossMission.h"
#include <string>

TEST(VluAlbatrossMission, ExactContractOnly) {
	using namespace VluAlbatrossMission;
	EXPECT_TRUE(matches(LAIR));
	EXPECT_FALSE(matches(nullptr));
	EXPECT_FALSE(matches(""));
	EXPECT_FALSE(matches("naboo_peko_peko_eyrie_neutral_large"));
	EXPECT_FALSE(matches("naboo_peko_peko_albatross_neutral_none"));
	EXPECT_FALSE(matches((std::string(LAIR) + "_fake").c_str()));
}

TEST(VluAlbatrossMission, BossGuaranteedForEveryPossibleNativeRoll) {
	for (int roll = 0; roll <= 100; ++roll)
		EXPECT_TRUE(VluAlbatrossMission::passesBossRoll(VluAlbatrossMission::LAIR, roll));
}

TEST(VluAlbatrossMission, OtherBossesRetainStockInclusiveRoll) {
	for (const char* name : {"naboo_peko_peko_eyrie_neutral_large", "naboo_fambaa_lair_neutral_large_boss_01",
		"global_dark_jedi_master_neutral_none", "vlu_krayt_ancient_hunt_neutral_large"}) {
		int successes = 0;
		for (int roll = 0; roll <= 100; ++roll) {
			const bool actual = VluAlbatrossMission::passesBossRoll(name, roll);
			EXPECT_EQ(roll <= 4, actual);
			successes += actual;
		}
		EXPECT_EQ(5, successes);
	}
}
