/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef RECRUITSKILLTRAINERCOMMAND_H_
#define RECRUITSKILLTRAINERCOMMAND_H_

#include "server/zone/objects/player/sui/listbox/SuiListBox.h"
#include "server/zone/objects/creature/commands/sui/RecruitSkillTrainerSuiCallback.h"
#include "server/zone/objects/creature/commands/sui/RecruitableCityNpcList.h"

class RecruitSkillTrainerCommand : public QueueCommand {
public:

	RecruitSkillTrainerCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		PlayerObject* ghost = creature->getPlayerObject();
		if (ghost == nullptr)
			return GENERALERROR;

		if (!ghost->hasAbility("recruitskilltrainer"))
			return GENERALERROR;

		if (creature->isIncapacitated() || creature->isDead())
			return GENERALERROR;

		ManagedReference<CityRegion*> city = creature->getCityRegion().get();
		if (city == nullptr)
			return GENERALERROR;

		if (!city->isMayor(creature->getObjectID()))
			return GENERALERROR;

		ManagedReference<SuiListBox*> suiTrainerType = new SuiListBox(creature, SuiWindowType::RECRUIT_SKILL_TRAINER, 0);
		suiTrainerType->setCallback(new RecruitSkillTrainerSuiCallback(server->getZoneServer()));

		suiTrainerType->setPromptTitle("@city/city:trainer_n"); // Recruit Skill Trainer
		suiTrainerType->setPromptText("@city/city:trainer_d");

		int entryCount = 0;
		const auto* entries = RecruitableCityNpcList::getEntries(entryCount);

		for (int i = 0; i < entryCount; ++i)
			suiTrainerType->addMenuItem(entries[i].displayName, i);


		ghost->addSuiBox(suiTrainerType);
		creature->sendMessage(suiTrainerType->generateMessage());

		return SUCCESS;
	}

};

#endif //RECRUITSKILLTRAINERCOMMAND_H_
