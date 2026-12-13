#pragma once

#include "server/zone/objects/structure/components/StructureContainerComponent.h"

// Installed only on the temporary Ascension bunker and its cells. The component
// delegates owner/generation/phase authority to the native trial service and does
// not inherit Enclave council, rank, pet-storage, or God-mode exceptions.
class PersonalJediTrialContainerComponent : public StructureContainerComponent {
public:
	bool checkContainerPermission(SceneObject* sceneObject,
			CreatureObject* creature, uint16 permission) const override;
	int notifyObjectInserted(SceneObject* sceneObject,
			SceneObject* object) const override;
};
