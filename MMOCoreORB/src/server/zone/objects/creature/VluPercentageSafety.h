#ifndef VLU_PERCENTAGE_SAFETY_H_
#define VLU_PERCENTAGE_SAFETY_H_

namespace VluPercentageSafety {
// Saturate a reduction at 100% BEFORE multiplying or converting to unsigned.
// Do not cap the underlying skill mod: additive benefits may exceed 100.
// Negative percentages retain their existing penalty (a multiplier above one).
inline float remainingFraction(float percent) {
	return percent >= 100.f ? 0.f : 1.f - percent / 100.f;
}
}

#endif
