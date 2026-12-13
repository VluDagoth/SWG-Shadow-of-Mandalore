#pragma once

#include "PersonalJediTrialState.h"

namespace PersonalJediTrialWaypoint {

struct Target {
	float x = 0;
	float y = 0;
	const char* name = nullptr;
};

inline bool lostJediTarget(PersonalJediTrialState::Phase phase,
		float siteX, float siteY, Target& target) noexcept {
	target = {};
	switch (phase) {
	case PersonalJediTrialState::Phase::LOST_SEARCH:
		target = {siteX, siteY, "Personal Jedi Trial - Starting Point"};
		return true;
	case PersonalJediTrialState::Phase::LOST_CAMP:
		target = {siteX + 30.f, siteY - 20.f, "Personal Jedi Trial - Camp Records"};
		return true;
	case PersonalJediTrialState::Phase::LOST_RUIN:
		target = {siteX - 28.f, siteY + 22.f, "Personal Jedi Trial - Ruin Inscription"};
		return true;
	case PersonalJediTrialState::Phase::LOST_DIALOGUE:
		target = {siteX + 24.f, siteY + 30.f, "Personal Jedi Trial - Missing Jedi"};
		return true;
	case PersonalJediTrialState::Phase::LOST_BRANCH:
		target = {siteX, siteY, "Personal Jedi Trial - Confrontation"};
		return true;
	case PersonalJediTrialState::Phase::LOST_GUARDIAN:
		target = {siteX + 10.f, siteY, "Personal Jedi Trial - Guardian"};
		return true;
	default:
		return false;
	}
}

// Native labels do not depend on a client string table being installed. Only
// the current objective is revealed; names never imply completion by themselves.
inline bool trialTarget(PersonalJediTrialState::Trial trial,
		PersonalJediTrialState::Phase phase, float siteX, float siteY, Target& target) noexcept {
	using namespace PersonalJediTrialState;
	target = {siteX, siteY, nullptr};
	struct Entry { Trial trial; Phase phase; const char* name; };
	static const Entry entries[] = {
		{Trial::BLADE, Phase::BLADE_APPROACH, "Knight Trial 1 - Starting Statue"},
		{Trial::BLADE, Phase::BLADE_TECHNIQUE, "Knight Trial 1 - Technique"},
		{Trial::BLADE, Phase::BLADE_CONTROL, "Knight Trial 1 - Control"},
		{Trial::BLADE, Phase::BLADE_ENDURANCE, "Knight Trial 1 - Endurance"},
		{Trial::BLADE, Phase::BLADE_BATTLEMASTER, "Knight Trial 1 - Final Opponent"},
		{Trial::HUNTER, Phase::HUNTER_APPROACH, "Knight Trial 2 - Starting Statue"},
		{Trial::HUNTER, Phase::HUNTER_WARNING, "Knight Trial 2 - Prepare"},
		{Trial::HUNTER, Phase::HUNTER_MIXED, "Knight Trial 2 - Defend the Site"},
		{Trial::HUNTER, Phase::HUNTER_DROIDS, "Knight Trial 2 - Defend the Site"},
		{Trial::HUNTER, Phase::HUNTER_HEAVY, "Knight Trial 2 - Defend the Site"},
		{Trial::HUNTER, Phase::HUNTER_PAUSE, "Knight Trial 2 - Remain Alert"},
		{Trial::HUNTER, Phase::HUNTER_ELITE, "Knight Trial 2 - Final Opponent"},
		{Trial::LOST_JEDI, Phase::LOST_SEARCH, "Knight Trial 3 - Starting Statue"},
		{Trial::LOST_JEDI, Phase::LOST_CAMP, "Knight Trial 3 - Camp Records"},
		{Trial::LOST_JEDI, Phase::LOST_RUIN, "Knight Trial 3 - Ruin Inscription"},
		{Trial::LOST_JEDI, Phase::LOST_DIALOGUE, "Knight Trial 3 - Missing Jedi"},
		{Trial::LOST_JEDI, Phase::LOST_BRANCH, "Knight Trial 3 - Confrontation"},
		{Trial::LOST_JEDI, Phase::LOST_GUARDIAN, "Knight Trial 3 - Guardian"},
		{Trial::SIEGE, Phase::SIEGE_DEPLOYMENT, "Knight Trial 4 - Starting Statue"},
		{Trial::SIEGE, Phase::SIEGE_ASSAULT, "Knight Trial 4 - Defend the Site"},
		{Trial::SIEGE, Phase::SIEGE_HEAVY, "Knight Trial 4 - Defend the Site"},
		{Trial::SIEGE, Phase::SIEGE_BREACH, "Knight Trial 4 - Defend the Site"},
		{Trial::SIEGE, Phase::SIEGE_COMMANDER, "Knight Trial 4 - Final Opponent"},
		{Trial::ASCENSION, Phase::ASCENSION_APPROACH, "Knight Trial 5 - Entrance"},
		{Trial::ASCENSION, Phase::ASCENSION_GUARDIANS, "Knight Trial 5 - Guardians"},
		{Trial::ASCENSION, Phase::ASCENSION_CHAMBER, "Knight Trial 5 - Inner Chamber"},
		{Trial::ASCENSION, Phase::ASCENSION_ARTIFACT, "Knight Trial 5 - Inner Chamber"},
		{Trial::ASCENSION, Phase::ASCENSION_REFLECTION, "Knight Trial 5 - Final Opponent"}
	};
	for (const auto& entry : entries) {
		if (entry.trial != trial || entry.phase != phase) continue;
		if (trial == Trial::LOST_JEDI) lostJediTarget(phase, siteX, siteY, target);
		target.name = entry.name;
		return true;
	}
	return false;
}

} // namespace PersonalJediTrialWaypoint
