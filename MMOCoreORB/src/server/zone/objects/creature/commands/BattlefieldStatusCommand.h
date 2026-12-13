/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef BATTLEFIELDSTATUSCOMMAND_H_
#define BATTLEFIELDSTATUSCOMMAND_H_

#include "server/zone/managers/director/DirectorManager.h"

class BattlefieldStatusCommand : public QueueCommand {
public:

	BattlefieldStatusCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		Lua* lua = DirectorManager::instance()->getLuaInstance();
		Reference<LuaFunction*> status = lua->createFunction("BattlefieldSystem", "showStatus", 0);
		*status << creature;
		status->callFunction();

		return SUCCESS;
	}

};

#endif //BATTLEFIELDSTATUSCOMMAND_H_
