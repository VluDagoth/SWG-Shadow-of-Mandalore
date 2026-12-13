#ifndef VLU_ENTITY_HAM_H
#define VLU_ENTITY_HAM_H
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/VluEntityBalancePolicy.h"

namespace VluEntityHam {
constexpr const char* MARKER = "vlu_entity_ham_20261113";
inline bool applied(CreatureObject* creature) {
	return creature->getLuaStringData(MARKER) == "1";
}
// freshPools is only valid immediately after rebuilding all pools from an
// unscaled template. Database loading must always use the persisted marker.
inline void reconcile(CreatureObject* creature, bool freshPools = false) {
	if (!creature || creature->isPlayerCreature() || creature->isVehicleObject() ||
		(!freshPools && applied(creature)) || creature->getBaseHAM()->size() != 9 ||
		creature->getMaxHAM()->size() != 9 || creature->getHAM()->size() != 9) return;
	const bool migrateWounds = !applied(creature);
	for (int pool = 0; pool < 9; ++pool) {
		const int current = creature->getHAM(pool);
		const int maximum = VluEntityBalancePolicy::increased(creature->getMaxHAM(pool));
		const int wounds = creature->getWounds(pool);
		creature->setBaseHAM(pool, VluEntityBalancePolicy::increased(creature->getBaseHAM(pool)), false);
		creature->setMaxHAM(pool, maximum, false);
		creature->setWounds(pool, migrateWounds ? VluEntityBalancePolicy::increased(wounds) : wounds, false);
		creature->setHAM(pool, Math::min(maximum - creature->getWounds(pool),
			VluEntityBalancePolicy::increased(current)), false);
	}
	creature->setLuaStringData(MARKER, "1");
}
}
#endif
