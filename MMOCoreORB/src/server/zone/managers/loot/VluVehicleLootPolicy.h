#ifndef VLU_VEHICLE_LOOT_POLICY_H
#define VLU_VEHICLE_LOOT_POLICY_H

#include "server/zone/objects/manufactureschematic/craftingvalues/CraftingValues.h"

namespace VluVehicleLootPolicy {
inline void prepare(bool vehicleDeed, CraftingValues* values) {
	if (!vehicleDeed || values == nullptr || !values->hasProperty("hit_points"))
		return; // Missing field uses the new-deed default, not a zero stat.
	if (values->getCurrentValue("hit_points") < 25000.f)
		values->setCurrentValue("hit_points", 25000.f);
}
}

#endif
