/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef PLACEBATTLEFIELDSTRUCTURECOMMAND_H_
#define PLACEBATTLEFIELDSTRUCTURECOMMAND_H_

#include "server/zone/managers/director/DirectorManager.h"

class PlaceBattlefieldStructureCommand : public QueueCommand {
public:

	PlaceBattlefieldStructureCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		Lua* lua = DirectorManager::instance()->getLuaInstance();
		Reference<LuaFunction*> placement = lua->createFunction("BattlefieldSystem", "openConstructionMenu", 0);
		*placement << creature;
		placement->callFunction();

		return SUCCESS;
	}
};

#endif //PLACEBATTLEFIELDSTRUCTURECOMMAND_H_
