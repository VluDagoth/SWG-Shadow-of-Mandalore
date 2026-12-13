/*
 * WeaponObjectMenuComponent.cpp
 *
 *  Created on: 3/11/2012
 *      Author: kyle
 */

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/powerup/PowerupObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "WeaponObjectMenuComponent.h"
#include "server/zone/packets/object/ObjectMenuResponse.h"
#include "server/zone/objects/player/sessions/SlicingSession.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/player/sui/callbacks/HeavyWeaponPowerupSuiCallback.h"

void WeaponObjectMenuComponent::fillObjectMenuResponse(SceneObject* sceneObject, ObjectMenuResponse* menuResponse, CreatureObject* player) const {

	if (!sceneObject->isTangibleObject())
		return;

	ManagedReference<WeaponObject*> weapon = cast<WeaponObject*>(sceneObject);
	if(weapon == nullptr)
		return;

	if(weapon->isASubChildOf(player)) {

		if(weapon->hasPowerup()) {
			menuResponse->addRadialMenuItem(71, 3, "@powerup:mnu_remove_powerup"); // Remove Powerup
		}
		else if (HeavyWeaponPowerupSuiCallback::eligibleWeapon(player, weapon)) {
			menuResponse->addRadialMenuItem(HeavyWeaponPowerupSuiCallback::RADIAL_ID, 3, "Apply Ranged Powerup");
		}

		if(weapon->getConditionDamage() > 0 && weapon->canRepair(player)) {
			menuResponse->addRadialMenuItem(70, 3, "@sui:repair"); // Slice
		}
	}

	TangibleObjectMenuComponent::fillObjectMenuResponse(sceneObject, menuResponse, player);

}

int WeaponObjectMenuComponent::handleObjectMenuSelect(SceneObject* sceneObject, CreatureObject* player, byte selectedID) const {
	if (!sceneObject->isTangibleObject())
		return 0;

	ManagedReference<WeaponObject*> weapon = cast<WeaponObject*>(sceneObject);
	if(weapon == nullptr)
		return 1;

	if(weapon->isASubChildOf(player)) {
		if (selectedID == HeavyWeaponPowerupSuiCallback::RADIAL_ID) {
			if (!HeavyWeaponPowerupSuiCallback::eligibleWeapon(player, weapon))
				return 0;

			auto ghost = player->getPlayerObject();
			auto inventory = player->getSlottedObject("inventory");
			if (ghost == nullptr || inventory == nullptr)
				return 0;

			ManagedReference<SuiListBox*> box = new SuiListBox(player);
			box->setUsingObject(weapon);
			box->setCallback(new HeavyWeaponPowerupSuiCallback(nullptr));
			box->setPromptTitle("Apply Ranged Powerup");
			box->setPromptText("Select a ranged powerup from your main inventory. Move powerups out of bags before opening this list.");
			for (int i = 0; i < inventory->getContainerObjectsSize(); ++i) {
				auto pup = inventory->getContainerObject(i).castTo<PowerupObject*>();
				if (pup != nullptr && pup->isRanged() &&
						pup->checkContainerPermission(player, ContainerPermissions::MOVECONTAINER))
					box->addMenuItem(pup->getDisplayedName() + " [" + String::valueOf(pup->getUses()) + " uses]", pup->getObjectID());
			}
			if (box->getMenuSize() == 0) {
				player->sendSystemMessage("No ranged powerups found in your main inventory.");
				return 0;
			}
			box->setCancelButton(true, "@cancel");
			ghost->addSuiBox(box);
			player->sendMessage(box->generateMessage());
			return 0;
		}

		if (selectedID == 69 && player->hasSkill("combat_smuggler_slicing_02")) {
			if (weapon->isSliced()) {
				player->sendSystemMessage("@slicing/slicing:already_sliced");
				return 0;
			}

			ManagedReference<Facade*> facade = player->getActiveSession(SessionFacadeType::SLICING);
			ManagedReference<SlicingSession*> session = dynamic_cast<SlicingSession*>(facade.get());

			if (session != nullptr) {
				player->sendSystemMessage("@slicing/slicing:already_slicing");
				return 0;
			}

			//Create Session
			session = new SlicingSession(player);
			session->initalizeSlicingMenu(player, weapon);

			return 0;

		}

		if(selectedID == 70) {

			weapon->repair(player);
			return 1;
		}

		if(selectedID == 71) {

			ManagedReference<PowerupObject*> pup = weapon->removePowerup();
			if(pup == nullptr)
				return 1;

			Locker locker(pup);

			pup->destroyObjectFromWorld( true );
			pup->destroyObjectFromDatabase( true );

			StringIdChatParameter message("powerup", "prose_remove_powerup"); //You detach your powerup from %TT.
			message.setTT(weapon->getDisplayedName()); 
			player->sendSystemMessage(message);

			return 1;
		}
	}

	return TangibleObjectMenuComponent::handleObjectMenuSelect(sceneObject, player, selectedID);
}
