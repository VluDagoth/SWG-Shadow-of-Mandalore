#ifndef VLU_PLAYER_BOUNTY_FUNDING_H_
#define VLU_PLAYER_BOUNTY_FUNDING_H_

#include "PlayerBountyFundingPolicy.h"
#include "PlayerBountyEligibility.h"
#include "server/zone/managers/mission/MissionManager.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"

// Caller holds payer's lock; the cross-lock helper preserves that contract.
inline bool fundPlayerBounty(CreatureObject* payer, CreatureObject* target, int amount, bool revenge = false) {
	if (payer == nullptr || target == nullptr || payer == target ||
			!payer->isPlayerCreature() || !target->isPlayerCreature()) return false;
	auto zoneServer = payer->getZoneServer();
	auto manager = zoneServer == nullptr ? nullptr : zoneServer->getMissionManager();
	if (manager == nullptr) {
		payer->sendSystemMessage("The bounty system is temporarily unavailable. No credits were charged.");
		return false;
	}
	int reward = 0;
	bool online = false;
	{
		Locker targetLocker(target, payer);
		auto payerGhost = payer->getPlayerObject();
		auto targetGhost = target->getPlayerObject();
		if (!eligiblePlayerBountyAccounts(payerGhost, targetGhost)) {
			payer->sendSystemMessage("Bounties require two player characters on different accounts.");
			return false;
		}
		const int currentReward = targetGhost->calculateBhReward();
		const int bank = payer->getBankCredits();
		const int cash = payer->getCashCredits();
		const uint64 legacy = target->getScreenPlayState("deathBounty");
		if (revenge) {
			if (amount != PlayerBountyFundingPolicy::minimum ||
					!PlayerBountyFundingPolicy::canFundRevenge(legacy, currentReward, bank, cash)) {
				payer->sendSystemMessage("Bounty not placed: insufficient credits or the target's bounty is already capped. No credits were charged.");
				return false;
			}
			target->setScreenPlayState("deathBounty", legacy + 1);
		} else {
			if (!PlayerBountyFundingPolicy::canFund(amount, currentReward, bank, cash)) {
				payer->sendSystemMessage("Bounty not placed: use at least 50,000 credits, have sufficient cash and bank funds, and keep the total reward at or below 950,000. No credits were charged.");
				return false;
			}
			const uint64 funded = target->getScreenPlayState("playerFundedBounty");
			if (funded > PlayerBountyFundingPolicy::maximumReward - amount) return false;
			target->setScreenPlayState("playerFundedBounty", funded + amount);
		}
		const int fromBank = Math::min(bank, amount);
		payer->subtractBankCredits(fromBank);
		payer->subtractCashCredits(amount - fromBank);
		reward = targetGhost->calculateBhReward();
		online = target->isOnline();
	}
	// Persistent target state is authoritative; login also rebuilds this index.
	manager->addPlayerToBountyList(target->getObjectID(), reward);
	manager->updatePlayerBountyReward(target->getObjectID(), reward);
	// Never publish a stale offline snapshot over a concurrent login. Newly
	// indexed offline targets are excluded by the actual creature-online check;
	// normal login/logout owns subsequent offline transitions.
	if (target->isOnline())
		manager->updatePlayerBountyOnlineStatus(target->getObjectID(), true);
	payer->sendSystemMessage(String::valueOf(amount) + " credits paid: bounty placed on " + target->getFirstName() + ".");
	if (online) target->sendSystemMessage("A player has funded a bounty on you.");
	return true;
}
#endif
