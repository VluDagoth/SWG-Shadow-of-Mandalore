/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef SABERSLASH2COMMAND_H_
#define SABERSLASH2COMMAND_H_

#include "JediCombatQueueCommand.h"
#include "server/zone/objects/tangible/weapon/VluSaberSlashAnimation.h"

class SaberSlash2Command : public JediCombatQueueCommand {
public:

	SaberSlash2Command(const String& name, ZoneProcessServer* server)
		: JediCombatQueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		if (isWearingArmor(creature)) {
			return NOJEDIARMOR;
		}

		if (VluSaberSlashAnimation::resolve(creature->isPlayerCreature(), creature->getWeapon()).isEmpty())
			return INVALIDWEAPON;

		return doCombatAction(creature, target, "");
	}

	String getAnimation(TangibleObject* attacker, TangibleObject* defender, WeaponObject* weapon, uint8 hitLocation, int damage) const {

		return VluSaberSlashAnimation::resolve(attacker != nullptr && attacker->isPlayerCreature(), weapon);
	}

};

#endif //SABERSLASH2COMMAND_H_
