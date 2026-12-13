#pragma once
#include "JediQueueCommand.h"
#include "JediDiscipline.h"

class JediTechniqueCommand : public JediQueueCommand {
public:
	using JediQueueCommand::JediQueueCommand;
	int doQueueCommand(CreatureObject*, const uint64&, const UnicodeString&) const override;
};
