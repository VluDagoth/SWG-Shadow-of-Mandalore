/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef PROPELLINGBOOTSCOMMAND_H_
#define PROPELLINGBOOTSCOMMAND_H_

#include "server/zone/objects/creature/buffs/Buff.h"
#include "templates/params/creature/CreatureState.h"
#include "PropellingBootsCleanse.h"
#include "VluHunterCombat.h"

class PropellingBootsCommand : public QueueCommand {
public:
	PropellingBootsCommand(const String& name, ZoneProcessServer* server)
		: QueueCommand(name, server) {
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {
		if (!creature->isPlayerCreature() || !creature->hasSkill("combat_bountyhunter_master"))
			return GENERALERROR;

		if (creature->isDead() || creature->isIncapacitated() || creature->isRidingMount())
			return INVALIDSTATE;

		if (!creature->checkCooldownRecovery("propellingBoots")) {
			creature->sendSystemMessage("Propelling Boots are recharging.");
			return GENERALERROR;
		}

		if (VluHunterCombat::value(creature, "escapeReady") < 0 ||
			VluHunterCombat::value(creature, "escapeReady") > std::time(nullptr)) {
			creature->sendSystemMessage("Escape systems are recovering from Propelling Boots or Countermeasure Burst.");
			return GENERALERROR;
		}
		VluHunterCombat::save(creature, "escapeReady", std::time(nullptr) + 60);

		cleansePropellingBootsStates(creature);

		if (creature->getPosture() != CreaturePosture::UPRIGHT)
			creature->setPosture(CreaturePosture::UPRIGHT, true, false);

		const uint32 buffCRC = STRING_HASHCODE("propellingBoots");
		ManagedReference<Buff*> buff = new Buff(creature, buffCRC, 20, BuffType::SKILL);
		Locker locker(buff);
		buff->setSpeedMultiplierMod(2.0f);
		buff->setAccelerationMultiplierMod(2.0f);
		creature->addBuff(buff);

		creature->updateCooldownTimer("propellingBoots", 60000);
		creature->sendSystemMessage("Propelling Boots engage: harmful states purged and movement speed doubled for 20 seconds.");
		return SUCCESS;
	}
};

#endif // PROPELLINGBOOTSCOMMAND_H_
