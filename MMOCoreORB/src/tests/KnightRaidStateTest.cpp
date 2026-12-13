#include "gtest/gtest.h"

#include <climits>

#include "server/zone/managers/frs/KnightRaidState.h"

using namespace KnightRaids;

namespace {

constexpr uint32_t NORMAL_BUDGET = 3000;
constexpr uint32_t SIGNATURE_BUDGET = 12000;

Snapshot initial(uint64_t owner = 77, uint64_t next = 1000) {
	Snapshot snapshot;
	snapshot.ownerID = owner;
	snapshot.nextAppointment = next;
	return snapshot;
}

void runVictory(Snapshot& snapshot, uint64_t now) {
	ASSERT_EQ(ApplyCode::UPDATED, beginWarning(snapshot, snapshot.ownerID, now, 100, 30));
	const uint64_t generation = snapshot.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			armRaid(snapshot, snapshot.ownerID, generation, now + 100, 500));
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(snapshot, snapshot.ownerID, generation, Termination::VICTORY,
					NORMAL_BUDGET));
	ASSERT_EQ(ApplyCode::UPDATED,
			completeCleanup(snapshot, snapshot.ownerID, generation, now + 2, 1000, 50));
	// These transition tests model the durable reward consumer ACK between raids.
	snapshot.pendingRewardGeneration = 0;
	snapshot.pendingRewardBudget = 0;
	snapshot.pendingRewardKey.clear();
}

} // namespace

TEST(KnightRaidStateTest, StrictCodecRejectsFutureCorruptAndNonCanonicalState) {
	Snapshot snapshot = initial();
	const std::string encoded = encode(snapshot);
	ASSERT_FALSE(encoded.empty());
	Snapshot decoded;
	EXPECT_TRUE(decode(encoded, decoded));
	EXPECT_EQ(encoded, encode(decoded));
	EXPECT_FALSE(decode("4;77;0;0;1;0;1000;0;0;0;0;0", decoded));
	EXPECT_FALSE(decode(encoded + ";", decoded));
	EXPECT_FALSE(decode("2;077;0;0;1;0;1000;0;0;0;0;0", decoded));
	Snapshot impossible = snapshot;
	impossible.kind = Kind::SIGNATURE;
	EXPECT_FALSE(validate(impossible));
}

TEST(KnightRaidStateTest, FourNormalVictoriesScheduleSignatureOnlyNextAppointment) {
	Snapshot snapshot = initial();
	for (int win = 1; win <= 4; ++win) {
		const uint64_t due = snapshot.nextAppointment;
		runVictory(snapshot, due);
		EXPECT_EQ(win, snapshot.normalWins);
		EXPECT_EQ(Phase::BETWEEN, snapshot.phase);
		EXPECT_EQ(win == 4 ? Kind::SIGNATURE : Kind::NORMAL, snapshot.kind);
	}
	EXPECT_EQ(ApplyCode::STALE,
			beginWarning(snapshot, snapshot.ownerID, snapshot.nextAppointment - 1, 100, 30));
	EXPECT_EQ(ApplyCode::UPDATED,
			beginWarning(snapshot, snapshot.ownerID, snapshot.nextAppointment, 100, 30));
	EXPECT_EQ(Kind::SIGNATURE, snapshot.kind);
}

TEST(KnightRaidStateTest, SignatureVictoryOrPlayerFailureResetsCycle) {
	Snapshot signature = initial();
	for (int win = 0; win < 4; ++win)
		runVictory(signature, signature.nextAppointment);
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(signature, signature.ownerID, signature.nextAppointment, 100, 30));
	const uint64_t signatureGeneration = signature.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			armRaid(signature, signature.ownerID, signatureGeneration,
					signature.warningDeadline, 500));
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(signature, signature.ownerID, signatureGeneration,
					Termination::VICTORY, SIGNATURE_BUDGET));
	ASSERT_EQ(ApplyCode::UPDATED,
			completeCleanup(signature, signature.ownerID, signatureGeneration,
					50000, 1000, 50));
	EXPECT_EQ(0, signature.normalWins);
	EXPECT_EQ(Kind::NORMAL, signature.kind);

	Snapshot failed = initial(88, 2000);
	runVictory(failed, failed.nextAppointment);
	ASSERT_EQ(1, failed.normalWins);
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(failed, failed.ownerID, failed.nextAppointment, 100, 30));
	const uint64_t generation = failed.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			armRaid(failed, failed.ownerID, generation, failed.warningDeadline, 500));
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(failed, failed.ownerID, generation,
					Termination::OWNER_DEFEATED, 0));
	ASSERT_EQ(ApplyCode::UPDATED,
			completeCleanup(failed, failed.ownerID, generation, 90000, 1000, 50));
	EXPECT_EQ(0, failed.normalWins);
}

TEST(KnightRaidStateTest, UnsafeWarningPreservesStreakAndUsesBoundedRetry) {
	Snapshot snapshot = initial();
	runVictory(snapshot, snapshot.nextAppointment);
	const uint64_t due = snapshot.nextAppointment;
	ASSERT_EQ(ApplyCode::UPDATED, beginWarning(snapshot, snapshot.ownerID, due, 100, 30));
	const uint64_t generation = snapshot.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(snapshot, snapshot.ownerID, generation,
					Termination::UNSAFE_WARNING, 0));
	ASSERT_EQ(ApplyCode::UPDATED,
			completeCleanup(snapshot, snapshot.ownerID, generation, due + 1, 1000, 50));
	EXPECT_EQ(1, snapshot.normalWins);
	EXPECT_EQ(due + 51, snapshot.nextAppointment);
}

TEST(KnightRaidStateTest, RestartPreservesEarnedStreakButConsumesInFlightGeneration) {
	Snapshot snapshot = initial();
	runVictory(snapshot, snapshot.nextAppointment);
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(snapshot, snapshot.ownerID, snapshot.nextAppointment, 100, 30));
	const uint64_t generation = snapshot.generation;
	EXPECT_EQ(ApplyCode::UPDATED,
			recoverAfterRestart(snapshot, snapshot.ownerID, 100000, 5000));
	EXPECT_EQ(1, snapshot.normalWins);
	EXPECT_EQ(generation, snapshot.lastResolvedGeneration);
	EXPECT_EQ(105000, snapshot.nextAppointment);
	EXPECT_EQ(ApplyCode::DUPLICATE,
			recoverAfterRestart(snapshot, snapshot.ownerID, 100001, 5000));
}

TEST(KnightRaidStateTest, CompletionIsGenerationBoundAndDuplicateSafe) {
	Snapshot snapshot = initial();
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(snapshot, snapshot.ownerID, snapshot.nextAppointment, 100, 30));
	const uint64_t generation = snapshot.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			armRaid(snapshot, snapshot.ownerID, generation, snapshot.warningDeadline, 500));
	EXPECT_EQ(ApplyCode::STALE,
			beginCleanup(snapshot, snapshot.ownerID, generation + 1,
					Termination::VICTORY, NORMAL_BUDGET));
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(snapshot, snapshot.ownerID, generation,
					Termination::VICTORY, NORMAL_BUDGET));
	EXPECT_EQ(ApplyCode::DUPLICATE,
			beginCleanup(snapshot, snapshot.ownerID, generation,
					Termination::VICTORY, NORMAL_BUDGET));
	ASSERT_EQ(ApplyCode::UPDATED,
			completeCleanup(snapshot, snapshot.ownerID, generation, 10000, 1000, 50));
	EXPECT_EQ(ApplyCode::DUPLICATE,
			completeCleanup(snapshot, snapshot.ownerID, generation, 10001, 1000, 50));
}

TEST(KnightRaidStateTest, WarningArmsAtArrivalAndWithinBoundedLateWindow) {
	Snapshot snapshot = initial();
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(snapshot, snapshot.ownerID, snapshot.nextAppointment, 100, 30));
	const uint64_t generation = snapshot.generation;
	EXPECT_EQ(ApplyCode::STALE,
			armRaid(snapshot, snapshot.ownerID, generation,
					snapshot.warningDeadline - 1, 500));
	EXPECT_EQ(ApplyCode::UPDATED,
			armRaid(snapshot, snapshot.ownerID, generation,
					snapshot.warningDeadline + 20, 500));

	Snapshot expired = initial(88, 2000);
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(expired, expired.ownerID, expired.nextAppointment, 100, 30));
	EXPECT_EQ(ApplyCode::STALE,
			armRaid(expired, expired.ownerID, expired.generation,
					expired.warningExpiry + 1, 500));
}

TEST(KnightRaidStateTest, FailedCleanupTimeValidationDoesNotMutateStreak) {
	Snapshot snapshot = initial();
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(snapshot, snapshot.ownerID, snapshot.nextAppointment, 100, 30));
	const uint64_t generation = snapshot.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			armRaid(snapshot, snapshot.ownerID, generation, snapshot.warningDeadline, 500));
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(snapshot, snapshot.ownerID, generation, Termination::VICTORY,
					NORMAL_BUDGET));
	const std::string before = encode(snapshot);
	EXPECT_EQ(ApplyCode::INVALID,
			completeCleanup(snapshot, snapshot.ownerID, generation, ULLONG_MAX - 1, 100, 50));
	EXPECT_EQ(before, encode(snapshot));
	EXPECT_EQ(0, snapshot.normalWins);
}

TEST(KnightRaidStateTest, RestartReconcilesAlreadyRecordedOutcomeAfterCleanup) {
	Snapshot snapshot = initial();
	runVictory(snapshot, snapshot.nextAppointment);
	ASSERT_EQ(1, snapshot.normalWins);
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(snapshot, snapshot.ownerID, snapshot.nextAppointment, 100, 30));
	const uint64_t generation = snapshot.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			armRaid(snapshot, snapshot.ownerID, generation,
					snapshot.warningDeadline, 500));
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(snapshot, snapshot.ownerID, generation, Termination::VICTORY,
					NORMAL_BUDGET));
	ASSERT_EQ(ApplyCode::UPDATED,
			recoverAfterRestart(snapshot, snapshot.ownerID, 100000, 5000));
	EXPECT_EQ(2, snapshot.normalWins);
	EXPECT_EQ(Phase::BETWEEN, snapshot.phase);
	EXPECT_EQ(generation, snapshot.lastResolvedGeneration);
	EXPECT_EQ(105000u, snapshot.nextAppointment);

	Snapshot failed = initial(91, 2000);
	runVictory(failed, failed.nextAppointment);
	ASSERT_EQ(ApplyCode::UPDATED,
			beginWarning(failed, failed.ownerID, failed.nextAppointment, 100, 30));
	ASSERT_EQ(ApplyCode::UPDATED,
			armRaid(failed, failed.ownerID, failed.generation,
					failed.warningDeadline, 500));
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(failed, failed.ownerID, failed.generation,
					Termination::ACTIVE_LOGOUT, 0));
	ASSERT_EQ(ApplyCode::UPDATED,
			recoverAfterRestart(failed, failed.ownerID, 200000, 5000));
	EXPECT_EQ(0, failed.normalWins);
}


TEST(KnightRaidStateTest, VictoryPersistsGenerationScopedRewardIntentBeforeBetween) {
	Snapshot value = initial(7, 100);
	ASSERT_EQ(ApplyCode::UPDATED, beginWarning(value, 7, 100, 10, 10));
	ASSERT_EQ(ApplyCode::UPDATED, armRaid(value, 7, value.generation, 110, 20));
	const uint64_t generation = value.generation;
	ASSERT_EQ(ApplyCode::UPDATED, beginCleanup(value, 7, generation,
			Termination::VICTORY, NORMAL_BUDGET));
	ASSERT_EQ(ApplyCode::UPDATED, completeCleanup(value, 7, generation, 130, 50, 5));
	ASSERT_EQ(Phase::BETWEEN, value.phase);
	EXPECT_EQ(generation, value.pendingRewardGeneration);
	EXPECT_EQ(Kind::NORMAL, value.pendingRewardKind);
	EXPECT_EQ(NORMAL_BUDGET, value.pendingRewardBudget);
	EXPECT_EQ(rewardKey(7, generation, Kind::NORMAL), value.pendingRewardKey);
	Snapshot decoded;
	EXPECT_TRUE(decode(encode(value), decoded));
	EXPECT_EQ(value.pendingRewardKey, decoded.pendingRewardKey);
}

TEST(KnightRaidStateTest, PendingRewardBlocksNextAppointmentWithoutMutation) {
	Snapshot value = initial(17, 100);
	ASSERT_EQ(ApplyCode::UPDATED, beginWarning(value, 17, 100, 10, 10));
	ASSERT_EQ(ApplyCode::UPDATED, armRaid(value, 17, value.generation, 110, 20));
	const uint64_t generation = value.generation;
	ASSERT_EQ(ApplyCode::UPDATED,
			beginCleanup(value, 17, generation, Termination::VICTORY, NORMAL_BUDGET));
	ASSERT_EQ(ApplyCode::UPDATED,
			completeCleanup(value, 17, generation, 130, 50, 5));
	const std::string before = encode(value);
	ASSERT_FALSE(before.empty());
	EXPECT_EQ(ApplyCode::STALE,
			beginWarning(value, 17, value.nextAppointment, 10, 10));
	EXPECT_EQ(before, encode(value));
	value.pendingRewardGeneration = 0;
	value.pendingRewardBudget = 0;
	value.pendingRewardKey.clear();
	EXPECT_EQ(ApplyCode::UPDATED,
			beginWarning(value, 17, value.nextAppointment, 10, 10));
}

TEST(KnightRaidStateTest, FrozenVictoryBudgetSurvivesRestartAndLaterConfigChange) {
	Snapshot value = initial(27, 100);
	ASSERT_EQ(ApplyCode::UPDATED, beginWarning(value, 27, 100, 10, 10));
	ASSERT_EQ(ApplyCode::UPDATED, armRaid(value, 27, value.generation, 110, 20));
	const uint64_t generation = value.generation;
	ASSERT_EQ(ApplyCode::UPDATED, beginCleanup(value, 27, generation,
			Termination::VICTORY, 4321));
	Snapshot reopened;
	ASSERT_TRUE(decode(encode(value), reopened));
	// A hypothetical live configuration change to 9999 is deliberately absent
	// from cleanup: the durable event amount remains authoritative.
	ASSERT_EQ(ApplyCode::UPDATED,
			recoverAfterRestart(reopened, 27, 1000, 500));
	EXPECT_EQ(4321u, reopened.pendingRewardBudget);
	EXPECT_EQ(generation, reopened.pendingRewardGeneration);
}
