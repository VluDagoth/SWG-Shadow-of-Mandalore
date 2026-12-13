#include "PersonalJediTrialContainerComponent.h"

#include "server/zone/managers/jedi/PersonalJediTrialWorldService.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/scene/variables/ContainerPermissions.h"

bool PersonalJediTrialContainerComponent::checkContainerPermission(
		SceneObject* sceneObject, CreatureObject* creature, uint16 permission) const {
	if (permission != ContainerPermissions::WALKIN)
		return StructureContainerComponent::checkContainerPermission(
				sceneObject, creature, permission);
	return PersonalJediTrials::WorldService::instance().allowsAscensionEntry(
			sceneObject, creature);
}

int PersonalJediTrialContainerComponent::notifyObjectInserted(
		SceneObject* sceneObject, SceneObject* object) const {
	const int result = StructureContainerComponent::notifyObjectInserted(
			sceneObject, object);
	CreatureObject* creature = object == nullptr ? nullptr : object->asCreatureObject();
	if (creature != nullptr && creature->isPlayerCreature())
		PersonalJediTrials::WorldService::instance().ascensionCellEntered(
				sceneObject, creature);
	return result;
}
