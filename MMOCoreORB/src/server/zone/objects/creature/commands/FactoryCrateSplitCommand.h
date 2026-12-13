/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef FACTORYCRATESPLITCOMMAND_H_
#define FACTORYCRATESPLITCOMMAND_H_

#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/factorycrate/FactoryCrate.h"
#include "server/zone/objects/tangible/component/Component.h"

class FactoryCrateSplitCommand : public QueueCommand {
public:

	FactoryCrateSplitCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		StringTokenizer tokenizer(arguments.toString());

		if (!tokenizer.hasMoreTokens())
			return INVALIDPARAMETERS;

		int newStackSize = tokenizer.getIntToken();

		if (newStackSize < 1)
			return GENERALERROR;

		ManagedReference<SceneObject*> targetObject = server->getZoneServer()->getObject(target);
		ManagedReference<FactoryCrate*> factoryCrate = targetObject.castTo<FactoryCrate*>();
		ManagedReference<Component*> component = targetObject.castTo<Component*>();

		if (!creature->isPlayerCreature() ||
				(factoryCrate == nullptr && (component == nullptr || !component->isSplittableComponent())))
			return INVALIDTARGET;

		SceneObject* splitObject = factoryCrate != nullptr ? factoryCrate->asSceneObject() : component->asSceneObject();

		if (!splitObject->isASubChildOf(creature)) {
			creature->sendSystemMessage("@container_error_message:container08");
			return INVALIDTARGET;
		}

		Locker locker(splitObject, creature);

		ManagedReference<SceneObject*> objectsParent = splitObject->getParent().get();


		if(objectsParent == nullptr)
			return GENERALERROR;

		if (objectsParent->isCellObject()) {

			ManagedReference<BuildingObject*> building = cast<BuildingObject*>( objectsParent->getParent().get().get());

			if (!building->isOnAdminList(creature)) {
				return GENERALERROR;
			}
		}

		if(objectsParent->getContainerVolumeLimit() - objectsParent->getContainerObjectsSize() < 1){
			creature->sendSystemMessage("@treasure_map/treasure_map:sys_inventory_full");
			return GENERALERROR;
		}

		if (factoryCrate != nullptr)
			factoryCrate->split(newStackSize);
		else
			component->split(newStackSize);

		return SUCCESS;
	}

};

#endif //FACTORYCRATESPLITCOMMAND_H_
