/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef JEDIMINDTRICKCOMMAND_H_
#define JEDIMINDTRICKCOMMAND_H_

#include "server/zone/objects/creature/commands/JediQueueCommand.h"

#include "JediDiscipline.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/collision/CollisionManager.h"

class JediMindTrickCommand : public JediQueueCommand {
public:

	JediMindTrickCommand(const String& name, ZoneProcessServer* server)
		: JediQueueCommand(name, server) {

	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		ManagedReference<SceneObject*> selected = server->getZoneServer()->getObject(target);
		if (!selected || !selected->isPlayerCreature()) return SUCCESS;
		auto victim = selected->asCreatureObject();
		Locker crossLock(victim, creature);
		if (JediDiscipline::alignment(creature) != JediDiscipline::Side::Light ||
				victim == creature || victim->isInvisible() || victim->isDead() || victim->isIncapacitated() ||
				victim->getZone() != creature->getZone() ||
				!creature->isInRange(victim, 16) || !CollisionManager::checkLineOfSight(creature, victim))
			return INVALIDTARGET;

		auto ghost = victim->getPlayerObject();
		if (!ghost || ghost->isJedi() || victim->hasSkill("jedi_padawan_novice")) return INVALIDTARGET;
		const auto* learned = victim->getSkillList();
		for (int i = 0; i < learned->size(); ++i) {
			const String& box = learned->get(i)->getSkillName();
			if (!box.endsWith("_master")) continue;
			// An elite profession's novice box requires another trained profession.
			const String noviceName = box.subString(0, box.length() - 6) + "novice";
			auto novice = SkillManager::instance()->getSkill(noviceName);
			if (novice && novice->getSkillsRequired()->size() > 0) {
				creature->sendSystemMessage("Your target resists the suggestion.");
				return INVALIDTARGET;
			}
		}
		if (!creature->checkCooldownRecovery("jediMindTrick")) return GENERALERROR;
		if (doCommonJediSelfChecks(creature) != SUCCESS) return GENERALERROR;
		doForceCost(creature);
		creature->updateCooldownTimer("jediMindTrick", 120000);
		victim->updateCooldownTimer("jediMindTrick:" + String::valueOf(creature->getObjectID()), 30000);
		creature->sendSystemMessage("Your target loses the will to attack you for 30 seconds.");
		victim->sendSystemMessage("The Jedi seems harmless for the moment.");
		return SUCCESS;
	}

};

#endif //JEDIMINDTRICKCOMMAND_H_
