#ifndef MASTERSFOCUSPOLICY_H_
#define MASTERSFOCUSPOLICY_H_

namespace MastersFocusPolicy {
constexpr int bypassPercent = 30;

constexpr bool isQualifyingStrike(bool playerAttacker, bool playerDefender,
		bool forceAttack, bool jediWeapon, bool saberAbility) {
	return playerAttacker && playerDefender && !forceAttack && jediWeapon &&
			saberAbility;
}

constexpr bool hasRequiredRank(int authoritativeRank) {
	return authoritativeRank >= 0;
}

constexpr bool bypassesDefenses(int percentileRoll) {
	return percentileRoll >= 0 && percentileRoll < bypassPercent;
}
}

#endif /* MASTERSFOCUSPOLICY_H_ */
