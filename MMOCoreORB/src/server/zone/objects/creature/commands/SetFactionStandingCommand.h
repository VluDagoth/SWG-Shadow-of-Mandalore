/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef SETFACTIONSTANDINGCOMMAND_H_
#define SETFACTIONSTANDINGCOMMAND_H_

#include "server/zone/objects/player/FactionPointBalance.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/managers/faction/FactionManager.h"

class SetFactionStandingCommand : public QueueCommand {
public:

	SetFactionStandingCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	void sendInvalidParameterMessage(CreatureObject* creature) const {
		creature->sendSystemMessage("Invalid parameter. Format is /setFactionStanding <player> <faction name> <value>");
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {
		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		//make sure that the target is a player
		ManagedReference<SceneObject*> obj = server->getZoneServer()->getObject(target);

		if (obj == nullptr || !obj->isPlayerCreature() ) {
			sendInvalidParameterMessage(creature);
			return INVALIDTARGET;
		}

		CreatureObject* targetCreature = cast<CreatureObject*>( obj.get());

		if ( targetCreature == nullptr ) {
			sendInvalidParameterMessage(creature);
			return GENERALERROR;
		}

		Locker _locker(targetCreature, creature);

		UnicodeTokenizer tokenizer(arguments);
		tokenizer.setDelimeter(" ");

		// try to get the faction
		if (!tokenizer.hasMoreTokens()) {
			sendInvalidParameterMessage(creature);
			return INVALIDPARAMETERS;
		}

		String faction;
		tokenizer.getStringToken(faction);

		// check for valid rebel/imperial faction specification
		if (!FactionManager::instance()->isFaction(faction)) {
			sendInvalidParameterMessage(creature);
			return INVALIDPARAMETERS;
		}

		// get the amount of faction points
		if (!tokenizer.hasMoreTokens())
		{
			sendInvalidParameterMessage(creature);
			return INVALIDPARAMETERS;
		}

		String value;
		tokenizer.getStringToken(value);
		auto player = targetCreature->getPlayerObject();
		if (player == nullptr) return GENERALERROR;
		if (!FactionPointBalance::setWhole(player, faction, value)) {
			sendInvalidParameterMessage(creature);
			return INVALIDPARAMETERS;
		}
		creature->sendSystemMessage(faction + " faction standing set to " + FactionPointBalance::text(player, faction) + " for " + targetCreature->getFirstName());
		return SUCCESS;
	}

};

#endif //SETFACTIONSTANDINGCOMMAND_H_
