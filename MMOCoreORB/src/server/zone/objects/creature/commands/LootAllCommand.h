/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef LOOTALL_H_
#define LOOTALL_H_

#include "server/zone/objects/creature/commands/AreaLootCommand.h"

// lootall already exists in the client command table. Route it to the area
// looting implementation so players do not need a client patch to use it.
class LootAllCommand : public AreaLootCommand {
public:
	LootAllCommand(const String& name, ZoneProcessServer* server)
		: AreaLootCommand(name, server) {
	}

};

#endif //LOOTALL_H_
