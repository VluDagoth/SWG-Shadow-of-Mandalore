#pragma once

namespace VluLockedContainerPolicy {
	// System::random(99) is inclusive: exactly two of its 100 outcomes qualify.
	inline bool drops(int roll) {
		return roll >= 0 && roll < 2;
	}

	inline bool eligible(bool dead, bool pet, bool hasPetDeed, bool combatNpc) {
		return dead && !pet && !hasPetDeed && combatNpc;
	}
}
