#ifndef VLU_WALKER_DURABILITY_H
#define VLU_WALKER_DURABILITY_H

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/VluWalkerPolicy.h"
#include "server/zone/objects/creature/VluGcwUpgradePolicy.h"

namespace VluWalkerDurability {
inline bool matches(CreatureObject* vehicle) {
	if (vehicle == nullptr || !vehicle->isVehicleObject()) return false;
	switch (vehicle->getServerObjectCRC()) {
	case STRING_HASHCODE("object/mobile/vehicle/tcg_at_pt_walker.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/walker_at_rt_camo.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/walker_at_rt_reg.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/walker_at_xt.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/walker_at_xt_player.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/vehicle_atpt.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/vehicle_atrt.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/vehicle_atxt.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/walker_at_st.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/hoth_at_st.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/temp_walker1.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/vehicle_atst.iff"):
	case STRING_HASHCODE("object/mobile/vehicle/vehicle_atat.iff"):
		return true;
	default: return false;
	}
}

// Vehicles take condition damage, not organic HAM damage. Mirror their real
// hull into the three displayed bars; never heal the hull or clear disabled.
// Called with the object locked, including silent pre-zone baseline updates.
inline void sync(CreatureObject* vehicle, bool notifyClient) {
	if (!matches(vehicle) || vehicle->getBaseHAM()->size() < 9 ||
		vehicle->getMaxHAM()->size() < 9 || vehicle->getHAM()->size() < 9) return;
	const int maximum = Math::max(0, vehicle->getMaxCondition());
	const double damage = vehicle->getConditionDamage();
	const int remaining = !std::isfinite(damage) ? 0 :
		static_cast<int>(Math::max(0.0, Math::min(double(maximum), maximum - std::ceil(damage))));
	for (int pool : {0, 3, 6}) {
		vehicle->setBaseHAM(pool, maximum, notifyClient);
		vehicle->setMaxHAM(pool, maximum, notifyClient);
		vehicle->setHAM(pool, remaining, notifyClient);
	}
}
inline void reconcile(CreatureObject* vehicle) {
	if (!matches(vehicle)) return;
	const int tier = VluGcwUpgradePolicy::tier(vehicle->getLuaStringData("vlu_gcw_upgrade_walker_plating").toCharArray());
	const int maximum = VluGcwUpgradePolicy::walkerMaximum(tier);
	if (vehicle->getMaxCondition() != maximum) {
		const int baseDamage = VluWalkerPolicy::migratedDamage(vehicle->getMaxCondition(), vehicle->getConditionDamage());
		const int damage = static_cast<int>(std::ceil(double(baseDamage) * maximum / VluWalkerPolicy::MAX_CONDITION));
		vehicle->setMaxCondition(maximum, false);
		vehicle->setConditionDamage(damage, false);
	}
	sync(vehicle, false);
}
}
#endif
