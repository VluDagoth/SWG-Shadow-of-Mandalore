/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef AREALOOTCOMMAND_H_
#define AREALOOTCOMMAND_H_

#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/managers/player/PlayerManager.h"
#include "server/zone/objects/creature/ai/AiAgent.h"

class AreaLootCommand : public QueueCommand {
public:

	AreaLootCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		if (creature->isDead() || creature->isRidingMount())
			return GENERALERROR;

		static const float AREALOOT_RANGE = 100.f;
		static const int AREALOOT_MAXCORPSES = 15;

		CloseObjectsVector* vec = (CloseObjectsVector*) creature->getCloseObjects();

		if (vec == nullptr)
			return GENERALERROR;

		SortedVector<QuadTreeEntry*> closeObjects;
		vec->safeCopyReceiversTo(closeObjects, CloseObjectsVector::CREOTYPE);

		PlayerManager* playerManager = server->getZoneServer()->getPlayerManager();

		int lootedCount = 0;

		for (int i = 0; i < closeObjects.size() && lootedCount < AREALOOT_MAXCORPSES; i++) {
			SceneObject* object = static_cast<SceneObject*>(closeObjects.get(i));

			if (object == nullptr || object == creature)
				continue;

			AiAgent* ai = object->asAiAgent();

			if (ai == nullptr || !ai->isDead() || ai->isPet())
				continue;

			if (!checkDistance(creature, ai, AREALOOT_RANGE))
				continue;

			Locker clocker(ai, creature);

			SceneObject* lootContainer = ai->getSlottedObject("inventory");

			if (lootContainer == nullptr || lootContainer->getContainerObjectsSize() < 1)
				continue;

			bool looterIsOwner = (lootContainer->getContainerPermissions()->getOwnerID() == creature->getObjectID());
			bool groupIsOwner = (creature->getGroupID() != 0 && lootContainer->getContainerPermissions()->getOwnerID() == creature->getGroupID());

			if (!looterIsOwner && !groupIsOwner)
				continue;

			playerManager->lootAll(creature, ai);

			lootedCount++;
		}

		if (lootedCount == 0) {
			creature->sendSystemMessage("There is nothing nearby for you to loot.");
		} else {
			StringBuffer msg;
			msg << "You area loot " << lootedCount << (lootedCount == 1 ? " corpse." : " corpses.");
			creature->sendSystemMessage(msg.toString());
		}

		return SUCCESS;
	}

};

#endif //AREALOOTCOMMAND_H_
