#include "gtest/gtest.h"
#include "server/zone/managers/frs/EarnedFrsGcwJournal.h"
#include "server/zone/managers/frs/EarnedFrsRewardPolicy.h"
#include "server/zone/managers/frs/EarnedFrsEventRegistry.h"

using namespace EarnedFrsEvents;

namespace EarnedFrsEvents {
bool gcwReceiptAllowsPreparation(const std::string& existing,
		const std::string& site, uint64_t eventID, uint32_t xp);
}

TEST(EarnedFrsGcwJournalTest, TwoSitesRetainOfflineObligationsAndMonotonicIdentity) {
	GcwJournal journal; uint64_t first = 0, second = 0;
	ASSERT_TRUE(beginGcwJournalEvent(journal, "corellia_agrilat", first));
	ASSERT_TRUE(completeGcwJournalEvent(journal, "corellia_agrilat", first, 1,
			{{101, 2500, false}, {102, 1250, false}}));
	ASSERT_TRUE(beginGcwJournalEvent(journal, "naboo_southern", second));
	EXPECT_GT(second, first);
	ASSERT_TRUE(completeGcwJournalEvent(journal, "naboo_southern", second, 2,
			{{102, 1000, false}, {103, 2000, false}}));

	const std::string frozen = encodeGcwJournal(journal);
	GcwJournal reopened;
	ASSERT_TRUE(decodeGcwJournal(frozen, reopened));
	EXPECT_EQ(frozen, encodeGcwJournal(reopened));
	ASSERT_TRUE(markGcwObligationPaid(reopened, "naboo_southern", second, 103));
	ASSERT_TRUE(markGcwObligationPaid(reopened, "corellia_agrilat", first, 101));

	GcwJournal twice;
	ASSERT_TRUE(decodeGcwJournal(encodeGcwJournal(reopened), twice));
	EXPECT_FALSE(beginGcwJournalEvent(twice, "not_a_configured_site", second));
	EXPECT_FALSE(completeGcwJournalEvent(twice, "corellia_agrilat", first, 1,
			{{101, 2500, false}}));
}

TEST(EarnedFrsGcwJournalTest, RejectsReplayCorruptionAndOverflow) {
	GcwJournal journal; uint64_t eventID = 0;
	ASSERT_TRUE(beginGcwJournalEvent(journal, "endor", eventID));
	EXPECT_FALSE(beginGcwJournalEvent(journal, "endor", eventID));
	ASSERT_TRUE(cancelGcwJournalEvent(journal, "endor", eventID));
	EXPECT_FALSE(cancelGcwJournalEvent(journal, "endor", eventID));
	GcwJournal decoded;
	EXPECT_FALSE(decodeGcwJournal("G1\nN 18446744073709551616\n", decoded));
	EXPECT_FALSE(decodeGcwJournal("G1\nN 2\nT foreign 1\n", decoded));
	EXPECT_FALSE(decodeGcwJournal("G1\nN 2\nE endor 1 C 1 1\n", decoded));
	EXPECT_FALSE(decodeGcwJournal("G1\nN 2\nE endor 1 C 1 1\nO 7 2147483648 0\n", decoded));
	journal = {}; ASSERT_TRUE(beginGcwJournalEvent(journal, "endor", eventID));
	EXPECT_FALSE(completeGcwJournalEvent(journal, "endor", eventID, 1,
			{{7, MAX_GCW_OBLIGATION_XP + 1U, false}}));
}

TEST(EarnedFrsGcwJournalTest, MaximumValidShapeCanonicalRoundTrip) {
	GcwJournal journal;
	journal.nextEventID = 65;
	for (uint64_t eventID = 1; eventID <= 64; ++eventID) {
		GcwJournalEvent event;
		event.site = "corellia_agrilat";
		event.eventID = eventID;
		event.state = GcwJournalState::COMPLETED;
		event.winner = static_cast<uint8_t>((eventID % 2) + 1);
		for (uint64_t player = 1; player <= 256; ++player)
			event.obligations.push_back({eventID * 1000 + player,
					MAX_GCW_OBLIGATION_XP, (player % 2) == 0});
		journal.events.push_back(event);
	}
	const std::string encoded = encodeGcwJournal(journal);
	ASSERT_FALSE(encoded.empty());
	GcwJournal decoded;
	ASSERT_TRUE(decodeGcwJournal(encoded, decoded));
	EXPECT_EQ(encoded, encodeGcwJournal(decoded));
}

TEST(EarnedFrsGcwJournalTest, NpcOnlyVictoryCompletesWithoutPlayerAward) {
	GcwJournal journal; uint64_t eventID = 0;
	ASSERT_TRUE(beginGcwJournalEvent(journal, "rori_eastern", eventID));
	ASSERT_TRUE(completeGcwJournalEvent(journal, "rori_eastern", eventID, 1, {}));
	EXPECT_TRUE(journal.events.empty());
	EXPECT_EQ(eventID, journal.tombstones["rori_eastern"]);
}

TEST(EarnedFrsGcwJournalTest, FrozenObligationIgnoresLaterConfiguredBudget) {
	GcwJournal journal; uint64_t eventID = 0;
	ASSERT_TRUE(beginGcwJournalEvent(journal, "talus_rebel", eventID));
	ASSERT_TRUE(completeGcwJournalEvent(journal, "talus_rebel", eventID, 1,
			{{9001, 4321, false}}));
	GcwJournal reopened;
	ASSERT_TRUE(decodeGcwJournal(encodeGcwJournal(journal), reopened));
	EarnedFrsRewardPolicy::Config changed;
	changed.gcwVictoryBudget = 9999;
	EXPECT_EQ(9999u, EarnedFrsRewardPolicy::eventBudget(changed,
			EarnedFrsRewardPolicy::EventKind::GCW_VICTORY));
	ASSERT_EQ(1u, reopened.events.size());
	EXPECT_EQ(4321u, reopened.events[0].obligations[0].xp);
}

TEST(EarnedFrsGcwContributionLedgerTest, ConsumesActorOnceAndKeepsTargetFaction) {
	GcwContributionLedger ledger;
	ASSERT_TRUE(ledger.registerActor(10, Faction::IMPERIAL));
	ASSERT_TRUE(ledger.registerActor(11, Faction::REBEL));
	ASSERT_TRUE(ledger.recordActor(10, {{100, 40, 700}}, false));
	EXPECT_FALSE(ledger.recordActor(10, {{100, 4000, 900}}, false));
	ASSERT_TRUE(ledger.recordActor(11, {{200, 60, 800}}, false));
	std::vector<GcwContribution> winner;
	ASSERT_TRUE(ledger.contributionsForWinner(Faction::REBEL, winner));
	ASSERT_EQ(1u, winner.size());
	EXPECT_EQ(100u, winner[0].playerID);
	EXPECT_EQ(40u, winner[0].damage);
	EXPECT_EQ(700u, winner[0].lastActionMillis);
	ASSERT_TRUE(ledger.contributionsForWinner(Faction::IMPERIAL, winner));
	ASSERT_EQ(1u, winner.size());
	EXPECT_EQ(200u, winner[0].playerID);
}

TEST(EarnedFrsGcwContributionLedgerTest, FailsClosedOnTaintTimestampAndBounds) {
	GcwContributionLedger tainted;
	ASSERT_TRUE(tainted.registerActor(1, Faction::IMPERIAL));
	EXPECT_FALSE(tainted.recordActor(1, {{7, 1, 10}}, true));
	std::vector<GcwContribution> rows;
	EXPECT_TRUE(tainted.contributionsForWinner(Faction::REBEL, rows));
	EXPECT_TRUE(rows.empty());

	GcwContributionLedger invalidTime;
	ASSERT_TRUE(invalidTime.registerActor(2, Faction::IMPERIAL));
	EXPECT_FALSE(invalidTime.recordActor(2, {{7, 1, 0}}, false));

	GcwContributionLedger actors;
	for (uint64_t actor = 1; actor <= GcwContributionLedger::MAX_ACTORS; ++actor)
		ASSERT_TRUE(actors.registerActor(actor, Faction::REBEL));
	EXPECT_FALSE(actors.registerActor(GcwContributionLedger::MAX_ACTORS + 1,
			Faction::REBEL));

	GcwContributionLedger players;
	ASSERT_TRUE(players.registerActor(1, Faction::IMPERIAL));
	std::vector<GcwContribution> maximum;
	for (uint64_t player = 1; player <= GcwContributionLedger::MAX_PLAYERS; ++player)
		maximum.push_back({player, 1, 100});
	ASSERT_TRUE(players.recordActor(1, maximum, false));
	ASSERT_TRUE(players.registerActor(2, Faction::IMPERIAL));
	EXPECT_FALSE(players.recordActor(2,
			{{GcwContributionLedger::MAX_PLAYERS + 1, 1, 100}}, false));
}

TEST(EarnedFrsGcwContributionLedgerTest, ActualActionTimestampExpiresWithoutCaptureRefresh) {
	EXPECT_TRUE(gcwActionRecent(700000, 100000));
	EXPECT_FALSE(gcwActionRecent(700001, 100000));
	EXPECT_FALSE(gcwActionRecent(100000, 100001));
	EXPECT_FALSE(gcwActionRecent(100000, 0));
}

TEST(EarnedFrsGcwContributionLedgerTest, PaidReceiptNeverBlocksOlderSiteObligation) {
	EXPECT_TRUE(gcwReceiptAllowsPreparation("", "talus_rebel", 7, 4321));
	EXPECT_TRUE(gcwReceiptAllowsPreparation("1;talus_rebel;7;4321;R",
			"talus_rebel", 7, 4321));
	EXPECT_TRUE(gcwReceiptAllowsPreparation("1;corellia_agrilat;99;5000;P",
			"talus_rebel", 7, 4321));
	EXPECT_FALSE(gcwReceiptAllowsPreparation("1;corellia_agrilat;99;5000;R",
			"talus_rebel", 7, 4321));
	EXPECT_FALSE(gcwReceiptAllowsPreparation("corrupt", "talus_rebel", 7, 4321));
}

TEST(EarnedFrsGcwJournalTest, PlayerBonusIgnoresArmiesButKeepsIneligibleHumanDenominator) {
	using namespace EarnedFrsRewardPolicy;
	Config config; std::vector<Participation> humans(3);
	for (size_t i = 0; i < humans.size(); ++i) {
		humans[i].actorID = 100 + i; humans[i].currentFightDamage = 100;
		humans[i].ownerHasCurrentAction = true; humans[i].sameZoneAndCell = true;
		humans[i].nearbyAliveOnline = true; humans[i].eligibleEarnedMember = true;
		humans[i].opposingCouncil = i < 2;
	}
	// Autonomous army damage is intentionally absent from the trusted player
	// evidence vector; the losing human remains and consumes one-third.
	auto awards = apportion(config, {EventKind::GCW_VICTORY, 77}, 5000, humans);
	ASSERT_EQ(size_t(2), awards.size());
	EXPECT_EQ(uint32_t(1666), awards[0].xp);
	EXPECT_EQ(uint32_t(1666), awards[1].xp);
}
