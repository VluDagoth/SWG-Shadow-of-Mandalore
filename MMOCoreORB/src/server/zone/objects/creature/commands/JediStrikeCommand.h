#pragma once

#include "ForcePowersQueueCommand.h"

class JediStrikeCommand : public ForcePowersQueueCommand {
public:
	using ForcePowersQueueCommand::ForcePowersQueueCommand;
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override;
};
