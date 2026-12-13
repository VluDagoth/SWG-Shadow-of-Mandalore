/* Copyright <SWGEmu>. See file COPYING for copying conditions. */
#ifndef VLUFORCERUNCOMMAND_H_
#define VLUFORCERUNCOMMAND_H_

#include "JediQueueCommand.h"
#include "server/zone/objects/creature/buffs/PrivateSkillMultiplierBuff.h"

// Player-only Force Run policy. NPCs retain their existing command paths.
class VluForceRunCommand : public JediQueueCommand {
protected:
	static bool isForceRunBuff(uint32 crc) {
		return crc == BuffCRC::JEDI_FORCE_RUN_1 || crc == BuffCRC::JEDI_FORCE_RUN_2 || crc == BuffCRC::JEDI_FORCE_RUN_3;
	}

	int doPlayerForceRunCommand(CreatureObject* creature) const {
		// Cancelling never costs Force, refreshes duration, or waits for cooldown.
		if (creature->hasBuff(buffCRC)) {
			creature->removeBuff(buffCRC); // Also removes linked damage modifiers.
			return SUCCESS;
		}

		if (creature->getPlayerObject() == nullptr)
			return GENERALERROR;

		// Preserve the existing FR1 snare restriction and FR2 activation cooldown.
		if (buffCRC == BuffCRC::JEDI_FORCE_RUN_1 && creature->isSnared()) {
			creature->sendSystemMessage("Something is preventing you from using the force to run.");
			return GENERALERROR;
		}
		if (buffCRC == BuffCRC::JEDI_FORCE_RUN_2 && !creature->checkCooldownRecovery("forcerun2")) {
			creature->sendSystemMessage("Force Run 2 is still recovering.");
			return GENERALERROR;
		}

		// Same admission checks as JediQueueCommand, except other Force Run ranks
		// are replaced, not blockers. Do not remove the old rank on a failed check.
		int res = doCommonMedicalCommandChecks(creature);
		if (res != SUCCESS)
			return res;
		if (isWearingArmor(creature))
			return NOJEDIARMOR;
		for (int i = 0; i < blockingCRCs.size(); ++i) {
			uint32 crc = blockingCRCs.get(i);
			if (!isForceRunBuff(crc) && creature->hasBuff(crc))
				return NOSTACKJEDIBUFF;
		}
		res = doJediForceCostCheck(creature);
		if (res != SUCCESS)
			return res;

		ManagedReference<Buff*> buff = createJediSelfBuff(creature);
		if (buff == nullptr)
			return GENERALERROR;
		Locker blocker(buff);

		ManagedReference<PrivateSkillMultiplierBuff*> multiplier = nullptr;
		if (buffCRC != BuffCRC::JEDI_FORCE_RUN_1) {
			multiplier = new PrivateSkillMultiplierBuff(creature, name.hashCode(), duration, BuffType::JEDI);
			Locker locker(multiplier);
			multiplier->setSkillModifier("private_damage_divisor", 20);
			buff->addSecondaryBuffCRC(multiplier->getBuffCRC());
		}

		// Remove before adding, so speed and damage multipliers never stack.
		for (uint32 crc : {BuffCRC::JEDI_FORCE_RUN_1, BuffCRC::JEDI_FORCE_RUN_2, BuffCRC::JEDI_FORCE_RUN_3}) {
			if (crc != buffCRC)
				creature->removeBuff(crc);
		}
		creature->addBuff(buff);
		if (multiplier != nullptr) {
			Locker locker(multiplier);
			creature->addBuff(multiplier);
		}
		doForceCost(creature, buffCRC == BuffCRC::JEDI_FORCE_RUN_3);
		if (!clientEffect.isEmpty())
			creature->playEffect(clientEffect, "");
		creature->removeBuff(STRING_HASHCODE("burstrun"));
		creature->removeBuff(STRING_HASHCODE("retreat"));
		if (buffCRC == BuffCRC::JEDI_FORCE_RUN_2)
			creature->updateCooldownTimer("forcerun2", 10000);
		return SUCCESS;
	}

public:
	VluForceRunCommand(const String& name, ZoneProcessServer* server) : JediQueueCommand(name, server) {}
};
#endif
