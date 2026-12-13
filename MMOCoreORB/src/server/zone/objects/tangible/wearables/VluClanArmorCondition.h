#pragma once

#include "engine/engine.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace VluClanArmorCondition {
constexpr int MAX_CONDITION = 50000;

inline bool matches(uint32 crc) {
	static const std::vector<uint32> identities = [] {
		std::vector<uint32> values;
		values.push_back(String("object/tangible/wearables/armor/composite/vlu_black_sun_chestplate.iff").hashCode());
		for (const char* part : {"helmet", "chest_plate", "leggings", "boots", "gloves", "belt",
				"bicep_l", "bicep_r", "bracer_l", "bracer_r"})
			values.push_back((String("object/tangible/wearables/armor/bounty_hunter/vlu_black_sun_") + part + ".iff").hashCode());
		for (const char* part : {"helmet", "chest_plate", "leggings", "shoes", "gloves", "belt",
				"bicep_l", "bicep_r", "bracer_l", "bracer_r"})
			values.push_back((String("object/tangible/wearables/armor/mandalorian/vlu_death_watch_") + part + ".iff").hashCode());
		return values;
	}();
	return std::find(identities.begin(), identities.end(), crc) != identities.end();
}

inline float rescaleDamage(int oldMaximum, float damage) {
	// Malformed/zero-condition items are not silently revived by normalization.
	if (oldMaximum < 2 || !std::isfinite(damage)) return MAX_CONDITION;
	const double fraction = std::max(0.0, std::min(1.0, double(damage) / oldMaximum));
	return float(fraction * MAX_CONDITION);
}
}
