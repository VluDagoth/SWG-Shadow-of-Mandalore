#ifndef VLU_PLAYER_BOUNTY_ELIGIBILITY_H_
#define VLU_PLAYER_BOUNTY_ELIGIBILITY_H_

#include "server/zone/objects/player/PlayerObject.h"

// Staff permissions do not confer bounty immunity or prevent funding. Character
// identity, duel rules and payment validation remain with their existing callers.
inline bool eligiblePlayerBountyAccounts(PlayerObject* payer, PlayerObject* target) {
	return payer != nullptr && target != nullptr &&
		payer->getAccountID() != target->getAccountID();
}

#endif
