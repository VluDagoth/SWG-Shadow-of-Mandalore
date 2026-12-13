#ifndef HUNTERSABERBLOCKPOLICY_H_
#define HUNTERSABERBLOCKPOLICY_H_

namespace HunterSaberBlockPolicy {
// Called only after a successful weapon hit between a player Master BH and
// another player using saber block. Keep NPC and non-BH routing in CombatManager.
constexpr int bypassPercent = 50;
constexpr bool bypassesBlock(int percentileRoll) {
	return percentileRoll >= 0 && percentileRoll < bypassPercent;
}
}

#endif
