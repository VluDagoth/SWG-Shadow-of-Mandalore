#pragma once

#include "server/zone/objects/player/PlayerObject.h"

// The stock client and the quartermaster checkpoint have bounded numeric fields.
// Only this projection is bounded. All mutations use the exact saved balance.
namespace FactionPointBalance {
	struct Snapshot {
		String exact;
		double projection;
	};
	Snapshot snapshot(PlayerObject* ghost, const String& faction);
	void restore(PlayerObject* ghost, const String& faction, const Snapshot& previous);
	String text(PlayerObject* ghost, const String& faction);
	double number(PlayerObject* ghost, const String& faction);
	int add(PlayerObject* ghost, const String& faction, double delta);
	void set(PlayerObject* ghost, const String& faction, float value);
	bool setWhole(PlayerObject* ghost, const String& faction, const String& digits);
}
