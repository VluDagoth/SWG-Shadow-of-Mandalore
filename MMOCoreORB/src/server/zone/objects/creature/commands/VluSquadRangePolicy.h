#ifndef VLUSQUADRANGEPOLICY_H_
#define VLUSQUADRANGEPOLICY_H_

#include <cmath>

namespace VluSquadRangePolicy {
constexpr float commandRange = 64.0f;

inline bool eligible(bool sameZone, bool sameCell, bool alive, float distance) {
	return sameZone && sameCell && alive && std::isfinite(distance)
		&& distance >= 0.0f && distance <= commandRange;
}
}

#endif
