#ifndef VLU_PLACE_BOUNTY_COMMAND_H_
#define VLU_PLACE_BOUNTY_COMMAND_H_
#include "server/zone/managers/mission/PlayerBountyFunding.h"
#include "server/zone/managers/player/PlayerManager.h"
#include <sstream>

class PlaceBountyCommand : public QueueCommand {
public:
	PlaceBountyCommand(const String& name, ZoneProcessServer* server) : QueueCommand(name, server) {}
	int doQueueCommand(CreatureObject* creature, const uint64&, const UnicodeString& arguments) const {
		if (!creature->isPlayerCreature()) return GENERALERROR;
		std::istringstream input(arguments.toString().toCharArray());
		std::string name, amountText, extra;
		int amount = PlayerBountyFundingPolicy::minimum;
		if (!(input >> name) || ((input >> amountText) &&
				!PlayerBountyFundingPolicy::parseAmount(amountText, amount)) || (input >> extra)) {
			creature->sendSystemMessage("Usage: /placebounty <character-first-name> [credits]. Default/minimum: 50,000 credits; total reward limit: 950,000.");
			return GENERALERROR;
		}
		auto zoneServer = creature->getZoneServer();
		auto players = zoneServer == nullptr ? nullptr : zoneServer->getPlayerManager();
		if (players == nullptr) return GENERALERROR;
		ManagedReference<CreatureObject*> target = players->getPlayer(String(name.c_str()));
		if (target == nullptr || target == creature) {
			creature->sendSystemMessage("No eligible character found. Use another player's character first name, not their account name.");
			return GENERALERROR;
		}
		return fundPlayerBounty(creature, target, amount) ? SUCCESS : GENERALERROR;
	}
};
#endif
