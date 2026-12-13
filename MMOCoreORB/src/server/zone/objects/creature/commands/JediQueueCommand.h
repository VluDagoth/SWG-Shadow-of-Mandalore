/*
 * JediQueueCommand.h
 *
 *  Created on: Apr 9, 2015
 *      Author: valkyra
 */

#ifndef JEDIQUEUECOMMAND_H_
#define JEDIQUEUECOMMAND_H_


#include "server/zone/objects/creature/buffs/Buff.h"
#include "QueueCommand.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/managers/visibility/VisibilityManager.h"
#include "server/zone/objects/creature/buffs/SingleUseBuff.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/frs/FrsManager.h"

#include "JediDiscipline.h"

class JediQueueCommand : public QueueCommand {

protected:
	int forceCost;
	int duration;
	uint32 animationCRC;
	String clientEffect;
	float speedMod;
	int visMod;
	int buffClass;
	float frsLightForceCostModifier;
	float frsDarkForceCostModifier;
	float frsDarkExtraForceCostModifier;
	float frsLightExtraForceCostModifier;
	float frsLightBuffModifier;
	float frsDarkBuffModifier;
	float frsLightForcePowerModifier;
	float frsDarkForcePowerModifier;
	float pveForceCostMultiplier;

	uint32 buffCRC;
	Vector<uint32> overrideableCRCs;
	Vector<uint32> blockingCRCs;
	Vector<unsigned int> singleUseEventTypes;


public:
	enum { BASE_BUFF, SINGLE_USE_BUFF };

	JediQueueCommand(const String& name, ZoneProcessServer* server) : QueueCommand(name, server) {
		forceCost = 0;
		duration = 0;
		animationCRC = 0;
		clientEffect = "";
		buffClass = BASE_BUFF;
		speedMod = 0;
		visMod = 10;
		buffCRC = 0;
		frsLightForceCostModifier = 0;
		frsDarkExtraForceCostModifier = 0;
		frsLightExtraForceCostModifier = 0;
		frsDarkForceCostModifier = 0;
		frsLightBuffModifier = 0;
		frsDarkBuffModifier = 0;
		frsLightForcePowerModifier = 0;
		frsDarkForcePowerModifier = 0;
		pveForceCostMultiplier = 1.f;
	}

	int doQueueCommand(CreatureObject* creature, const uint64& target, const UnicodeString& arguments) const {
		return SUCCESS;
	}

	bool isJediQueueCommand() const {
		return true;
	}

	int doJediSelfBuffCommand(CreatureObject* creature) const {
		// first and foremost, we need to toggle this buff off if we already have it
		if (creature->hasBuff(buffCRC)) {
			creature->removeBuff(buffCRC);
			return SUCCESS;
		}

		// Do checks first.
		int res = doCommonJediSelfChecks(creature);

		if (res != SUCCESS)
			return res;

        return doBuff(creature);
	}

	int doBuff(CreatureObject* creature) const {
		ManagedReference<Buff*> buff = createJediSelfBuff(creature);

		// Return if buff is NOT valid.
		if (buff == nullptr)
			return GENERALERROR;

		Locker locker(buff);

		// Add buff.
		creature->addBuff(buff);

		// Force Cost.
		doForceCost(creature);

		// Client Effect.
		if (!clientEffect.isEmpty()) {
			creature->playEffect(clientEffect, "");
		}

		// Return.
		return SUCCESS;
	}

	int doJediForceCostCheck(CreatureObject* creature) const {
		//Check for Force Cost..
		ManagedReference<PlayerObject*> playerObject = creature->getPlayerObject();

		if (playerObject && playerObject->getForcePower() < getEffectiveForceCost(creature)) {
			creature->sendSystemMessage("@jedi_spam:no_force_power"); //"You do not have enough Force Power to peform that action.
			return GENERALERROR;
		}

		return SUCCESS;
	}

	int doCommonJediSelfChecks(CreatureObject* creature) const {
		int res = doCommonMedicalCommandChecks(creature);

		if (res != SUCCESS)
			return res;

		if (isWearingArmor(creature))
			return NOJEDIARMOR;

		for (int i=0; i < blockingCRCs.size(); ++i) {
			if (creature->hasBuff(blockingCRCs.get(i))) {
				return NOSTACKJEDIBUFF;
			}
		}

		res = doJediForceCostCheck(creature);
		return res;
	}

	ManagedReference<Buff*> createJediSelfBuff(CreatureObject* creature) const {
		for (int i=0; i < overrideableCRCs.size(); ++i) {
			int buff = overrideableCRCs.get(i);
			if (creature->hasBuff(buff)) {
				creature->removeBuff(buff);
			}
		}

		// Create buff object.
		ManagedReference<Buff*> buff = nullptr;

		if(buffClass == BASE_BUFF || singleUseEventTypes.size() == 0) {
			buff = new Buff(creature, buffCRC, duration, BuffType::JEDI);
		} else if(buffClass == SINGLE_USE_BUFF) {;
			SingleUseBuff* suBuff = new SingleUseBuff(creature, buffCRC, duration, BuffType::JEDI, getNameCRC());

			buff = suBuff;

			// Otherwise the compiler complains we're modifying member variables in a "const" function
			Vector<uint32> singleUseTypesCopy = singleUseEventTypes;

			Locker blocker(suBuff);
			suBuff->init(&singleUseTypesCopy);

		} else {
			error("Unknown buff type");
			return nullptr;
		}

		Locker locker(buff);

		if (speedMod > 0) {
			float movement = speedMod;
			if (speedMod > 1.f && JediDiscipline::trained(creature,"journeyman_force_power_04"))
				movement += 0.1f;
			buff->setSpeedMultiplierMod(movement);
			buff->setAccelerationMultiplierMod(movement);
		}

		StringIdChatParameter start("jedi_spam", "apply_" + name);
		StringIdChatParameter end("jedi_spam", "remove_" + name);

		buff->setStartMessage(start);
		buff->setEndMessage(end);

		for (int i=0; i < skillMods.size(); ++i) {
			int modValue = skillMods.elementAt(i).getValue();
			int frsModifiedValue = getFrsModifiedBuffValue(creature, modValue);
			buff->setSkillModifier(skillMods.elementAt(i).getKey(), frsModifiedValue);
		}

		return buff;
	}

	int getFrsModifiedBuffValue(CreatureObject* player, int amount) const {
		PlayerObject* ghost = player->getPlayerObject();

		if (ghost == nullptr)
			return amount;

		Locker locker(player);

		FrsData* playerData = ghost->getFrsData();
		short councilType = playerData->getCouncilType();

		locker.release();

		float buffModifier = 0;
		int controlModifier = 0;

		if (councilType == FrsManager::COUNCIL_LIGHT) {
			controlModifier = player->getSkillMod("force_control_light");
			buffModifier = frsLightBuffModifier;
		} else if (councilType == FrsManager::COUNCIL_DARK) {
			controlModifier = player->getSkillMod("force_control_dark");
			buffModifier = frsDarkBuffModifier;
		}

		if (controlModifier == 0 || buffModifier == 0)
			return amount;

		return amount + (int)((controlModifier * buffModifier) + 0.5f);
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

		return Math::max(0, forceCost + (int)((manipulationMod * frsModifier) + .5));
	}

	bool isPlayerControlledCombatant(SceneObject* object) const {
		CreatureObject* combatant = object == nullptr ? nullptr : object->asCreatureObject();

		if (combatant == nullptr)
			return false;

		if (combatant->isPlayerCreature())
			return true;

		if (!combatant->isPet())
			return false;

		ManagedReference<CreatureObject*> owner = combatant->getLinkedCreature().get();
		return owner != nullptr && owner->isPlayerCreature();
	}

	bool hasPlayerCombatDefender(CreatureObject* creature) const {
		const auto* defenders = creature->getDefenderList();
		for (int i = 0; i < defenders->size(); ++i) {
			if (isPlayerControlledCombatant(defenders->getSafe(i)))
				return true;
		}

		return false;
	}

	bool isPvpForceCostContext(CreatureObject* creature) const {
		// A GCW TEF can be generated by fighting factional NPCs, so TEF state
		// alone cannot distinguish PvP from PvE for Force-cost purposes.
		return creature != nullptr && hasPlayerCombatDefender(creature);
	}

	int getEffectiveForceCost(CreatureObject* creature) const {
		int cost = getFrsModifiedForceCost(creature);
		if (buffCRC && JediDiscipline::trained(creature,"journeyman_force_power_04"))
			cost = (cost * 9 + 5) / 10;
		if (isPvpForceCostContext(creature))
			return cost;

		return Math::max(0, (int)(cost * pveForceCostMultiplier + 0.5f));
	}

	float getEffectiveExtraForceCost(CreatureObject* creature, SceneObject* attacker, float value) const {
		float cost = getFrsModifiedExtraForceCost(creature, value);
		if (isPlayerControlledCombatant(attacker))
			return cost;

		return Math::max(0.f, cost * pveForceCostMultiplier);
	}

	float getFrsModifiedExtraForceCost(CreatureObject* creature, float val) const {
		ManagedReference<PlayerObject*> ghost = creature->getPlayerObject();

		if (ghost == nullptr)
			return val;

		Locker locker(creature);

		FrsData* playerData = ghost->getFrsData();
		int councilType = playerData->getCouncilType();

		locker.release();

		int manipulationMod = 0;
		float frsModifier = 0;

		if (councilType == FrsManager::COUNCIL_LIGHT) {
			manipulationMod = creature->getSkillMod("force_manipulation_light");
			frsModifier = frsLightExtraForceCostModifier;
		} else if (councilType == FrsManager::COUNCIL_DARK) {
			manipulationMod = creature->getSkillMod("force_manipulation_dark");
			frsModifier = frsDarkExtraForceCostModifier;
		}

		if (manipulationMod == 0 || frsModifier == 0)
			return val;

		return Math::max(0.f, val + ((float)manipulationMod * frsModifier));
	}

	int getForceArmorReactiveCost(CreatureObject* creature, SceneObject* attacker, int64 absorbedDamage,
		float pveRate, float pvpRate) const {
		if (creature == nullptr || absorbedDamage <= 0)
			return 0;

		const bool pvp = isPlayerControlledCombatant(attacker);
		int manipulation = Math::max(creature->getSkillMod("force_manipulation_light"),
			creature->getSkillMod("force_manipulation_dark"));
		const int manipulationCap = pvp ? 25 : 100;
		const float reductionAtCap = pvp ? 0.30f : 0.70f;
		manipulation = Math::min(manipulationCap, Math::max(0, manipulation));

		float reduction = reductionAtCap * manipulation / manipulationCap;
		float rate = pvp ? pvpRate : pveRate;
		return Math::max(0, (int)(absorbedDamage * rate * (1.f - reduction) + 0.5f));
	}

	void doForceCost(CreatureObject* creature, bool exposesJedi = true) const {
		// Force Cost.
		ManagedReference<PlayerObject*> playerObject = creature->getPlayerObject();
		playerObject->setForcePower(playerObject->getForcePower() - getEffectiveForceCost(creature));
		if (!exposesJedi)
			return;
		VisibilityManager::instance()->increaseVisibility(creature, visMod);
		//Jedi Attackable
		playerObject->updateLastJediAttackableTimestamp();
	}

	void setForceCost(int fc) {
		forceCost = fc;
	}

	void setPveForceCostMultiplier(float value) {
		pveForceCostMultiplier = value;
	}

	void setDuration(int dur) {
		duration = dur;
	}

	void setAnimationCRC(uint32 crc) {
		animationCRC = crc;
	}

	void setClientEffect(String ce) {
		clientEffect = ce;
	}

	void setSpeedMod(float sm) {
		speedMod = sm;
	}

	void setBuffClass(int bt) {
		buffClass = bt;
	}

	void setVisMod(int vm) {
		visMod = vm;
	}

	int getVisMod() const {
		return visMod;
	}

	void setFrsLightForceCostModifier(float val) {
		frsLightForceCostModifier = val;
	}
	void setFrsDarkForceCostModifier(float val) {
		frsDarkForceCostModifier = val;
	}
	void setFrsDarkExtraForceCostModifier(float val) {
		frsDarkExtraForceCostModifier = val;
	}
	void setFrsLightExtraForceCostModifier(float val) {
		frsLightExtraForceCostModifier = val;
	}
	void setFrsLightBuffModifier(float val) {
		frsLightBuffModifier = val;
	}
	void setFrsDarkBuffModifier(float val) {
		frsDarkBuffModifier = val;
	}
	void setFrsLightForcePowerModifier(float val) {
		frsLightForcePowerModifier = val;
	}
	void setFrsDarkForcePowerModifier(float val) {
		frsDarkForcePowerModifier = val;
	}
};


#endif /* SRC_SERVER_ZONE_OBJECTS_CREATURE_COMMANDS_JEDIQUEUECOMMAND_H_ */
