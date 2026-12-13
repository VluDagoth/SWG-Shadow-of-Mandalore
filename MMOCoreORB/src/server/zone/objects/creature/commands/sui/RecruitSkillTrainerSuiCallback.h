/*
 * RecruitSkillTrainer.h
 *
 *  Created on: Apr. 26 2012
 *      Author: TragD
 */

#ifndef RECRUITSKILLTRAINERCALLBACK_H_
#define RECRUITSKILLTRAINERCALLBACK_H_

#include "server/zone/objects/player/sui/SuiCallback.h"
#include "server/zone/Zone.h"
#include "server/zone/managers/creature/CreatureManager.h"
#include "server/zone/managers/city/CityManager.h"
#include "server/zone/objects/creature/commands/sui/RecruitableCityNpcList.h"

class RecruitSkillTrainerSuiCallback : public SuiCallback {
public:
	RecruitSkillTrainerSuiCallback(ZoneServer* server)
		: SuiCallback(server) {
	}

	void run(CreatureObject* player, SuiBox* suiBox, uint32 eventIndex, Vector<UnicodeString>* args) {
		bool cancelPressed = (eventIndex == 1);

		if (cancelPressed)
			return;

		if (args->size() < 1)
			return;

		if (player->getParent() != nullptr)
			return;

		ManagedReference<CityRegion*> city = player->getCityRegion().get();
		CityManager* cityManager = player->getZoneServer()->getCityManager();
		if (city == nullptr || cityManager == nullptr)
			return;

		if (!city->isMayor(player->getObjectID()))
			return;

		if (!cityManager->canSupportMoreTrainers(city)) {
					player->sendSystemMessage("@city/city:no_more_trainers"); // Your city can't support any more trainers at its current rank!
					return;
		}

		Zone* zone = player->getZone();

		PlayerObject* ghost = player->getPlayerObject();
		if (ghost == nullptr)
			return;

		if (!ghost->hasAbility("recruitskilltrainer"))
			return;

		int option = Integer::valueOf(args->get(0).toString());

		const auto* entry = RecruitableCityNpcList::getEntry(option);

		if (entry == nullptr)
			return;

		String trainerTemplatePath = entry->templateName;

		if (trainerTemplatePath != "") {
			Locker clocker(city, player);

			if(city->getCityTreasury() < 1000) {
				StringIdChatParameter msg;
				msg.setStringId("@city/city:action_no_money");
				msg.setDI(1000);
				player->sendSystemMessage(msg); //"The city treasury must have %DI credits in order to perform that action.");
				return;

			}

			if(player->isSwimming() || player->isIncapacitated() || player->isDead()) {
				return;
			}

			CreatureObject* trainer = zone->getCreatureManager()->spawnCreature(trainerTemplatePath.hashCode(),0,player->getWorldPositionX(),player->getWorldPositionZ(),player->getWorldPositionY(),0,true);

			if (trainer == nullptr) {
				player->sendSystemMessage("@city/city:st_fail"); // Failed to create the skill trainer for some reason. Try again.
				return;
			}

			if (entry->objectMenuComponent != nullptr)
				trainer->setObjectMenuComponent(entry->objectMenuComponent);

			trainer->rotate(player->getDirectionAngle());
			city->subtractFromCityTreasury(1000);
			city->addSkillTrainer(trainer);

			if (!city->isRegistered()) {
				zone->unregisterObjectWithPlanetaryMap(trainer);
			}
		}
	}
};

#endif /* RECRUITSKILLTRAINERCALLBACK_H_ */
