#include "gtest/gtest.h"

#include <iostream>
#include <string>

#include "server/zone/managers/jedi/PersonalJediTrialNotice.h"

using namespace PersonalJediTrialState;
using namespace PersonalJediTrialNotice;

Snapshot ready(uint8_t prefix) {
	Snapshot s;
	EXPECT_TRUE(initialize(s, 0x1234, Alignment::LIGHT));
	s.completedPrefix = prefix;
	s.currentTrial = prefix == 5 ? Trial::ASCENSION : static_cast<Trial>(prefix + 1);
	s.generation = 40 + prefix;
	return s;
}

Snapshot active(uint8_t prefix, Phase phase) {
	Snapshot s = ready(prefix);
	s.phase = phase;
	s.deadline = 999999;
	if (s.currentTrial == Trial::HUNTER) s.hunterProfile = 1;
	if (s.currentTrial == Trial::SIEGE) s.siegePositionMask = 7;
	if (phase == Phase::LOST_BRANCH || phase == Phase::LOST_GUARDIAN) s.lostBranch = 1;
	if (phase == Phase::ASCENSION_CHAMBER || phase == Phase::ASCENSION_ARTIFACT ||
			phase == Phase::ASCENSION_REFLECTION) s.guardianMask = 7;
	EXPECT_TRUE(validate(s));
	return s;
}

TEST(PersonalJediTrialNoticeTest, StatePolicy) {
	const char* names[] = {"Trial of the Blade", "Trial of the Hunter", "Trial of the Lost Jedi",
			"Trial of the Siege", "Trial of Ascension"};
	for (uint8_t prefix = 1; prefix <= 5; ++prefix) {
		Snapshot s = ready(prefix);
		if (prefix == 5) s.finalState = FinalState::AWAITING_SHRINE;
		EXPECT_TRUE(validate(s));
		Notice n = fromSnapshot(s);
		ASSERT_TRUE(n.kind == Kind::COMPLETION);
		ASSERT_TRUE(n.title.find(names[prefix - 1]) != std::string::npos);
		ASSERT_TRUE(n.title.find(std::to_string(prefix) + " of 5") != std::string::npos);
		ASSERT_TRUE(!n.text.empty());
		if (prefix == 2) { ASSERT_TRUE(n.text.find("Dathomir") != std::string::npos); }
		if (prefix == 5) { ASSERT_TRUE(n.text.find("confirm your Knight transition") != std::string::npos); }
	}

	Snapshot failed = ready(1);
	failed.generation = 52;
	failed.failure = FailureReason::SPAWN_FAILED;
	failed.retry = RetryState::CLEANUP_PENDING;
	ASSERT_TRUE(validate(failed));
	ASSERT_TRUE(fromSnapshot(failed).kind == Kind::NONE);
	failed.retry = RetryState::READY;
	ASSERT_TRUE(fromSnapshot(failed).kind == Kind::NONE);
	Snapshot lostFailure = ready(2);
	lostFailure.generation = 53;
	lostFailure.failure = FailureReason::ABANDONED;
	lostFailure.retry = RetryState::READY;
	ASSERT_TRUE(fromSnapshot(lostFailure).kind == Kind::NONE);

	Snapshot final = ready(5);
	final.finalState = FinalState::BEGUN;
	ASSERT_TRUE(fromSnapshot(final, false).kind == Kind::COMPLETION);
	final.finalState = FinalState::DONE;
	ASSERT_TRUE(fromSnapshot(final, false).kind == Kind::NONE);
	Notice knight = fromSnapshot(final, true);
	ASSERT_TRUE(knight.kind == Kind::KNIGHT);
	ASSERT_TRUE(knight.text.find("Universal FRS Trainer") != std::string::npos);

	struct PhaseCase { uint8_t prefix; Phase phase; const char* needle; } starts[] = {
		{0, Phase::BLADE_APPROACH, "Ancient Jedi Training Device"},
		{1, Phase::HUNTER_APPROACH, "Hunter Trial Marker"},
		{2, Phase::LOST_SEARCH, "Discarded Jedi Field Journal"},
		{3, Phase::SIEGE_DEPLOYMENT, "Siege Defense Uplink"},
		{4, Phase::ASCENSION_APPROACH, "Ascension Bunker Locator"}
	};
	for (const auto& c : starts) {
		Notice n = fromSnapshot(active(c.prefix, c.phase));
		ASSERT_TRUE(n.kind == Kind::START);
		ASSERT_TRUE(n.text.find("Personal Jedi Trial waypoint") != std::string::npos);
		ASSERT_TRUE(n.text.find(c.needle) != std::string::npos);
	}
	PhaseCase suppressed[] = {
		{0, Phase::BLADE_TECHNIQUE, ""}, {0, Phase::BLADE_CONTROL, ""},
		{0, Phase::BLADE_ENDURANCE, ""}, {0, Phase::BLADE_BATTLEMASTER, ""},
		{1, Phase::HUNTER_WARNING, ""}, {1, Phase::HUNTER_MIXED, ""},
		{1, Phase::HUNTER_DROIDS, ""}, {1, Phase::HUNTER_HEAVY, ""},
		{1, Phase::HUNTER_PAUSE, ""}, {1, Phase::HUNTER_ELITE, ""},
		{2, Phase::LOST_CAMP, ""}, {2, Phase::LOST_RUIN, ""},
		{2, Phase::LOST_DIALOGUE, ""}, {2, Phase::LOST_BRANCH, ""},
		{2, Phase::LOST_GUARDIAN, ""}, {3, Phase::SIEGE_ASSAULT, ""},
		{3, Phase::SIEGE_HEAVY, ""}, {3, Phase::SIEGE_BREACH, ""},
		{3, Phase::SIEGE_COMMANDER, ""}, {4, Phase::ASCENSION_GUARDIANS, ""},
		{4, Phase::ASCENSION_CHAMBER, ""}, {4, Phase::ASCENSION_ARTIFACT, ""},
		{4, Phase::ASCENSION_REFLECTION, ""}
	};
	for (const auto& c : suppressed)
		ASSERT_TRUE(fromSnapshot(active(c.prefix, c.phase)).kind == Kind::NONE);

	Snapshot routine = active(0, Phase::BLADE_BATTLEMASTER);
	ASSERT_TRUE(fromSnapshot(routine).kind == Kind::NONE);
	routine.bossActionMask = 1;
	ASSERT_TRUE(validate(routine));
	ASSERT_TRUE(fromSnapshot(routine).kind == Kind::NONE);
	Snapshot start = active(0, Phase::BLADE_APPROACH);
	Notice first = fromSnapshot(start);
	Snapshot stale = start;
	++stale.generation;
	ASSERT_TRUE(!stillMatches(first, stale));
	Snapshot foreignOwner = start;
	foreignOwner.ownerID++;
	ASSERT_TRUE(!stillMatches(first, foreignOwner));
	Snapshot futurePhase = start;
	futurePhase.phase = Phase::BLADE_CONTROL;
	futurePhase.bossActionMask = 0;
	ASSERT_TRUE(!stillMatches(first, futurePhase));
	Snapshot completed = ready(1);
	Notice completion = fromSnapshot(completed);
	ASSERT_TRUE(!stillMatches(completion, active(1, Phase::HUNTER_APPROACH)));
	ASSERT_TRUE(deliveryAction(first, start, "", false, false, 0) == DeliveryAction::SUPPRESS);
	ASSERT_TRUE(deliveryAction(first, start, "", true, true, 2) == DeliveryAction::RETRY_LOADING);
	ASSERT_TRUE(deliveryAction(first, start, "", true, true, 0) == DeliveryAction::SUPPRESS);
	ASSERT_TRUE(deliveryAction(first, start, first.key, true, false, 0) == DeliveryAction::SUPPRESS);
	ASSERT_TRUE(deliveryAction(first, start, "", true, false, 0) == DeliveryAction::DELIVER);
	ASSERT_TRUE(deliveryAction(first, stale, "", true, false, 0) == DeliveryAction::SUPPRESS);
	ASSERT_TRUE(deliveryAction(first, foreignOwner, "", true, false, 0) == DeliveryAction::SUPPRESS);

}

TEST(PersonalJediTrialNoticeTest, CompletionRequiresCurrentOwnersOkResponse) {
	const Snapshot current = ready(2);
	const Notice notice = fromSnapshot(current);
	const std::string before = encode(current);
	EXPECT_EQ("Trial 3 begins at a Force Shrine on Dathomir. Travel there, kneel, and meditate.", notice.text);
	EXPECT_TRUE(mayAcknowledge(notice, current, current.ownerID, 0));
	EXPECT_FALSE(mayAcknowledge(notice, current, current.ownerID, 1));
	EXPECT_FALSE(mayAcknowledge(notice, current, current.ownerID, 2));
	EXPECT_FALSE(mayAcknowledge(notice, current, current.ownerID + 1, 0));
	EXPECT_FALSE(mayAcknowledge(notice, current, 0, 0));
	Snapshot stale = current;
	++stale.generation;
	EXPECT_FALSE(mayAcknowledge(notice, stale, current.ownerID, 0));
	EXPECT_FALSE(mayAcknowledge(notice, active(2, Phase::LOST_SEARCH), current.ownerID, 0));
	EXPECT_FALSE(mayAcknowledge(Notice{}, current, current.ownerID, 0));
	EXPECT_EQ(before, encode(current));
}

TEST(PersonalJediTrialNoticeTest, LegacySentMarkerDoesNotAcknowledgeAndReconnectRetries) {
	const Snapshot current = ready(2);
	const Notice notice = fromSnapshot(current);
	EXPECT_STRNE("trialNoticeSeen", ACKNOWLEDGED_KEY);
	std::string acknowledged;
	// Sending, cancelling, and losing the connection leave this value untouched.
	for (int attempt = 0; attempt < 3; ++attempt) {
		EXPECT_EQ(DeliveryAction::DELIVER, deliveryAction(notice, current, acknowledged, true, false, 0));
		EXPECT_FALSE(mayAcknowledge(notice, current, current.ownerID, 1));
		EXPECT_EQ(DeliveryAction::SUPPRESS, deliveryAction(notice, current, acknowledged, false, false, 0));
		EXPECT_EQ(DeliveryAction::RETRY_LOADING, deliveryAction(notice, current, acknowledged, true, true, 30));
	}
	ASSERT_TRUE(mayAcknowledge(notice, current, current.ownerID, 0));
	acknowledged = notice.key;
	EXPECT_EQ(DeliveryAction::SUPPRESS, deliveryAction(notice, current, acknowledged, true, false, 0));
	const Snapshot next = ready(3);
	EXPECT_EQ(DeliveryAction::DELIVER, deliveryAction(fromSnapshot(next), next, acknowledged, true, false, 0));
}
