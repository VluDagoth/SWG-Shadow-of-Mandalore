#ifndef DEADEYESABERBLOCKPOLICY_H_
#define DEADEYESABERBLOCKPOLICY_H_

#include "HunterSaberBlockPolicy.h"

namespace DeadEyeSaberBlockPolicy {
constexpr int deadEyeBypassPercent = 75;

constexpr int effectiveBypassPercent(bool hasDeadEye, bool hasHuntersDetermination) {
	return hasDeadEye ? deadEyeBypassPercent :
			(hasHuntersDetermination ? HunterSaberBlockPolicy::bypassPercent : 0);
}

constexpr bool bypassesBlock(int percentileRoll, int bypassPercent) {
	return percentileRoll >= 0 && percentileRoll < bypassPercent;
}
}

#endif
