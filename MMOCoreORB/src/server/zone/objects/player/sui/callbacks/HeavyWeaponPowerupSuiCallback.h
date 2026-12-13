#ifndef VLU_HEAVY_WEAPON_POWERUP_SUI_CALLBACK_H
#define VLU_HEAVY_WEAPON_POWERUP_SUI_CALLBACK_H

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/tangible/powerup/PowerupObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/commands/QueueCommand.h"
#include "server/zone/objects/creature/commands/ApplyPowerupCommand.h"

// The stock client's drag/drop whitelist excludes heavy weapons. This radial
// reaches the ordinary applyPowerup command without spoofing the weapon type.
class HeavyWeaponPowerupSuiCallback : public SuiCallback {
protected:
	int applySelected(CreatureObject* player, uint64 powerupID, WeaponObject* weapon) {
		// Resolve from the same main inventory shown in the dialog, not the
		// global object registry. A moved, traded, bagged or deleted item must
		// not remain usable through an old selection.
		auto inventory = player->getSlottedObject("inventory");
		if (inventory == nullptr)
			return ApplyPowerupCommand::GENERALERROR;
		auto powerup = inventory->getContainerObject(powerupID).castTo<PowerupObject*>();
		if (powerup == nullptr || powerup->getParent().get() != inventory)
			return ApplyPowerupCommand::GENERALERROR;
		Locker weaponLocker(weapon, player);
		return ApplyPowerupCommand::applyToWeapon(player, powerup, weapon);
	}
public:
	// The Pre-CU client defines 0-110 as client actions. 111 is SERVER_MENU1.
	static constexpr byte RADIAL_ID = 111;

	HeavyWeaponPowerupSuiCallback(ZoneServer* server) : SuiCallback(server) {}

	static bool eligibleWeapon(CreatureObject* player, WeaponObject* weapon) {
		if (player == nullptr || weapon == nullptr || !player->isPlayerCreature() ||
				weapon->hasPowerup() || weapon->isJediWeapon() ||
				!(VluHeavyWeaponCompatibility::charged(true, weapon) || weapon->isSpecialHeavyWeapon()))
			return false;
		auto inventory = player->getSlottedObject("inventory");
		return inventory != nullptr && weapon != player->getSlottedObject("default_weapon") &&
				(weapon->getParent().get() == player || weapon->getParent().get() == inventory);
	}

	void run(CreatureObject* player, SuiBox* sui, uint32 eventIndex, Vector<UnicodeString>* args) override {
		if (player == nullptr || sui == nullptr || !sui->isListBox() ||
				eventIndex != 0)
			return;
		if (args == nullptr || args->size() < 1) {
			player->sendSystemMessage("No ranged powerup was selected.");
			return;
		}
		auto weapon = sui->getUsingObject().get().castTo<WeaponObject*>();
		if (!eligibleWeapon(player, weapon)) {
			player->sendSystemMessage("That weapon cannot accept a ranged powerup in its current state.");
			return;
		}
		// This dialog has OK/Cancel only. SuiListBox::generateMessage requests
		// SelectedRow FIRST and caption Text SECOND; the caption is never an
		// item index. Do not infer a different layout from untrusted contents.
		const String selected = args->get(0).toString();
		if (selected.isEmpty() || selected.length() > 6) {
			player->sendSystemMessage("That ranged powerup selection is no longer valid.");
			return;
		}
		for (int i = 0; i < selected.length(); ++i)
			if (selected.charAt(i) < '0' || selected.charAt(i) > '9') {
				player->sendSystemMessage("That ranged powerup selection is no longer valid.");
				return;
			}
		const int index = Integer::valueOf(selected);
		auto list = cast<SuiListBox*>(sui);
		if (index < 0 || index >= list->getMenuSize()) {
			player->sendSystemMessage("That ranged powerup selection is no longer valid.");
			return;
		}
		const uint64 powerupID = list->getMenuObjectID(index);
		if (powerupID == 0) {
			player->sendSystemMessage("That ranged powerup is no longer available.");
			return;
		}
		// SuiManager already owns the player lock. The shared application path
		// rechecks ownership, permission, type, state and existing powerup while
		// the weapon is locked, including items moved/deleted since list creation.
		if (applySelected(player, powerupID, weapon) != ApplyPowerupCommand::SUCCESS)
			player->sendSystemMessage("The selected ranged powerup could not be applied.");
	}
};

#endif
