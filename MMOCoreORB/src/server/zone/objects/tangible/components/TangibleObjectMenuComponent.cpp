/*
 * TangibleObjectMenuComponent.cpp
 *
 *  Created on: 26/05/2011
 *      Author: victor
 */

#include "TangibleObjectMenuComponent.h"
#include "server/zone/objects/player/sessions/SlicingSession.h"
#include "server/zone/packets/object/ObjectMenuResponse.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/stringid/StringIdManager.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/managers/loot/LootManager.h"
#include "server/zone/managers/loot/LootGroupMap.h"
#include "server/zone/objects/tangible/ticket/TicketObject.h"
#include "server/zone/managers/planet/PlanetManager.h"
#include "server/zone/managers/planet/PlanetTravelPoint.h"
#include "server/zone/Zone.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/player/sui/colorbox/SuiColorBox.h"
#include "server/zone/objects/player/sui/callbacks/ColorArmorSuiCallback.h"
#include "templates/customization/AssetCustomizationManagerTemplate.h"

void TangibleObjectMenuComponent::fillObjectMenuResponse(SceneObject* sceneObject, ObjectMenuResponse* menuResponse, CreatureObject* player) const {
	ObjectMenuComponent::fillObjectMenuResponse(sceneObject, menuResponse, player);

	uint32 gameObjectType = sceneObject->getGameObjectType();

	if (!sceneObject->isTangibleObject())
		return;

	TangibleObject* tano = cast<TangibleObject*>( sceneObject);

	// Figure out what the object is and if its able to be Sliced.
	if(tano->isSliceable() && !tano->isSecurityTerminal()) { // Check to see if the player has the correct skill level

		bool hasSkill = true;
		ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");

		if ((gameObjectType == SceneObjectType::PLAYERLOOTCRATE) && !player->hasSkill("combat_smuggler_novice"))
			hasSkill = false;
		else if (sceneObject->isContainerObject())
			hasSkill = false; // Let the container handle our slice menu
		else if (sceneObject->isMissionTerminal() && !player->hasSkill("combat_smuggler_slicing_01"))
			hasSkill = false;
		else if (sceneObject->isWeaponObject() && (!inventory->hasObjectInContainer(sceneObject->getObjectID()) || !player->hasSkill("combat_smuggler_slicing_02")))
			hasSkill = false;
		else if (sceneObject->isArmorObject() && (!inventory->hasObjectInContainer(sceneObject->getObjectID()) || !player->hasSkill("combat_smuggler_slicing_03")))
			hasSkill = false;

		if(hasSkill)
			menuResponse->addRadialMenuItem(69, 3, "@slicing/slicing:slice"); // Slice
	}

	if(player->getPlayerObject() != nullptr && player->getPlayerObject()->isPrivileged()) {
		/// Viewing components used to craft item, for admins
		ManagedReference<SceneObject*> container = tano->getSlottedObject("crafted_components");
		if(container != nullptr) {

			if(container->getContainerObjectsSize() > 0) {

				SceneObject* satchel = container->getContainerObject(0);

				if(satchel != nullptr && satchel->getContainerObjectsSize() > 0) {
					menuResponse->addRadialMenuItem(79, 3, "@ui_radial:ship_manage_components"); // View Components
				}
			}
		}
	}

	WearableObject* wearable = cast<WearableObject*>(tano);
	if (wearable != nullptr)
	if (wearable->hasSeaRemovalTool(player, false) ==  true)
	if (wearable->isWearableObject() || wearable->isArmorObject()){
		VectorMap<String, int>* mods = wearable->getWearableSkillMods();
			if (mods->size() > 0)
				menuResponse->addRadialMenuItem(89,3,"Extract Skill Mods");
		}
	

	ManagedReference<SceneObject*> parent = tano->getParent().get();
	if (parent != nullptr && parent->getGameObjectType() == SceneObjectType::STATICLOOTCONTAINER) {
		menuResponse->addRadialMenuItem(10, 3, "@ui_radial:item_pickup"); //Pick up
	}

	// Instant travel option (for now, testing) - lets a ticket be used from anywhere instead
	// of requiring the player to physically board a shuttle at a travel point.
	if (tano->isTicketObject()) {
		menuResponse->addRadialMenuItem(90, 3, "Travel Now");
	}

	// "Modify Color" - moved here from ArmorObjectMenuComponent so it applies to all
	// wearables (clothing, robes, etc), not just items using that specific component.
	if (tano->isWearableObject()) {
		bool canModifyColor = false;

		if (parent != nullptr && parent->isCellObject()) {
			ManagedReference<SceneObject*> obj = parent->getParent().get();

			if (obj != nullptr && obj->isBuildingObject()) {
				BuildingObject* buio = cast<BuildingObject*>(obj.get());

				if (buio->isOnAdminList(player))
					canModifyColor = true;
			}
		} else if (tano->isASubChildOf(player)) {
			canModifyColor = true;
		}

		if (canModifyColor && (parent == nullptr || !parent->isPlayerCreature())) {
			menuResponse->addRadialMenuItem(81, 3, "Modify Color");
		}
	}
}

int TangibleObjectMenuComponent::handleObjectMenuSelect(SceneObject* sceneObject, CreatureObject* player, byte selectedID) const {
	if (!sceneObject->isTangibleObject())
		return 0;

	TangibleObject* tano = cast<TangibleObject*>( sceneObject);


	if (selectedID == 69 && player->hasSkill("combat_smuggler_novice") ) { // Slice [PlayerLootCrate]
		if (player->containsActiveSession(SessionFacadeType::SLICING)) {
			player->sendSystemMessage("@slicing/slicing:already_slicing");
			return 0;
		}

		//Create Session
		ManagedReference<SlicingSession*> session = new SlicingSession(player);
		session->initalizeSlicingMenu(player, tano);

		return 0;
	} else if (selectedID == 79) { // See components (admin)
		if(player->getPlayerObject() != nullptr && player->getPlayerObject()->isPrivileged()) {

			SceneObject* container = tano->getSlottedObject("crafted_components");
			if(container != nullptr) {

				if(container->getContainerObjectsSize() > 0) {

					SceneObject* satchel = container->getContainerObject(0);

					if(satchel != nullptr) {

						satchel->sendWithoutContainerObjectsTo(player);
						satchel->openContainerTo(player);

					} else {
						player->sendSystemMessage("There is no satchel this container");
					}
				} else {
					player->sendSystemMessage("There are no items in this container");
				}
			} else {
				player->sendSystemMessage("There is no component container in this object");
			}
		}

		return 0;
	} else if (selectedID == 89) { //Remove SEA Mods from wearable
		
		WearableObject* wearable = cast<WearableObject*>(tano);
		ManagedReference<SceneObject*> sea = NULL;
		bool convertedMods = false;
		ManagedReference<SceneObject*> inventory = player->getSlottedObject("inventory");
			if (wearable != nullptr && inventory != nullptr) { //safety Checks

			if (wearable->hasSeaRemovalTool(player, false) ==  false){ //They need the tool
				player->sendSystemMessage("This requires a specialzied skill enhancing attachment removal tool.");
				return 0;
			}

			if (wearable->isWearableObject() || wearable->isArmorObject()){
				if (wearable->isEquipped()){
				player->sendSystemMessage("You must first un-equip the item.");
				return 0;
				}
				VectorMap<String, int>* mods = wearable->getWearableSkillMods();
					if (mods->size() > 0){	//If the item has no mods we're done
						ManagedReference<LootManager*> lootManager = player->getZoneServer()->getLootManager();		
						int i,j;
						LootGroupMap* lootGroupMap = LootGroupMap::instance();
						Reference<const LootItemTemplate*> itemTemplate = NULL;
						String objectTemplate = "";
						objectTemplate = sceneObject->getObjectTemplate()->getFullTemplateString();
						
						//error("ObjectTempate = " + objectTemplate);
						if (wearable->isArmorObject() || 
						 objectTemplate == "object/tangible/wearables/armor/padded/armor_padded_s01_belt.iff"  || 
						 objectTemplate == "object/tangible/wearables/armor/zam/armor_zam_wesell_belt.iff"){
							//error("Detected as armor or belt");
							itemTemplate = lootGroupMap->getLootItemTemplate("attachment_armor");
						}
						else{
							//error("detect as clothing");
							itemTemplate = lootGroupMap->getLootItemTemplate("attachment_clothing");
						}
						if (lootGroupMap == nullptr){
						error("Invalid loot template");
						return 0;
						}
						for (i=0;i<mods->size();i++){//Remove skill mods from item and create tapes
							
							String modKey = mods->elementAt(i).getKey();

							sea = lootManager->createLootAttachment(itemTemplate,modKey, mods->elementAt(i).getValue()); 

							if (sea != nullptr){
								Attachment* attachment = cast<Attachment*>(sea.get());
								
								if (attachment != nullptr){
									Locker objLocker(attachment);
									if (inventory->transferObject(sea, -1, true, true)) { //Transfer tape to player inventory
										inventory->broadcastObject(sea, true);
									} else {
										sea->destroyObjectFromDatabase(true);
										error("Unable to place Skill Attachment in player's inventory!");
										return false;
									}
									
								}
								
							}
						}
						//Destroy item now that tapes have been generated
						if (wearable->hasSeaRemovalTool(player,true) ==  true)
							player->sendSystemMessage("Your SEA Tool has been consumed in the process.");
						wearable->destroyObjectFromWorld(true);
						wearable->destroyObjectFromDatabase(true);		
						player->sendSystemMessage("Removing SEA");
						if (convertedMods)
							player->sendSystemMessage("Old skill mods were converted to new skill mods.");
					}
			}
		}


	return 0;
	} else if (selectedID == 90 && tano->isTicketObject()) { // Travel Now (instant travel, for now, testing)
		TicketObject* ticket = cast<TicketObject*>(tano);

		if (!ticket->isASubChildOf(player)) {
			return 0;
		}

		String arrivalPlanet = ticket->getArrivalPlanet();
		String arrivalPointName = ticket->getArrivalPoint();

		ManagedReference<Zone*> arrivalZone = player->getZoneServer()->getZone(arrivalPlanet);

		if (arrivalZone == nullptr) {
			player->sendSystemMessage("@travel:route_not_available"); //This ticket's route is no longer available.
			return 0;
		}

		Reference<PlanetTravelPoint*> arrivalPoint = arrivalZone->getPlanetManager()->getPlanetTravelPoint(arrivalPointName);

		if (arrivalPoint == nullptr) {
			player->sendSystemMessage("@travel:route_not_available");
			return 0;
		}

		if (player->isRidingMount()) {
			player->sendSystemMessage("@travel:no_pets"); //You cannot board the shuttle when you are riding on a pet or in a vehicle.
			return 0;
		}

		Coordinate p;
		p.initializePosition(arrivalPoint->getArrivalPosition());
		p.randomizePosition(3);

		player->switchZone(arrivalZone->getZoneName(), p.getPositionX(), p.getPositionZ(), p.getPositionY(), 0);

		Locker ticketLocker(ticket);

		ticket->destroyObjectFromWorld(true);
		ticket->destroyObjectFromDatabase(true);

		return 0;
	} else if (selectedID == 81 && tano->isWearableObject()) { // Modify Color
		ManagedReference<SceneObject*> parent = tano->getParent().get();

		if (parent != nullptr && parent->isPlayerCreature()) {
			player->sendSystemMessage("@armor_rehue:equipped");
			return 0;
		}

		if (parent != nullptr && parent->isCellObject()) {
			ManagedReference<SceneObject*> obj = parent->getParent().get();

			if (obj != nullptr && obj->isBuildingObject()) {
				BuildingObject* buio = cast<BuildingObject*>(obj.get());

				if (!buio->isOnAdminList(player))
					return 0;
			}
		} else if (!tano->isASubChildOf(player)) {
			return 0;
		}

		ZoneServer* server = player->getZoneServer();

		if (server != nullptr) {
			String appearanceFilename = sceneObject->getObjectTemplate()->getAppearanceFilename();
			const bool isCrusaderArmor =
				appearanceFilename.contains("appearance/armor_mandalorian_imperial_") ||
				appearanceFilename.contains("appearance/armor_mandalorian_rebel_");
			VectorMap<String, Reference<CustomizationVariable*> > variables;
			AssetCustomizationManagerTemplate::instance()->getCustomizationVariables(appearanceFilename.hashCode(), variables, false);
			Vector<String> colorVariables;

			for (int i = 0; i < variables.size(); i++) {
				String varkey = variables.elementAt(i).getKey();

				if (varkey.contains("color"))
					colorVariables.add(varkey);
			}

			// The Crusader armor appearances expose these channels in their shaders,
			// but are not present in the stock server customization asset map. Keep
			// the fallback restricted to their stable compatibility appearance IDs.
			if (colorVariables.isEmpty() && isCrusaderArmor) {
				colorVariables.add("/private/index_color_1");
				colorVariables.add("/private/index_color_2");
			}

			// The imported templates created both existing and newly crafted
			// Crusader pieces with an empty customization string. Seed the two
			// shader-backed channels when the owner first opens Modify Color so
			// the client has real per-object variables to target and persist.
			if (isCrusaderArmor && tano->getCustomizationVariables()->getSize() == 0) {
				tano->setCustomizationVariable("/private/index_color_1", 0, false);
				tano->setCustomizationVariable("/private/index_color_2", 0, true);
			}

			for (int i = 0; i < colorVariables.size(); ++i) {
				ManagedReference<SuiColorBox*> cbox = new SuiColorBox(player, SuiWindowType::COLOR_ARMOR);
				cbox->setCallback(new ColorArmorSuiCallback(server));
				cbox->setColorPalette(colorVariables.get(i));
				cbox->setUsingObject(sceneObject);
				cbox->setPromptTitle("Color " + String::valueOf(i + 1));

				ManagedReference<PlayerObject*> ghost = player->getPlayerObject();
				ghost->addSuiBox(cbox);
				player->sendMessage(cbox->generateMessage());
			}
		}

		return 0;
	} else
		return ObjectMenuComponent::handleObjectMenuSelect(sceneObject, player, selectedID);

}
