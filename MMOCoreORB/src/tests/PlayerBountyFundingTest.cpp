#include "gtest/gtest.h"
#include "server/zone/managers/mission/PlayerBountyFundingPolicy.h"
#include "server/zone/managers/mission/PlayerBountyEligibility.h"
#include "server/zone/objects/player/variables/Ability.h"
#include <limits>
#include <vector>

using namespace PlayerBountyFundingPolicy;

namespace {
PlayerObject* bountyGhost(uint32 account, int level) {
	// Isolated-process fixture: keep ghosts alive to avoid unrelated persistence
	// work during teardown, as with the existing staff-access fixtures.
	static auto* retained = new std::vector<Reference<PlayerObject*>>();
	Reference<PlayerObject*> ghost = new PlayerObject();
	ghost->setAccountID(account);
	ghost->setAdminLevel(level);
	if (level > 0) ghost->addAbility(new Ability("admin"), false);
	retained->push_back(ghost);
	return ghost;
}
}

TEST(PlayerBountyFunding, AdminTargetsAndPayersUseNormalAccountEligibility) {
	for (int payerLevel : {0, 1, 6, 7, 15}) {
		for (int targetLevel : {0, 1, 6, 7, 15}) {
			auto payer = bountyGhost(101, payerLevel);
			auto target = bountyGhost(102, targetLevel);
			ASSERT_EQ(payerLevel > 0, payer->hasGodMode());
			ASSERT_EQ(targetLevel > 0, target->hasGodMode());
			EXPECT_TRUE(eligiblePlayerBountyAccounts(payer, target));
			EXPECT_TRUE(eligiblePlayerBountyAccounts(target, payer));
		}
	}
}

TEST(PlayerBountyFunding, AdminStatusCannotBypassSameAccountOrMissingPlayerChecks) {
	auto payer = bountyGhost(101, 15);
	auto alt = bountyGhost(101, 1);
	EXPECT_FALSE(eligiblePlayerBountyAccounts(payer, payer));
	EXPECT_FALSE(eligiblePlayerBountyAccounts(payer, alt));
	EXPECT_FALSE(eligiblePlayerBountyAccounts(nullptr, alt));
	EXPECT_FALSE(eligiblePlayerBountyAccounts(payer, nullptr));
	EXPECT_FALSE(eligiblePlayerBountyAccounts(nullptr, nullptr));
}

TEST(PlayerBountyFunding, RevengeRejectsSaturatedTargetsBeforeCharging) {
	EXPECT_TRUE(canFundRevenge(0, 60000, 20000, 30000));
	EXPECT_FALSE(canFundRevenge(9, 950000, 50000, 0));
	EXPECT_FALSE(canFundRevenge(0, 950000, 50000, 0));
	EXPECT_FALSE(canFundRevenge(0, 60000, 20000, 29999));
	EXPECT_FALSE(canFundRevenge(0, 60000, -1, 50001));
}

TEST(PlayerBountyFunding, AcceptsBoundedWholeCreditAmounts) {
	int value = 0;
	EXPECT_TRUE(parseAmount("50000", value)); EXPECT_EQ(50000, value);
	EXPECT_TRUE(parseAmount("950000", value)); EXPECT_EQ(950000, value);
	EXPECT_TRUE(parseAmount("075000", value)); EXPECT_EQ(75000, value);
}
TEST(PlayerBountyFunding, RejectsMalformedAndOverflowAmounts) {
	for (const char* value : {"", "-50000", "+50000", "50000.0", "5e4", "50,000", "49999", "950001", "9999999999999999999999999999", "50000x"}) {
		int amount = 17;
		EXPECT_FALSE(parseAmount(value, amount)) << value;
		EXPECT_EQ(17, amount);
	}
}
TEST(PlayerBountyFunding, CombinesBankAndCashWithoutOverdraft) {
	EXPECT_TRUE(canFund(50000, 60000, 20000, 30000));
	EXPECT_TRUE(canFund(50000, 60000, 50000, 0));
	EXPECT_TRUE(canFund(50000, 60000, 0, 50000));
	EXPECT_FALSE(canFund(50000, 60000, 20000, 29999));
	EXPECT_FALSE(canFund(50000, 60000, -1, 50001));
	EXPECT_TRUE(canFund(50000, 60000, std::numeric_limits<std::int64_t>::max(), 1));
}
TEST(PlayerBountyFunding, RejectsChargesThatCannotIncreasePayoutFully) {
	EXPECT_TRUE(canFund(50000, 900000, 50000, 0));
	EXPECT_FALSE(canFund(50000, 900001, 50000, 0));
	EXPECT_FALSE(canFund(50000, 950000, 50000, 0));
	EXPECT_FALSE(canFund(0, 60000, 50000, 0));
	EXPECT_FALSE(canFund(-1, 60000, 50000, 0));
}
