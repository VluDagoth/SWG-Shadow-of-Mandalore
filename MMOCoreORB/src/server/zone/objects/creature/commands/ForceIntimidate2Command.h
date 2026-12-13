/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef FORCEINTIMIDATE2COMMAND_H_
#define FORCEINTIMIDATE2COMMAND_H_

#include "server/zone/objects/scene/SceneObject.h"
#include "ForcePowersQueueCommand.h"
#include "server/zone/objects/creature/events/ForceIntimidateTask.h"
#include "server/zone/objects/creature/buffs/StateBuff.h"
#include "server/zone/objects/creature/buffs/PrivateSkillMultiplierBuff.h"

class ForceIntimidate2Command : public ForcePowersQueueCommand {
public:

	ForceIntimidate2Command(const String& name, ZoneProcessServer* server)
		: ForcePowersQueueCommand(name, server) {

	}

	void applyEffect(CreatureObject* attacker, CreatureObject* defender, uint8 effectType, uint32 mod) const override {
		if (effectType != CommandEffect::INTIMIDATE || attacker == nullptr || !attacker->isPlayerCreature() ||
			defender == nullptr || !defender->isAiAgent() || isPlayerControlledCombatant(defender)) {
			ForcePowersQueueCommand::applyEffect(attacker, defender, effectType, mod);
			return;
		}

		const uint32 stateCRC = Long::hashCode(CreatureState::INTIMIDATED);
		const uint32 legacyMultiplierCRC = STRING_HASHCODE("private_intimidate_multiplier");
		const uint32 masterMultiplierCRC = STRING_HASHCODE("private_master_intimidate_multiplier");

		if (defender->hasBuff(stateCRC))
			defender->removeBuff(stateCRC);
		if (defender->hasBuff(legacyMultiplierCRC))
			defender->removeBuff(legacyMultiplierCRC);
		if (defender->hasBuff(masterMultiplierCRC))
			defender->removeBuff(masterMultiplierCRC);

		Reference<StateBuff*> state = new StateBuff(defender, CreatureState::INTIMIDATED, 120, masterMultiplierCRC);
		{
			Locker locker(state);
			state->setStartFlyText("combat_effects", "go_intimidated", 0, 0xFF, 0);
			state->setEndFlyText("combat_effects", "no_intimidated", 0xFF, 0, 0);
			state->setSkillModifier("private_melee_defense", -20);
			state->setSkillModifier("private_ranged_defense", -20);
		}
		defender->addBuff(state);

		Reference<PrivateSkillMultiplierBuff*> multiplier = new PrivateSkillMultiplierBuff(defender, masterMultiplierCRC, 120, BuffType::STATE);
		{
			Locker locker(multiplier);
			multiplier->setSkillModifier("private_pve_direct_damage_percent", 35);
		}
		defender->addBuff(multiplier);
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {

		if (!checkStateMask(creature))
			return INVALIDSTATE;

		if (!checkInvalidLocomotions(creature))
			return INVALIDLOCOMOTION;

		if (isWearingArmor(creature)) {
			return NOJEDIARMOR;
		}

		ManagedReference<SceneObject*> targetObject = server->getZoneServer()->getObject(target);

		if (targetObject == nullptr || !targetObject->isCreatureObject()) {
			return INVALIDTARGET;
		}

		CreatureObject *tarCreo = targetObject->asCreatureObject();

		int res = doCombatAction(creature, target);

		if(res == SUCCESS) {
			CreatureAttackData data = CreatureAttackData("", this, target);
			Reference<SortedVector<ManagedReference<TangibleObject*> >* > targets = CombatManager::instance()->getAreaTargets(creature, creature->getWeapon(), tarCreo, data);
			if(targets->size() != 0) {
				ForceIntimidateTask *task = new ForceIntimidateTask(tarCreo, targets, this);
				task->schedule(100);
			}
		}

		return res;
	}

};

#endif //FORCEINTIMIDATE2COMMAND_H_
