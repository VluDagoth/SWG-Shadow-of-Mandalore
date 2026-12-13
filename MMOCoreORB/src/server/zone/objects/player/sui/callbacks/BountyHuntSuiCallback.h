#ifndef PLAYER_BH_SUI_CALLBACK
#define PLAYER_BH_SUI_CALLBACK
#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/managers/mission/PlayerBountyFunding.h"

class BountyHuntSuiCallback : public SuiCallback {
	uint64 targetID;
public:
	BountyHuntSuiCallback(ZoneServer* server, uint64 id) : SuiCallback(server), targetID(id) {}
	void run(CreatureObject* creature, SuiBox* box, uint32 eventIndex, Vector<UnicodeString>*) {
		if (creature == nullptr || box == nullptr || eventIndex != 0) return;
		// Resolve the server-recorded killer, never a client-supplied target.
		ManagedReference<CreatureObject*> target = server->getObject(targetID).castTo<CreatureObject*>();
		if (target == nullptr) {
			creature->sendSystemMessage("The bounty target is unavailable. No credits were charged.");
			return;
		}
		fundPlayerBounty(creature, target, PlayerBountyFundingPolicy::minimum, true);
	}
};
#endif
