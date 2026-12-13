#ifndef COMPONENTSPLITSUICALLBACK_H_
#define COMPONENTSPLITSUICALLBACK_H_

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/tangible/component/Component.h"
#include "server/zone/util/PlayerNumberDisplay.h"

class ComponentSplitSuiCallback : public SuiCallback {
public:
	ComponentSplitSuiCallback(ZoneServer* server) : SuiCallback(server) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		if (player == nullptr || suiBox == nullptr || eventIndex == 1 || args == nullptr || args->size() < 1)
			return;

		ManagedReference<Component*> component = suiBox->getUsingObject().get().castTo<Component*>();

		if (component == nullptr || !component->isASubChildOf(player))
			return;

		int splitQuantity = Integer::valueOf(args->get(0).toString());

		Locker locker(component, player);

		if (!component->isSplittableComponent() || splitQuantity < 1 || splitQuantity >= component->getUseCount()) {
			player->sendSystemMessage("The split quantity must be between 1 and " +
					String(PlayerNumberDisplay::integer(component->getUseCount() - 1).c_str()) + ".");
			return;
		}

		ManagedReference<SceneObject*> parent = component->getParent().get();

		if (parent == nullptr || parent->getContainerVolumeLimit() - parent->getContainerObjectsSize() < 1) {
			player->sendSystemMessage("@treasure_map/treasure_map:sys_inventory_full");
			return;
		}

		component->split(splitQuantity);
	}
};

#endif // COMPONENTSPLITSUICALLBACK_H_
