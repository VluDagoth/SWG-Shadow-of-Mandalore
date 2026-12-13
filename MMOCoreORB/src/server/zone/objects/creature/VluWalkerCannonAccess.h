#ifndef VLU_WALKER_CANNON_ACCESS_H
#define VLU_WALKER_CANNON_ACCESS_H

#include "server/zone/objects/creature/VluWalkerDurability.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "templates/params/creature/CreatureState.h"

namespace VluWalkerCannonAccess {
inline bool isCommand(uint32 crc) {
	return crc == STRING_HASHCODE("vluwalkercannon") || crc == STRING_HASHCODE("firelasercannon");
}

// Never cross-lock the hull while carrying a target/weapon lock. A competing
// mount/movement task may need the pilot. Fail this shot instead of spinning or
// releasing the pilot underneath ownership/mount checks.
class HullLock {
	CreatureObject* hull;
	bool acquired;
	bool valid;
public:
	explicit HullLock(CreatureObject* value) : hull(value), acquired(false), valid(false) {
		if (hull == nullptr) return;
		// Reject a caller carrying an outer hull lock: this scope could not
		// release it before later defender cross-locks.
		if (hull->isLockedByCurrentThread()) return;
		valid = acquired = hull->tryWLock();
	}
	HullLock(const HullLock&) = delete;
	HullLock& operator=(const HullLock&) = delete;
	~HullLock() { if (acquired) hull->unlock(); }
	bool locked() const { return valid; }
};

// Caller holds pilot and hull; checks are repeated after any target cross-lock.
inline bool eligible(CreatureObject* pilot, CreatureObject* hull) {
	return pilot != nullptr && pilot->isPlayerCreature() && pilot->getPlayerObject() != nullptr &&
		pilot->getPlayerObject()->isOnline() && !pilot->getPlayerObject()->isAFK() &&
		!pilot->getPlayerObject()->isLoading() && !pilot->isDead() &&
		!pilot->isIncapacitated() && !pilot->isKnockedDown() &&
		!(pilot->getStateBitmask() & (CreatureState::FEIGNDEATH | CreatureState::FROZEN |
			CreatureState::SWIMMING | CreatureState::CRAFTING)) &&
		pilot->isRidingMount() && pilot->getParent().get() == hull &&
		VluWalkerDurability::matches(hull) && hull->getLinkedCreature().get() == pilot &&
		!hull->isDisabled() && hull->getMaxCondition() > 0 &&
		hull->getConditionDamage() < hull->getMaxCondition() && hull->getParentID() == 0 &&
		hull->getZone() != nullptr && hull->getZone() == pilot->getZone();
}
}
#endif
