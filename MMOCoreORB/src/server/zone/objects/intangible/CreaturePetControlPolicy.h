#ifndef VLU_CREATURE_PET_CONTROL_POLICY_H_
#define VLU_CREATURE_PET_CONTROL_POLICY_H_

#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/intangible/PetControlDevice.h"
#include "server/zone/managers/creature/PetManager.h"

namespace CreaturePetControlPolicy {
inline bool countsForCreatureHandler(AiAgent* pet) {
	if (pet == nullptr || !pet->isCreature())
		return false;
	ManagedReference<PetControlDevice*> device =
		pet->getControlDevice().get().castTo<PetControlDevice*>();
	return device != nullptr && device->getPetType() == PetManager::CREATUREPET;
}
}
#endif
