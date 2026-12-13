#ifndef VLU_ENTITY_BALANCE_POLICY_H
#define VLU_ENTITY_BALANCE_POLICY_H

#include <cmath>
#include <limits>

// Shared arithmetic for the November 2026 NPC, pet and vehicle increase.
// Callers own persistence/version checks; never repeatedly scale saved values.
namespace VluEntityBalancePolicy {
constexpr double MULTIPLIER = 1.75;

inline int increased(int value) {
	if (value <= 0) return value;
	const long long scaled = static_cast<long long>(value) * 7 / 4;
	return scaled > std::numeric_limits<int>::max()
		? std::numeric_limits<int>::max() : static_cast<int>(scaled);
}

inline double proportionalWear(int oldMaximum, double wear, int newMaximum) {
	if (oldMaximum <= 0 || !std::isfinite(wear)) return newMaximum;
	if (wear <= 0) return 0;
	if (wear >= oldMaximum) return newMaximum;
	return wear * (static_cast<double>(newMaximum) / oldMaximum);
}

constexpr double outgoingMultiplier(bool playerCharacter) {
	return playerCharacter ? 1.0 : MULTIPLIER;
}
}
#endif
