#ifndef PVPDAMAGEPOLICY_H_
#define PVPDAMAGEPOLICY_H_

namespace PvpDamagePolicy {
	constexpr float weaponMultiplier(bool playerAttacker, bool playerDefender,
			bool forceAttack, bool jediWeapon, bool meleeWeapon) {
		if (!playerAttacker || !playerDefender || forceAttack)
			return 1.f;

		return (jediWeapon || meleeWeapon) ? 0.75f : 0.25f;
	}
}

#endif /* PVPDAMAGEPOLICY_H_ */
