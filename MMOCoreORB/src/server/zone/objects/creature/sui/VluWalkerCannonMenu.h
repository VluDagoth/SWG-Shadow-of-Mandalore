#ifndef VLU_WALKER_CANNON_MENU_H
#define VLU_WALKER_CANNON_MENU_H

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/creature/VehicleObject.h"
#include "server/zone/objects/creature/VluWalkerPolicy.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/collision/CollisionManager.h"

class VluWalkerCannonCallback : public SuiCallback {
protected:
	virtual void dispatch(CreatureObject* player, uint64 target, uint64 vehicle) {
		player->executeObjectControllerAction(STRING_HASHCODE("vluwalkercannon"),
			target, String::valueOf(vehicle));
	}
public:
	VluWalkerCannonCallback(ZoneServer* server) : SuiCallback(server) {}
	void run(CreatureObject* player, SuiBox* box, uint32 event, Vector<UnicodeString>* args) override {
		// Standard listbox replies include SelectedRow AND caption Text.
		// Only the first field selects a server-held target; never trust the title.
		if (player == nullptr || box == nullptr || !box->isListBox() || event != 0 || args == nullptr || args->size() < 1) return;
		String value = args->get(0).toString();
		if (value.isEmpty() || value.length() > 3) return;
		for (int i = 0; i < value.length(); ++i) if (value.charAt(i) < '0' || value.charAt(i) > '9') return;
		auto list = cast<SuiListBox*>(box);
		int index = Integer::valueOf(value);
		if (index < 0 || index >= list->getMenuSize()) return;
		auto vehicle = box->getUsingObject().get();
		if (vehicle == nullptr) return;
		dispatch(player, list->getMenuObjectID(index), vehicle->getObjectID());
	}
};

namespace VluWalkerCannonMenu {
// Reserved beside the central SuiWindowType list. Keeping this callback-only
// identity here avoids exposing a new UI symbol to every generated creature.
constexpr int WINDOW_TYPE = 1047;
// Called from an actor task, with only the player locked. Never carry the
// radial handler's vehicle lock into the combat/target-selection lock order.
inline void show(CreatureObject* player, VehicleObject* vehicle) {
	if (player == nullptr || vehicle == nullptr || !player->isPlayerCreature() ||
		player->getPlayerObject() == nullptr || !player->getPlayerObject()->isOnline() ||
		player->getPlayerObject()->isLoading() ||
		!player->isRidingMount() || player->getParent().get() != vehicle ||
		vehicle->getLinkedCreature().get() != player || vehicle->isDisabled() ||
		vehicle->getZone() == nullptr || player->getZone() != vehicle->getZone() ||
		vehicle->getObjectTemplate() == nullptr || !VluWalkerPolicy::isWalkerTemplate(
			vehicle->getObjectTemplate()->getFullTemplateString().toCharArray())) return;
	if (!player->checkCooldownRecovery("vlu_walker_cannon_menu")) return;
	player->updateCooldownTimer("vlu_walker_cannon_menu", 1000);

	ManagedReference<SuiListBox*> list = new SuiListBox(player, WINDOW_TYPE);
	list->setCallback(new VluWalkerCannonCallback(player->getZoneServer()));
	list->setUsingObject(vehicle);
	list->setPromptTitle("Walker Laser Cannon");
	list->setPromptText("Select a target to fire. Base energy damage: 25,000-50,000. Heavy armor piercing. Range: 100 m. Recharge: 3 seconds. Normal combat modifiers and defenses apply.");
	list->setCancelButton(true, "@cancel");
	SortedVector<QuadTreeEntry*> objects;
	vehicle->getZone()->getInRangeObjects(vehicle->getPositionX(), vehicle->getPositionY(),
		VluWalkerPolicy::CANNON_RANGE, &objects, true);
	for (int i = 0; i < objects.size() && list->getMenuSize() < 128; ++i) {
		auto object = cast<SceneObject*>(objects.get(i));
		if (object == nullptr || !object->isTangibleObject() || object == player || object == vehicle) continue;
		auto target = cast<TangibleObject*>(object);
		Locker targetLocker(target, player);
		auto livingTarget = target->asCreatureObject();
		if (target->getZone() == player->getZone() &&
			(livingTarget == nullptr || (!livingTarget->isDead() && !livingTarget->isIncapacitated())) &&
			target->isAttackableBy(player) && player->isInRange(target, VluWalkerPolicy::CANNON_RANGE) &&
			CollisionManager::checkLineOfSight(player, target))
			list->addMenuItem(target->getDisplayedName(), target->getObjectID());
	}
	if (list->getMenuSize() == 0) {
		player->sendSystemMessage("No eligible laser cannon targets are in sight within 100 m.");
		return;
	}
	player->getPlayerObject()->addSuiBox(list);
	player->sendMessage(list->generateMessage());
}
}
#endif
