/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef SHOWFACTIONINFORMATIONCOMMAND_H_
#define SHOWFACTIONINFORMATIONCOMMAND_H_

#include "server/zone/objects/player/FactionPointBalance.h"

class ShowFactionInformationCommand : public QueueCommand {
public:

	ShowFactionInformationCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		auto player = creature->getPlayerObject();
		if (player == nullptr) return GENERALERROR;
		auto faction = arguments.toString().trim().toLowerCase();
		if (faction.isEmpty()) {
			for (const char* name : {"rebel", "imperial", "death_watch", "black_sun"})
				creature->sendSystemMessage(String(name) + " standing: " + FactionPointBalance::text(player, name));
		} else if (player->getFactionStandingList()->contains(faction)) {
			creature->sendSystemMessage(faction + " standing: " + FactionPointBalance::text(player, faction));
		} else {
			creature->sendSystemMessage("No recorded standing for that faction.");
		}
		return SUCCESS;
	}

};

#endif //SHOWFACTIONINFORMATIONCOMMAND_H_
