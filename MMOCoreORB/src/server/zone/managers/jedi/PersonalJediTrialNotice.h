#pragma once

#include <cstdint>
#include <string>

#include "PersonalJediTrialState.h"

namespace PersonalJediTrialNotice {

using PersonalJediTrialState::FailureReason;
using PersonalJediTrialState::FinalState;
using PersonalJediTrialState::Phase;
using PersonalJediTrialState::Snapshot;
using PersonalJediTrialState::Trial;

enum class Kind : uint8_t { NONE = 0, START, OBJECTIVE, FAILURE, COMPLETION, KNIGHT };
enum class DeliveryAction : uint8_t { SUPPRESS = 0, RETRY_LOADING, DELIVER };

// Legacy trialNoticeSeen recorded transmission, not a player's response.
// Keep that data untouched; only this new key proves acknowledgement.
constexpr const char* ACKNOWLEDGED_KEY = "trialNoticeAcknowledgedV2";

struct Notice {
	Kind kind = Kind::NONE;
	uint64_t ownerID = 0;
	uint64_t generation = 0;
	Trial trial = Trial::NONE;
	Phase phase = Phase::NONE;
	uint8_t completedPrefix = 0;
	FailureReason failure = FailureReason::NONE;
	std::string key;
	std::string title;
	std::string text;

	explicit operator bool() const { return kind != Kind::NONE; }
};

inline const char* trialName(Trial trial) {
	switch (trial) {
	case Trial::BLADE: return "Trial of the Blade";
	case Trial::HUNTER: return "Trial of the Hunter";
	case Trial::LOST_JEDI: return "Trial of the Lost Jedi";
	case Trial::SIEGE: return "Trial of the Siege";
	case Trial::ASCENSION: return "Trial of Ascension";
	default: return "Personal Jedi Trial";
	}
}

inline std::string phaseText(Phase phase) {
	switch (phase) {
	case Phase::BLADE_APPROACH: return "Travel to your Personal Jedi Trial waypoint and activate the Ancient Jedi Training Device to start the Trial of the Blade.";
	case Phase::BLADE_TECHNIQUE: return "Defeat the technique training droids with your lightsaber and non-damaging Force techniques.";
	case Phase::BLADE_CONTROL: return "Defeat the control training droids with your lightsaber and non-damaging Force techniques.";
	case Phase::BLADE_ENDURANCE: return "Defeat the endurance training droids with your lightsaber and non-damaging Force techniques.";
	case Phase::BLADE_BATTLEMASTER: return "Defeat the Jedi Battlemaster with your lightsaber and non-damaging Force techniques.";
	case Phase::HUNTER_APPROACH: return "Travel to your Personal Jedi Trial waypoint and activate the Hunter Trial Marker to start the Trial of the Hunter.";
	case Phase::HUNTER_WARNING: return "Movement closes around the trial site. Prepare for the hunters.";
	case Phase::HUNTER_MIXED: return "Defeat the mixed hunter force. All of your Jedi abilities remain available.";
	case Phase::HUNTER_DROIDS: return "Defeat the hunter droid force. All of your Jedi abilities remain available.";
	case Phase::HUNTER_HEAVY: return "Defeat the heavy hunter force. All of your Jedi abilities remain available.";
	case Phase::HUNTER_PAUSE: return "The battlefield falls quiet. The hunt is not over; prepare for the final hunter.";
	case Phase::HUNTER_ELITE: return "Defeat the elite hunter to complete the trial.";
	case Phase::LOST_SEARCH: return "Travel to your Personal Jedi Trial waypoint on Dathomir and activate the Discarded Jedi Field Journal to start the Trial of the Lost Jedi.";
	case Phase::LOST_CAMP: return "Search the abandoned camp southeast of the trial waypoint for the missing Jedi's records.";
	case Phase::LOST_RUIN: return "The camp records lead northwest to weathered Jedi ruins. Read the surviving inscription.";
	case Phase::LOST_DIALOGUE: return "Speak with the missing Jedi at the altar and choose how you will answer the ruin's test.";
	case Phase::LOST_BRANCH: return "Resolve the confrontation at the ruin and prepare for its guardian.";
	case Phase::LOST_GUARDIAN: return "Defeat the ruin's guardian and carry the recovered truth back to the Order.";
	case Phase::SIEGE_DEPLOYMENT: return "Travel to your Personal Jedi Trial waypoint and activate the Siege Defense Uplink to start the Trial of the Siege.";
	case Phase::SIEGE_ASSAULT: return "The defense positions are active. Hold at least one through the siege and defeat the assault.";
	case Phase::SIEGE_HEAVY: return "Hold at least one defense position and defeat the heavy assault.";
	case Phase::SIEGE_BREACH: return "Hold at least one defense position and contain the breach.";
	case Phase::SIEGE_COMMANDER: return "Defeat the siege commander while at least one critical defense position remains.";
	case Phase::ASCENSION_APPROACH: return "Travel to your Personal Jedi Trial waypoint and activate the Ascension Bunker Locator to start the Trial of Ascension.";
	case Phase::ASCENSION_GUARDIANS: return "Enter the bunker and confront the three guardians. Their rooms may be cleared in any order.";
	case Phase::ASCENSION_CHAMBER: return "The final guardian has fallen. Enter the open armory chamber.";
	case Phase::ASCENSION_ARTIFACT: return "The mirror waits in the armory. Confront it when you are ready.";
	case Phase::ASCENSION_REFLECTION: return "Your reflection has taken form. Defeat it to complete the trials.";
	default: return {};
	}
}

inline bool isStartPhase(Phase phase) {
	return phase == Phase::BLADE_APPROACH || phase == Phase::HUNTER_APPROACH ||
			phase == Phase::LOST_SEARCH || phase == Phase::SIEGE_DEPLOYMENT ||
			phase == Phase::ASCENSION_APPROACH;
}

inline Notice fromSnapshot(const Snapshot& snapshot, bool verifiedKnight = false) {
	Notice notice;
	if (!PersonalJediTrialState::validate(snapshot) || snapshot.ownerID == 0)
		return notice;
	notice.ownerID = snapshot.ownerID;
	notice.generation = snapshot.generation;
	notice.trial = snapshot.currentTrial;
	notice.phase = snapshot.phase;
	notice.completedPrefix = snapshot.completedPrefix;
	notice.failure = snapshot.failure;
	if (snapshot.failure != FailureReason::NONE) {
		return Notice{};
	} else if (verifiedKnight && snapshot.finalState == FinalState::DONE && snapshot.completedPrefix == 5 && snapshot.phase == Phase::NONE) {
		notice.kind = Kind::KNIGHT;
		notice.title = "Knight Transition Complete";
		notice.text = "You have been admitted as a Jedi Knight. Follow the shrine guidance to your enclave and speak with the Universal FRS Trainer for earned Force-rank training.";
	} else if (snapshot.finalState == FinalState::DONE) {
		return Notice{};
	} else if (snapshot.phase == Phase::NONE && snapshot.completedPrefix > 0) {
		notice.kind = Kind::COMPLETION;
		const Trial completed = static_cast<Trial>(snapshot.completedPrefix);
		notice.trial = completed;
		notice.title = "Trial " + std::to_string(snapshot.completedPrefix) + " of 5 Complete - " + trialName(completed);
		if (snapshot.completedPrefix == 5)
			notice.text = "All five trials are complete. Return to a Force Shrine, kneel, and confirm your Knight transition.";
		else if (snapshot.completedPrefix == 2)
			notice.text = "Trial 3 begins at a Force Shrine on Dathomir. Travel there, kneel, and meditate.";
		else
			notice.text = "Return to a Force Shrine, kneel, and meditate to begin your next trial.";
	} else {
		if (!isStartPhase(snapshot.phase)) return Notice{};
		notice.text = phaseText(snapshot.phase);
		if (notice.text.empty()) return Notice{};
		notice.kind = Kind::START;
		notice.title = std::string(trialName(snapshot.currentTrial)) + " Started";
	}
	notice.key = "v1:" + std::to_string(static_cast<unsigned>(notice.kind)) + ":" +
			std::to_string(notice.ownerID) + ":" + std::to_string(notice.generation) + ":" +
			std::to_string(static_cast<unsigned>(notice.trial)) + ":" +
			std::to_string(static_cast<unsigned>(notice.phase)) + ":" +
			std::to_string(notice.completedPrefix) + ":" +
			std::to_string(static_cast<unsigned>(notice.failure));
	return notice;
}

inline bool stillMatches(const Notice& expected, const Snapshot& current, bool verifiedKnight = false) {
	const Notice now = fromSnapshot(current, verifiedKnight);
	return now && now.key == expected.key;
}

inline DeliveryAction deliveryAction(const Notice& expected, const Snapshot& current,
		const std::string& seenKey, bool online, bool loading, uint8_t loadingRetries,
		bool verifiedKnight = false) {
	if (loading)
		return loadingRetries > 0 ? DeliveryAction::RETRY_LOADING : DeliveryAction::SUPPRESS;
	if (!online || !stillMatches(expected, current, verifiedKnight) || seenKey == expected.key)
		return DeliveryAction::SUPPRESS;
	return DeliveryAction::DELIVER;
}

inline bool mayAcknowledge(const Notice& expected, const Snapshot& current,
		uint64_t respondingOwner, uint32_t eventIndex, bool verifiedKnight = false) {
	return eventIndex == 0 && respondingOwner != 0 &&
			respondingOwner == expected.ownerID && stillMatches(expected, current, verifiedKnight);
}

} // namespace PersonalJediTrialNotice
