/*
 * Vlu player camouflage presentation. Detection and combat rules are unchanged.
 */
#ifndef VLU_RANGER_VISIBILITY_H_
#define VLU_RANGER_VISIBILITY_H_

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/Zone.h"
#include "server/zone/ZoneServer.h"

namespace RangerVisibility {

inline bool concealed(CreatureObject* creature) {
	return creature != nullptr && creature->isPlayerCreature() &&
		creature->hasBuff(STRING_HASHCODE("skill_buff_mask_scent"));
}

// Also suppress separately requested equipment/container baselines. The owner
// keeps their local avatar and inventory; no admin invisibility flag is changed.
inline bool hiddenFrom(SceneObject* object, SceneObject* viewer) {
	ManagedReference<SceneObject*> current = object;
	while (current != nullptr) {
		if (current == viewer)
			return false;
		if (concealed(current->asCreatureObject()))
			return true;
		current = current->getParent().get();
	}
	return false;
}

inline void refresh(CreatureObject* player) {
	if (player == nullptr || !player->isPlayerCreature() || player->getZone() == nullptr)
		return;
	SortedVector<QuadTreeEntry*> receivers;
	auto closeObjects = player->getCloseObjects();
	if (closeObjects != nullptr)
		closeObjects->safeCopyReceiversTo(receivers, CloseObjectsVector::PLAYERTYPE);
	else
		player->getZone()->getInRangeObjects(player->getPositionX(), player->getPositionY(),
			ZoneServer::CLOSEOBJECTRANGE, &receivers, true);
	for (int i = 0; i < receivers.size(); ++i) {
		auto viewer = static_cast<SceneObject*>(receivers.get(i));
		if (viewer == player || !viewer->isPlayerCreature())
			continue;
		if (concealed(player) || player->isInvisible())
			player->sendDestroyTo(viewer);
		else
			player->sendTo(viewer, true, false);
	}
}
}
#endif
