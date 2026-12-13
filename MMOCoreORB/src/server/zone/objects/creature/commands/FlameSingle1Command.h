/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef FLAMESINGLE1COMMAND_H_
#define FLAMESINGLE1COMMAND_H_

#include "CombatQueueCommand.h"
#include "server/zone/objects/tangible/weapon/VluHeavyWeaponCompatibility.h"

class FlameSingle1Command : public CombatQueueCommand {
public:

	FlameSingle1Command(const String& name, ZoneProcessServer* server)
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

#endif //FLAMESINGLE1COMMAND_H_
