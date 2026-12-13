#ifndef BOSSMAN_INVENTORY_LOCK_H
#define BOSSMAN_INVENTORY_LOCK_H

#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/TangibleObject.h"
#include "server/zone/objects/transaction/TransactionLog.h"
#include <unordered_set>
#include <vector>
#include <limits>

// Original Bossman disposal policy. Do not call this from generic destruction,
// use-count, crafting, quest or logout primitives: intentional use is permitted.
class InventoryLock {
public:
	static constexpr byte LOCK_RADIAL = 250;
	static constexpr byte UNLOCK_RADIAL = 251;

	static const char* message() {
		return "This item, its container, or an item inside it is locked. Unlock it before discarding, selling or giving it away.";
	}

	// Callers serialize user mutations on the owning player. Managed references
	// retain children while walking; the visited set also handles repeated slots.
	static bool isProtected(SceneObject* item) {
		if (item == nullptr) return false;
		std::unordered_set<SceneObject*> visited;
		ManagedReference<SceneObject*> ancestor = item;
		while (ancestor != nullptr && visited.insert(ancestor.get()).second) {
			if (ancestor->isDisposalLocked()) return true;
			ancestor = ancestor->getParent().get();
		}
		visited.clear();
		std::vector<ManagedReference<SceneObject*>> pending{item};
		while (!pending.empty()) {
			auto current = pending.back();
			pending.pop_back();
			if (current == nullptr || !visited.insert(current.get()).second) continue;
			if (current->isDisposalLocked()) return true;
			for (int i = 0; i < current->getContainerObjectsSize(); ++i)
				pending.push_back(current->getContainerObject(i));
			for (int i = 0; i < current->getSlottedObjectsSize(); ++i)
				pending.push_back(current->getSlottedObject(i));
		}
		return false;
	}

	static bool canManage(CreatureObject* player, SceneObject* item) {
		if (player == nullptr || !player->isPlayerCreature() || item == nullptr ||
			!item->isTangibleObject() || item->isCreatureObject() || item->isBuildingObject() ||
			item->isCellObject() || item->isClientObject() || !item->isASubChildOf(player)) return false;
		for (const char* slot : {"inventory", "bank", "datapad", "mission_bag", "default_weapon", "hair"})
			if (item == player->getSlottedObject(slot)) return false;
		// Never expose prototype/ingredient/template internals as lockable items.
		for (auto parent = item->getParent().get(); parent != nullptr && parent != player;
			 parent = parent->getParent().get()) {
			if (parent->isCraftingTool() || parent->isFactoryCrate() || parent->isManufactureSchematic()) return false;
		}
		return true;
	}

	static bool change(CreatureObject* player, SceneObject* item, bool locked) {
		if (player == nullptr || item == nullptr) return false;
		Locker ownerLocker(player);
		Locker itemLocker(item, player);
		if (!canManage(player, item)) return false;
		item->setDisposalLocked(locked);
		player->sendSystemMessage(locked
			? "Item locked against disposal. Normal use, crafting and quest turn-ins can still consume it."
			: "Item unlocked. Original trade and ownership restrictions still apply.");
		return true;
	}

	static bool canUserTransfer(CreatureObject* player, SceneObject* item, SceneObject* destination) {
		if (!isProtected(item)) return true;
		// Only personal rearrangement/equipment/bank transfers are exempt. Scripted
		// quest transfers and crafting use their existing non-user transfer APIs.
		return player != nullptr && item != nullptr && destination != nullptr &&
			item->isASubChildOf(player) &&
			(destination == player || destination->isASubChildOf(player));
	}

	// Caller holds the owning player's lock. This is the actual /wipeItems loop,
	// shared here so its termination and destruction calls can be regression-tested.
	static int wipeInventory(SceneObject* inventory, int& retained) {
		retained = 0;
		int removed = 0;
		if (inventory == nullptr) return removed;
		for (int i = inventory->getContainerObjectsSize() - 1; i >= 0; --i) {
			ManagedReference<SceneObject*> item = inventory->getContainerObject(i);
			if (item == nullptr) continue;
			Locker itemLocker(item);
			if (isProtected(item)) { ++retained; continue; }
			item->destroyObjectFromWorld(true);
			item->destroyObjectFromDatabase(true);
			++removed;
		}
		return removed;
	}

	// Synchronous, revalidated sale. The old Lua payout + delayed deletion allowed
	// stale selections and a lock applied between credit and destruction.
	static int sellJunk(CreatureObject* player, SceneObject* item, int multiplier) {
		if (player == nullptr || !player->isPlayerCreature() || item == nullptr || multiplier < 1 || multiplier > 1000)
			return 0;
		Locker ownerLocker(player);
		Locker itemLocker(item, player);
		auto inventory = player->getSlottedObject("inventory");
		auto tangible = item->asTangibleObject();
		if (inventory == nullptr || item->getParent().get() != inventory || tangible == nullptr ||
			isProtected(item) || item->isNoTrade() || item->getContainerObjectsSize() != 0 ||
			tangible->getJunkValue() <= 0 || !tangible->getCraftersName().isEmpty() ||
			tangible->isBroken() || tangible->isSliced()) return 0;
		int64 value = int64(tangible->getJunkValue()) * multiplier;
		if (value > std::numeric_limits<int>::max() - int64(player->getCashCredits())) return 0;
		item->destroyObjectFromWorld(true);
		if (item->getParent() != nullptr) return 0;
		item->destroyObjectFromDatabase(true);
		TransactionLog transaction(TrxCode::JUNKDEALER, player, uint(value), true);
		player->addCashCredits(int(value), true);
		return int(value);
	}
};

#endif
