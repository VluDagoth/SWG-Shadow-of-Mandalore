#ifndef VLU_VEHICLE_LEGACY_DURABILITY_H
#define VLU_VEHICLE_LEGACY_DURABILITY_H

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/VluWalkerDurability.h"
#include <cmath>

namespace VluVehicleLegacyDurability {
constexpr int MINIMUM = 25000;
constexpr const char* MARKER = "vlu_vehicle_durability_20261022";

// This existing serialized map avoids adding a persistence field or rewriting
// databases. A marker also distinguishes later low-quality crafts from legacy
// objects: creation stamps it before first save; database instantiation does not.
inline bool processed(TangibleObject* object) {
	return !object->getLuaStringData(MARKER).isEmpty();
}

inline void markNew(SceneObject* object) {
	if (object != nullptr && (object->isVehicleObject() || object->isVehicleDeedObject()))
		cast<TangibleObject*>(object)->setLuaStringData(MARKER, "1");
}

inline bool reconcileDeed(TangibleObject* deed, int& hitPoints) {
	if (deed == nullptr || !deed->isVehicleDeedObject() || processed(deed)) return false;
	const bool changed = hitPoints < MINIMUM;
	if (changed) hitPoints = MINIMUM;
	deed->setLuaStringData(MARKER, "1");
	return changed;
}

inline bool reconcileVehicle(CreatureObject* vehicle) {
	if (vehicle == nullptr || !vehicle->isVehicleObject() || processed(vehicle)) return false;
	const int oldMaximum = vehicle->getMaxCondition();
	// The public damage getter returns int although the persisted field is
	// float. Use native destruction predicates and leave the stored wear alone.
	const bool wasDestroyed = vehicle->isDestroyed();
	const bool changed = oldMaximum < MINIMUM;
	if (changed) {
		// Let the established walker policy see its ORIGINAL hull and wear.
		// Applying our floor first would alter its later proportional migration.
		if (VluWalkerDurability::matches(vehicle)) {
			VluWalkerDurability::reconcile(vehicle);
			vehicle->setLuaStringData(MARKER, "1");
			return true;
		}
		// Preserve absolute wear on usable vehicles. A fully destroyed hull must
		// remain fully destroyed even when its capacity increases. Never clear
		// the independent disabled bit, ownership, paint, HAM or combat state.
		vehicle->setMaxCondition(MINIMUM, false);
		if (wasDestroyed && !vehicle->isDestroyed())
			vehicle->setConditionDamage(MINIMUM, false);
	}
	vehicle->setLuaStringData(MARKER, "1");
	return changed;
}
}
#endif
