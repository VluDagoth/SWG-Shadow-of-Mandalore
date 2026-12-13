/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef SETCURRENTSKILLTITLECOMMAND_H_
#define SETCURRENTSKILLTITLECOMMAND_H_

class SetCurrentSkillTitleCommand : public QueueCommand {
public:

	SetCurrentSkillTitleCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

		if (ghost == nullptr)
			return GENERALERROR;

		String titleSkill = arguments.toString().toLowerCase();

		const bool hasCelebrityKillerTitle = titleSkill == "celebrity_killer" &&
			(ghost->hasBadge(167) || ghost->hasBadge(168) || ghost->hasBadge(169));

		if (!titleSkill.isEmpty() && !hasCelebrityKillerTitle && !creature->hasSkill(titleSkill))
			return GENERALERROR;

		ghost->setTitle(titleSkill, true);

		return SUCCESS;
	}

};

#endif //SETCURRENTSKILLTITLECOMMAND_H_
