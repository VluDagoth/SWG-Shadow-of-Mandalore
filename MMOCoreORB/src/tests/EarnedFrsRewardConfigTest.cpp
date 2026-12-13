#include "gtest/gtest.h"

#include "conf/ConfigManager.h"
#include "server/zone/managers/frs/EarnedFrsRewardConfig.h"

using EarnedFrsRewardPolicy::Config;

namespace {

bool parse(conf::ConfigManager& manager, const char* json) {
	String error;
	return manager.parseConfigJSON(String(json), error, false);
}

bool load(conf::ConfigManager& manager, Config& config, std::string& error) {
	return EarnedFrsRewardConfig::loadValidated(manager, config, error);
}

}

TEST(EarnedFrsRewardConfigTest, MissingValuesUseRecognizableDefaults) {
	conf::ConfigManager manager;
	Config config;
	std::string error;
	ASSERT_TRUE(load(manager, config, error)) << error;
	EXPECT_EQ(50u, config.minimumCombatLevel);
	EXPECT_EQ(300u, config.maxCombatLevel);
	EXPECT_EQ(10u, config.xpPerCombatLevel);
	EXPECT_EQ(1500u, config.eliteMultiplierPermille);
	EXPECT_EQ(2000u, config.bossMultiplierPermille);
	EXPECT_EQ(6000u, config.maxNpcBudget);
	EXPECT_EQ(100u, config.officerSgtMajorAward);
	EXPECT_EQ(110u, config.officerWarrantOneAward);
	EXPECT_EQ(125u, config.officerWarrantTwoAward);
	EXPECT_EQ(150u, config.officerSecondLieutenantAward);
	EXPECT_EQ(250u, config.officerFirstLieutenantAward);
	EXPECT_EQ(400u, config.officerCaptainAward);
	EXPECT_EQ(600u, config.officerMajorAward);
	EXPECT_EQ(800u, config.officerLieutenantColonelAward);
	EXPECT_EQ(1000u, config.officerColonelAward);
	EXPECT_EQ(1125u, config.officerHighColonelAward);
	EXPECT_EQ(1250u, config.officerBrigadierGeneralAward);
	EXPECT_EQ(1500u, config.officerMajorGeneralAward);
	EXPECT_EQ(1750u, config.officerLieutenantGeneralAward);
	EXPECT_EQ(2000u, config.officerGeneralAward);
	EXPECT_EQ(2500u, config.officerHighGeneralAward);
	EXPECT_EQ(3000u, config.officerSurfaceMarshalAward);
	EXPECT_EQ(5000u, config.gcwVictoryBudget);
	EXPECT_EQ(3000u, config.normalRaidBudget);
	EXPECT_EQ(12000u, config.signatureRaidBudget);
	EXPECT_EQ(200u, config.minimumMeaningfulContributionBasisPoints);
	EXPECT_EQ(2000u, config.maximumSupportBasisPoints);
}

TEST(EarnedFrsRewardConfigTest, RejectsNegativeOverflowFractionAndInconsistentValues) {
	for (const char* json : {
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"GcwVictoryBudget\":-1}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"GcwVictoryBudget\":2147483648}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"GcwVictoryBudget\":1.5}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"MinimumCombatLevel\":301,\"MaximumCombatLevel\":300}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"MinimumMeaningfulContributionBasisPoints\":2001,\"MaximumSupportBasisPoints\":2000}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"MaximumCombatLevel\":2147483647,\"XpPerCombatLevel\":2}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"OfficerWarrantOneAward\":100}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"OfficerHighGeneralAward\":6001}}}}"}) {
		conf::ConfigManager manager;
		ASSERT_TRUE(parse(manager, json));
		Config unchanged;
		unchanged.gcwVictoryBudget = 777;
		std::string error;
		EXPECT_FALSE(load(manager, unchanged, error));
		EXPECT_FALSE(error.empty());
		EXPECT_EQ(777u, unchanged.gcwVictoryBudget);
	}
}

TEST(EarnedFrsRewardConfigTest, ExactConfiguredListsQualifyOnlyReviewedEvidence) {
	conf::ConfigManager manager;
	ASSERT_TRUE(parse(manager,
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{"
			"\"ForceSocialGroups\":[\"reviewed_force\"],"
			"\"ForceTemplateOverrides\":[\"exact_force_target\"],"
			"\"EliteTemplateOverrides\":[\"exact_elite_target\"],"
			"\"BossTemplateOverrides\":[\"exact_boss_target\"]}}}}"));
	Config config;
	std::string error;
	ASSERT_TRUE(load(manager, config, error)) << error;
	EarnedFrsRewardPolicy::TargetEvidence exact;
	exact.templateName = "exact_force_target";
	EXPECT_TRUE(EarnedFrsRewardPolicy::classifyTarget(config, exact).forceCouncilTarget);
	exact.templateName = "exact_force_target_suffix";
	EXPECT_FALSE(EarnedFrsRewardPolicy::classifyTarget(config, exact).eligible);
	exact.templateName = "exact_boss_target";
	auto boss = EarnedFrsRewardPolicy::classifyTarget(config, exact);
	EXPECT_FALSE(boss.eligible);
	EXPECT_EQ(EarnedFrsRewardPolicy::TargetClass::VERIFIED_BOSS_OR_RARE_ENCOUNTER,
			boss.targetClass);
	exact.templateName.clear();
	exact.faction = 1;
	EXPECT_FALSE(EarnedFrsRewardPolicy::classifyTarget(config, exact).eligible);
	exact.faction = config.rebelFaction;
	EXPECT_TRUE(EarnedFrsRewardPolicy::classifyTarget(config, exact).eligible);
}

TEST(EarnedFrsRewardConfigTest, RejectsMalformedDuplicateAndOverlappingLists) {
	for (const char* json : {
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"ForceSocialGroups\":[\"force\",\"force\"]}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"ForceTemplateOverrides\":[\"Bad Name\"]}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"EliteTemplateOverrides\":[\"same_target\"],\"BossTemplateOverrides\":[\"same_target\"]}}}}",
			"{\"Core3\":{\"Jedi\":{\"EarnedFrsRewards\":{\"OfficerCaptainTemplates\":[\"same_officer\"],\"OfficerMajorTemplates\":[\"same_officer\"]}}}}"}) {
		conf::ConfigManager manager;
		ASSERT_TRUE(parse(manager, json));
		Config config;
		std::string error;
		EXPECT_FALSE(load(manager, config, error));
		EXPECT_FALSE(error.empty());
	}
}
