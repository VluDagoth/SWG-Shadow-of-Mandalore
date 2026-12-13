#pragma once
#include "JediQueueCommand.h"

class JediCrystalSearchCommand : public JediQueueCommand {
public:
	using JediQueueCommand::JediQueueCommand;
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override;
};
