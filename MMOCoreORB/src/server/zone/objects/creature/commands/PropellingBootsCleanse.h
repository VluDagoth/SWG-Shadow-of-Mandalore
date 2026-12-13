#ifndef VLU_PROPELLING_BOOTS_CLEANSE_H_
#define VLU_PROPELLING_BOOTS_CLEANSE_H_

#include "templates/params/creature/CreatureState.h"

// Kept separate so the command's exact cleanup sequence can be regression tested.
template <typename Creature>
void cleansePropellingBootsStates(Creature* creature) {
	// DOTs own ticking effects independently of ordinary StateBuffs.
	creature->clearDots();
	const uint64 removableStates[] = {
		CreatureState::STUNNED, CreatureState::BLINDED, CreatureState::DIZZY,
		CreatureState::INTIMIDATED, CreatureState::IMMOBILIZED, CreatureState::FROZEN,
		CreatureState::POISONED, CreatureState::BLEEDING, CreatureState::DISEASED,
		CreatureState::ONFIRE
	};
	for (const auto state : removableStates) {
		if (creature->hasState(state)) {
			// Directly-set states need not have a backing buff. Do not use the
			// remover that asserts that a StateBuff cleared the state for us.
			creature->removeBuff(Long::hashCode(state));
			creature->clearState(state);
		}
	}
}

#endif
