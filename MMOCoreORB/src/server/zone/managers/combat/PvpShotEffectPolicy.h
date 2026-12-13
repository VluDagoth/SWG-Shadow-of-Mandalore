#ifndef PVPSHOTEFFECTPOLICY_H_
#define PVPSHOTEFFECTPOLICY_H_

namespace PvpShotEffectPolicy {
constexpr int applicationPercent = 95;

constexpr bool applies(bool playerAttacker, bool playerDefender, bool enhancedShot) {
	return playerAttacker && playerDefender && enhancedShot;
}

constexpr bool succeeds(int percentileRoll) {
	return percentileRoll >= 0 && percentileRoll < applicationPercent;
}
}

#endif /* PVPSHOTEFFECTPOLICY_H_ */
