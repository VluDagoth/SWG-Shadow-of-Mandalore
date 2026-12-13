#ifndef VLU_WALKER_POLICY_H
#define VLU_WALKER_POLICY_H

#include <cmath>
#include <cstring>

namespace VluWalkerPolicy {
constexpr int MAX_CONDITION = 1000000;
constexpr int CANNON_RANGE = 100;
constexpr int CANNON_COOLDOWN_MS = 3000;
constexpr int CANNON_MIN_DAMAGE = 25000;
constexpr int CANNON_MAX_DAMAGE = 50000;

// Exact vehicle identities only. Never match NPC walkers, scenery or houses.
inline bool isWalkerTemplate(const char* path) {
	if (path == nullptr) return false;
	static const char* const paths[] = {
		"object/mobile/vehicle/tcg_at_pt_walker.iff",
		"object/mobile/vehicle/walker_at_rt_camo.iff",
		"object/mobile/vehicle/walker_at_rt_reg.iff",
		"object/mobile/vehicle/walker_at_xt.iff",
		"object/mobile/vehicle/walker_at_xt_player.iff",
		"object/mobile/vehicle/vehicle_atpt.iff",
		"object/mobile/vehicle/vehicle_atrt.iff",
		"object/mobile/vehicle/vehicle_atxt.iff",
		"object/mobile/vehicle/walker_at_st.iff",
		"object/mobile/vehicle/hoth_at_st.iff",
		"object/mobile/vehicle/temp_walker1.iff",
		"object/mobile/vehicle/vehicle_atst.iff",
		"object/mobile/vehicle/vehicle_atat.iff"
	};
	for (const char* candidate : paths)
		if (std::strcmp(candidate, path) == 0) return true;
	return false;
}

// Preserve the fraction of wear, including disabled/destroyed vehicles. Bad
// stored values fail closed at fully damaged rather than producing free repair.
inline int migratedDamage(int oldMaximum, double oldDamage) {
	if (oldMaximum <= 0 || !std::isfinite(oldDamage)) return MAX_CONDITION;
	double ratio = oldDamage / oldMaximum;
	if (ratio <= 0) return 0;
	if (ratio >= 1) return MAX_CONDITION;
	return static_cast<int>(std::ceil(MAX_CONDITION * ratio));
}
}
#endif
