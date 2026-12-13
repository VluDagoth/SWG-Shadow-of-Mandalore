/*
 * ForcePowersQueueCommand.h
 *
 *  Created on: 24/05/2010
 *      Author: Valkyra
 */

#ifndef FORCEPOWERSQUEUECOMMAND_H_
#define FORCEPOWERSQUEUECOMMAND_H_

#include"server/zone/ZoneServer.h"
#include "server/zone/objects/creature/VluPercentageSafety.h"
#include "server/zone/objects/scene/SceneObject.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/frs/FrsManager.h"
#include "server/zone/managers/combat/CreatureAttackData.h"
#include "server/zone/managers/collision/CollisionManager.h"
#include "CombatQueueCommand.h"
#include "JediDiscipline.h"
#include "server/zone/managers/visibility/VisibilityManager.h"
#include "server/zone/managers/jedi/PersonalJediTrialManager.h"

class ForcePowersQueueCommand : public CombatQueueCommand {
public:

	ForcePowersQueueCommand(const String& name, ZoneProcessServer* server) : CombatQueueCommand(name, server) {
		visMod = 25;
	}

	int doCombatAction(CreatureObject* creature, const uint64& target, const UnicodeString& arguments = "") const {
		// Direct/native command invocations may bypass ObjectController. Return a
		// real failure before target lookup, combat, Force restoration/charge,
		// visibility, or command-specific follow-up state.
		if (PersonalJediTrials::Manager::instance().blocksBladeCommand(creature, this)) {
			creature->sendSystemMessage("Offensive Force damage is forbidden during the Trial of the Blade.");
			return GENERALERROR;
		}

		ManagedReference<SceneObject*> targetObject = server->getZoneServer()->getObject(target);

		if (targetObject == nullptr || !targetObject->isTangibleObject() || targetObject == creature)
			return INVALIDTARGET;

		float checkRange = range;

		if (creature->isProne())
			return NOPRONE;

		if(!checkDistance(creature, targetObject, checkRange))
			return TOOFAR;

		if (!CollisionManager::checkLineOfSight(creature, targetObject)) {
			creature->sendSystemMessage("@cbt_spam:los_fail");// "You lost sight of your target."
			return GENERALERROR;
		}

		ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();
		const bool pvpContext = isPlayerControlledCombatant(targetObject.get()) || isPvpForceCostContext(creature);
		const bool restoresForce = ghost != nullptr && creature->isPlayerCreature() && !pvpContext && isForceLightningCommand();
		// Vlu's PvE lightning path restores Force instead of charging it. Keep the
		// established restoration amount; the Journeyman PvE discount applies only
		// where an ability actually consumes Force.
		const int modifiedForceCost = restoresForce ? getFrsModifiedForceCost(creature) : getEffectiveForceCost(creature, targetObject);

		if (ghost != nullptr && !restoresForce && ghost->getForcePower() < modifiedForceCost) {
			creature->sendSystemMessage("@jedi_spam:no_force_power"); //"You do not have enough Force Power to peform that action.
			return GENERALERROR;
		}

		CombatManager* combatManager = CombatManager::instance();

		try {
			int res = combatManager->doCombatAction(creature, creature->getWeapon(), cast<TangibleObject*>(targetObject.get()), CreatureAttackData(arguments, this, target));

			switch (res) {
			case -1:
				return INVALIDTARGET;
			case -3:
				return GENERALERROR;
			}

			if (ghost != nullptr) {
				// Area/cone attacks can acquire a player or player pet after the
				// primary NPC target is processed. Re-evaluate before applying the
				// cost so that a mixed PvP action never receives the PvE discount
				// or the established NPC-lightning Force restoration.
				const bool finalPvpContext = isPlayerControlledCombatant(targetObject.get()) || isPvpForceCostContext(creature);
				const bool finalRestoresForce = creature->isPlayerCreature() && !finalPvpContext && isForceLightningCommand();
				const int finalForceCost = finalRestoresForce ? getFrsModifiedForceCost(creature) : getEffectiveForceCost(creature, targetObject);

				if (finalRestoresForce) {
					const int forceRestored = (finalForceCost + 1) / 2;
					ghost->setForcePower(Math::min(ghost->getForcePowerMax(), ghost->getForcePower() + forceRestored));
				}
				else
					ghost->setForcePower(Math::max(0, ghost->getForcePower() - finalForceCost));
			}

		} catch (Exception& e) {
			error("unreported exception caught in ForcePowersQueueCommand::doCombatAction");
			error(e.getMessage());
			e.printStackTrace();
			return GENERALERROR;
		}

		// Increase Visibility for Force Power.
		if (ghost != nullptr)
			VisibilityManager::instance()->increaseVisibility(creature, visMod);

		return SUCCESS;
	}

	int getFrsModifiedForceCost(CreatureObject* creature) const {
		ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

		if (ghost == nullptr)
			return forceCost;

		Locker locker(creature);

		FrsData* playerData = ghost->getFrsData();
		int councilType = playerData->getCouncilType();

		locker.release();

		int manipulationMod = 0;
		float frsModifier = 0;

		if (councilType == FrsManager::COUNCIL_LIGHT) {
			manipulationMod = creature->getSkillMod("force_manipulation_light");
			frsModifier = frsLightForceCostModifier;
		} else if (councilType == FrsManager::COUNCIL_DARK) {
			manipulationMod = creature->getSkillMod("force_manipulation_dark");
			frsModifier = frsDarkForceCostModifier;
		}

		if (manipulationMod == 0 || frsModifier == 0)
			return forceCost;

		return Math::max(0.f, forceCost + (int)((manipulationMod * frsModifier) + .5));
	}

	int getEffectiveForceCost(CreatureObject* creature, SceneObject* target) const {
		int cost = getFrsModifiedForceCost(creature);
		const auto side = JediDiscipline::alignment(creature);
		if (side == JediDiscipline::Side::Light)
			cost = (cost * 5 + 2) / 4;
		else if (side == JediDiscipline::Side::Dark && (damageMultiplier == 0 || maxDamage <= 0))
			cost = (cost * 3 + 2) / 4;
		if (!isAreaAction() && !isConeAction() && JediDiscipline::trained(creature,"journeyman_force_manipulation_04"))
			cost = (cost * 9 + 5) / 10;

		if (target == nullptr || isPlayerControlledCombatant(target))
			return cost;

		if (isPvpForceCostContext(creature))
			return cost;

		return Math::max(0, (int)(cost * getPveForceCostMultiplier() + 0.5f));
	}

	bool isForceLightningCommand() const {
		return name == "forcelightningsingle1" || name == "forcelightningsingle2" ||
			name == "forcelightningcone1" || name == "forcelightningcone2";
	}

	float getCommandDuration(CreatureObject *object, const UnicodeString& arguments) const {
		if (object == nullptr || !object->isPlayerCreature()) {
			float combatHaste = object != nullptr ? object->getSkillMod("combat_haste") : 0.f;
			return combatHaste > 0 ? speed * (VluPercentageSafety::remainingFraction(combatHaste)) : speed;
		}

		constexpr float forcePowerSpeedMultiplier = 0.5f;
		constexpr float minimumForcePowerDuration = 0.5f;
		float combatHaste = object->getSkillMod("combat_haste");
		float duration = speed * forcePowerSpeedMultiplier;

		if (combatHaste > 0)
			duration *= VluPercentageSafety::remainingFraction(combatHaste);

		return Math::max(duration, minimumForcePowerDuration);
	}

	float getCommandDurationForTarget(CreatureObject* object, SceneObject* target, const UnicodeString& arguments) const override {
		// Player Force powers share the existing half-speed / 0.5-second floor
		// in PvP and PvE. NPC timings and separate ability cooldowns are unchanged.
		return getCommandDuration(object, arguments);
	}

	virtual bool isJediCombatQueueCommand() {
		return true;
	}

};

#endif /* FORCEPOWERSQUEUECOMMAND_H_ */
