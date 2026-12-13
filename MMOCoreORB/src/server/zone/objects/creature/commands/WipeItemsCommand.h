/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions. */

#ifndef WIPEITEMSCOMMAND_H_
#define WIPEITEMSCOMMAND_H_

#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/objects/scene/InventoryLock.h"

class WipeItemsCommand : public QueueCommand {
public:

	WipeItemsCommand(const String& name, ZoneProcessServer* server)
	: QueueCommand(name, server)
	{

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const
	{

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		try {

			ManagedReference<SceneObject* > object =
					server->getZoneServer()->getObject(target);

			ManagedReference<CreatureObject*> player = nullptr;

			StringTokenizer args(arguments.toString());

			if (object == nullptr || !object->isPlayerCreature())
			{
				String firstName;

				if (args.hasMoreTokens()) {
					args.getStringToken(firstName);
					player = server->getZoneServer()->getChatManager()->getPlayer(
							firstName);
				}

			} else
			{
				player = cast<CreatureObject*>( object.get());
			}

			if (player == nullptr) {
				creature->sendSystemMessage("Invalid arguments for /wipeItems. Usage: /wipeItems playerName");
				return GENERALERROR;
			}

			Locker clocker(player, creature);

			SceneObject* inventory = player->getSlottedObject("inventory");

			if (inventory == nullptr)
				return GENERALERROR;

			int retained = 0;
			int removed = InventoryLock::wipeInventory(inventory, retained);

			creature->sendSystemMessage(player->getFirstName() + "'s inventory: removed " +
				String::valueOf(removed) + ", retained " + String::valueOf(retained) + " locked items/containers.");

		}
		catch (Exception& e)
		{
			creature->sendSystemMessage("Invalid arguments for /wipeItems. Usage: /wipeItems playerName");
		}


		return SUCCESS;
	}

};

#endif //WIPEITEMSCOMMAND_H_
