/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef REPAIRBATTLEFIELDSTRUCTURECOMMAND_H_
#define REPAIRBATTLEFIELDSTRUCTURECOMMAND_H_

#include "server/zone/managers/director/DirectorManager.h"

class RepairBattlefieldStructureCommand : public QueueCommand {
public:

	RepairBattlefieldStructureCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		Lua* lua = DirectorManager::instance()->getLuaInstance();
		Reference<LuaFunction*> repair = lua->createFunction("BattlefieldSystem", "repairTarget", 0);
		*repair << creature;
		*repair << target;
		repair->callFunction();

		return SUCCESS;
	}

};

#endif //REPAIRBATTLEFIELDSTRUCTURECOMMAND_H_
