/* Copyright <SWGEmu>. See file COPYING for copying conditions. */
#ifndef VLULOOTSTATBOUNDS_H_
#define VLULOOTSTATBOUNDS_H_

#include <algorithm>
#include <cmath>

namespace VluLootStatBounds {
constexpr float MEATLUMP_DAMAGE_FLOOR = 55000.0f;
constexpr float MEATLUMP_DAMAGE_CAP = 78000.0f;

// The ordinary component template's 2,500-3,500 damage range remains below
// 55,000 even after level and rarity scaling. Give this one boss motor its
// intended independent roll after that scaling, retaining the rolled min/max
// ratio instead of forcing every drop to the floor.
inline void applyMotorLootRoll(float& minimum, float& maximum, int roll) {
	const float ratio = std::isfinite(minimum) && std::isfinite(maximum) && maximum > 0
		? std::max(0.0f, std::min(minimum / maximum, 1.0f)) : 0.0f;
	maximum = MEATLUMP_DAMAGE_FLOOR + std::max(0, std::min(roll,
		static_cast<int>(MEATLUMP_DAMAGE_CAP - MEATLUMP_DAMAGE_FLOOR)));
	minimum = ratio * maximum;
}

// Bound the unsliced max-damage stat of a Meatlump motor or a weapon made from
// one, preserving its min/max ratio where a valid ratio exists. Slicing and
// powerups apply later and must not be clamped by this raw-stat bound.
inline bool capDamage(float& minimum, float& maximum) {
	const float oldMin = minimum;
	const float oldMax = maximum;
	if (!std::isfinite(maximum) || maximum < 0)
		maximum = MEATLUMP_DAMAGE_FLOOR;
	if (!std::isfinite(minimum) || minimum < 0)
		minimum = 0;
	if (maximum > MEATLUMP_DAMAGE_CAP || maximum < MEATLUMP_DAMAGE_FLOOR) {
		const float bound = maximum > MEATLUMP_DAMAGE_CAP ? MEATLUMP_DAMAGE_CAP : MEATLUMP_DAMAGE_FLOOR;
		minimum = maximum > 0 ? minimum * (bound / maximum) : 0;
		maximum = bound;
	}
	minimum = std::min(minimum, maximum);
	return oldMin != minimum || oldMax != maximum;
}

// The historical crystal generator shifts the lower/upper endpoint beyond
// levels 60..280. Saturate the shifted endpoint instead of passing a negative
// range to the random generator at very high (or very low) creature levels.
inline void crystalRange(float& minimum, float& maximum, float& middle, int level) {
	const float fraction = (static_cast<float>(level) - 60.0f) / 220.0f;
	middle = minimum + (maximum - minimum) * fraction;
	if (middle < minimum) {
		maximum = std::max(minimum, maximum + middle - minimum);
		middle = minimum;
	} else if (middle > maximum) {
		minimum = std::min(maximum, minimum + middle - maximum);
		middle = maximum;
	}
}
}
#endif
