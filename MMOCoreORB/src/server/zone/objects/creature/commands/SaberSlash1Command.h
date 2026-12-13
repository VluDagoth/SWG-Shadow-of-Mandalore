/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef SABERSLASH1COMMAND_H_
#define SABERSLASH1COMMAND_H_

#include "JediCombatQueueCommand.h"
#include "server/zone/objects/tangible/weapon/VluSaberSlashAnimation.h"

class SaberSlash1Command : public JediCombatQueueCommand {
public:

	SaberSlash1Command(const String& name, ZoneProcessServer* server)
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

#endif //SABERSLASH1COMMAND_H_
