/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef FLAMESINGLE2COMMAND_H_
#define FLAMESINGLE2COMMAND_H_

#include "CombatQueueCommand.h"
#include "server/zone/objects/tangible/weapon/VluHeavyWeaponCompatibility.h"

class FlameSingle2Command : public CombatQueueCommand {
public:

	FlameSingle2Command(const String& name, ZoneProcessServer* server)
		: CombatQueueCommand(name, server) {
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		ManagedReference<WeaponObject*> weapon = creature->getWeapon();

		if (!VluHeavyWeaponCompatibility::flame(creature->isPlayerCreature(), weapon))
			return INVALIDWEAPON;

		return doCombatAction(creature, target);
	}

};

#endif //FLAMESINGLE2COMMAND_H_
