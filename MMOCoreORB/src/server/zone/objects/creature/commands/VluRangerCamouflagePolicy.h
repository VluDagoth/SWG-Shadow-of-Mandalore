#ifndef VLU_RANGER_CAMOUFLAGE_POLICY_H_
#define VLU_RANGER_CAMOUFLAGE_POLICY_H_

#include <limits>

namespace VluRangerCamouflagePolicy {
// Strength only: the original camouflage skill still controls duration/cooldown.
inline int strength(int camouflage, bool playerMaster) {
	if (!playerMaster)
		return camouflage;
	if (camouflage <= 0)
		return 0;
	return camouflage > std::numeric_limits<int>::max() / 3
		? std::numeric_limits<int>::max() : camouflage * 3;
}
}
#endif
