/*
 * DamageMap.cpp
 *
 *  Created on: 13/07/2010
 *      Author: victor
 */

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "ThreatMap.h"
#include "ThreatStates.h"
#include "server/zone/objects/tangible/tasks/ClearThreatStateTask.h"
#include "server/zone/objects/tangible/tasks/RemoveAggroTask.h"
#include "server/zone/objects/group/GroupObject.h"
#include "server/zone/objects/intangible/PetControlDevice.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/managers/creature/PetManager.h"
#include "server/zone/managers/frs/EarnedFrsState.h"
#include "ThreatMapClearObserversTask.h"
#include "server/zone/Zone.h"

namespace {
constexpr int MAX_EARNED_PARTICIPANTS = 256;

uint64 saturatingAdd(uint64 left, uint64 right) {
	return UINT64_MAX - left < right ? UINT64_MAX : left + right;
}

void resolveEarnedActor(CreatureObject* actor, uint64& ownerID, bool& creaturePet) {
	ownerID = 0;
	creaturePet = false;
	if (actor == nullptr)
		return;

	if (actor->isPet()) {
		PetControlDevice* control = actor->getControlDevice().get().castTo<PetControlDevice*>();
		CreatureObject* owner = actor->getLinkedCreature().get();
		if (control != nullptr && control->getPetType() == PetManager::CREATUREPET &&
				owner != nullptr && owner->isPlayerCreature()) {
			creaturePet = true;
			ownerID = owner->getObjectID();
		}
	}
}
}

void ThreatMapEntry::addDamage(WeaponObject* weapon, uint32 damage) {
	addDamage(weapon->getXpType(), damage);
}

void ThreatMapEntry::addDamage(String xp, uint32 damage) {
	Time actionTime;
	lastDamageMillis = actionTime.getMiliTime();
	int idx = find(xp);

	if (idx == -1) {
		put(xp, damage);

	} else {
		uint32* dmg = &elementAt(idx).getValue();

		*dmg = *dmg + damage;
	}
}

void ThreatMapEntry::setThreatState(uint64 state) {
	if(!(threatBitmask & state))
		threatBitmask |= state;

}

bool ThreatMapEntry::hasState(uint64 state) {
	if(threatBitmask & state)
		return true;

	return false;
}

void ThreatMapEntry::clearThreatState(uint64 state) {
	if(threatBitmask & state)
		threatBitmask &= ~state;
}

void ThreatMap::registerObserver(CreatureObject* target) {

	if(threatMapObserver == nullptr) {
		threatMapObserver = new ThreatMapObserver(self.get());
		threatMapObserver->deploy();
	}

	target->registerObserver(ObserverEventType::HEALINGRECEIVED, threatMapObserver);
}

void ThreatMap::removeObservers() {
	if (size() == 0)
		return;

	Reference<ThreatMapClearObserversTask*> task = new ThreatMapClearObserversTask(*this, threatMapObserver);
	Core::getTaskManager()->executeTask(task);
}

void ThreatMap::addEarnedEffectiveDamage(CreatureObject* actor, uint64 damage) {
	if (!EarnedFrsState::isEnabled() || actor == nullptr || damage == 0 || actor->getObjectID() == 0)
		return;

	uint64 ownerID = 0;
	bool creaturePet = false;
	resolveEarnedActor(actor, ownerID, creaturePet);

	Locker locker(&lockMutex);
	if (earnedDeathClaimed)
		return;

	const uint64 actorID = actor->getObjectID();
	int index = earnedParticipation.find(actorID);
	if (index < 0) {
		if (earnedParticipation.size() >= MAX_EARNED_PARTICIPANTS) {
			earnedParticipationOverflowed = true;
			return;
		}
		EarnedFrsParticipationEvidence evidence;
		evidence.actorID = actorID;
		evidence.petOwnerID = ownerID;
		evidence.creaturePet = creaturePet;
		evidence.creditActive = true;
		evidence.effectiveDamage = damage;
		Time actionTime;
		evidence.lastDamageMillis = actionTime.getMiliTime();
		earnedParticipation.put(actorID, evidence);
		return;
	}

	EarnedFrsParticipationEvidence& evidence = earnedParticipation.elementAt(index).getValue();
	if (evidence.petOwnerID != ownerID || evidence.creaturePet != creaturePet) {
		earnedParticipationOverflowed = true;
		return;
	}
	evidence.creditActive = true;
	evidence.effectiveDamage = saturatingAdd(evidence.effectiveDamage, damage);
	Time actionTime;
	evidence.lastDamageMillis = actionTime.getMiliTime();
}

void ThreatMap::addEarnedEffectiveSupport(CreatureObject* actor, uint64 support,
		uint64 expectedEvidenceGeneration) {
	if (!EarnedFrsState::isEnabled() || actor == nullptr || support == 0 ||
			expectedEvidenceGeneration == 0 || actor->getObjectID() == 0)
		return;

	uint64 ownerID = 0;
	bool creaturePet = false;
	resolveEarnedActor(actor, ownerID, creaturePet);

	Locker locker(&lockMutex);
	if (earnedDeathClaimed || earnedEvidenceGenerationExhausted ||
			expectedEvidenceGeneration != earnedEvidenceGeneration)
		return;

	const uint64 actorID = actor->getObjectID();
	int index = earnedParticipation.find(actorID);
	if (index < 0) {
		if (earnedParticipation.size() >= MAX_EARNED_PARTICIPANTS) {
			earnedParticipationOverflowed = true;
			return;
		}
		EarnedFrsParticipationEvidence evidence;
		evidence.actorID = actorID;
		evidence.petOwnerID = ownerID;
		evidence.creaturePet = creaturePet;
		evidence.creditActive = true;
		evidence.effectiveSupport = support;
		earnedParticipation.put(actorID, evidence);
		return;
	}

	EarnedFrsParticipationEvidence& evidence = earnedParticipation.elementAt(index).getValue();
	if (evidence.petOwnerID != ownerID || evidence.creaturePet != creaturePet) {
		earnedParticipationOverflowed = true;
		return;
	}
	evidence.creditActive = true;
	evidence.effectiveSupport = saturatingAdd(evidence.effectiveSupport, support);
}

uint64 ThreatMap::captureEarnedEvidenceGeneration() {
	if (!EarnedFrsState::isEnabled())
		return 0;

	Locker locker(&lockMutex);
	return earnedDeathClaimed || earnedEvidenceGenerationExhausted ? 0 : earnedEvidenceGeneration;
}

void ThreatMap::taintEarnedEvent() {
	if (!EarnedFrsState::isEnabled())
		return;

	Locker locker(&lockMutex);
	earnedAdminTainted = true;
}

void ThreatMap::taintEarnedEventIfAdministrative(CreatureObject*) {
	// God Mode is valid ordinary participation. Explicit administrative damage
	// paths, including /kill, call taintEarnedEvent() directly.
}

bool ThreatMap::isEarnedEventTainted() {
	Locker locker(&lockMutex);
	return earnedAdminTainted;
}

bool ThreatMap::isEarnedParticipationOverflowed() {
	Locker locker(&lockMutex);
	return earnedParticipationOverflowed;
}

bool ThreatMap::claimEarnedDeath(uint64 victimID, uint64 deathTime) {
	if (!EarnedFrsState::isEnabled())
		return false;

	Locker locker(&lockMutex);
	if (earnedDeathClaimed || earnedLifeSequenceExhausted ||
			earnedLifeSequence == UINT64_MAX || victimID == 0 || deathTime == 0)
		return false;
	earnedDeathClaimed = true;
	earnedDeathIdentity.victimID = victimID;
	earnedDeathIdentity.lifeSequence = earnedLifeSequence;
	earnedDeathIdentity.deathTime = deathTime;
	return true;
}

EarnedFrsLifeIdentity ThreatMap::getEarnedDeathIdentity() {
	Locker locker(&lockMutex);
	return earnedDeathClaimed ? earnedDeathIdentity : EarnedFrsLifeIdentity();
}

void ThreatMap::copyEarnedParticipation(std::vector<EarnedFrsParticipationEvidence>& output) {
	Locker locker(&lockMutex);
	output.clear();
	output.reserve(earnedParticipation.size());
	for (int i = 0; i < earnedParticipation.size(); ++i)
		output.push_back(earnedParticipation.elementAt(i).getValue());
}

void ThreatMap::discardEarnedRewardEvidence() {
	Locker locker(&lockMutex);
	earnedParticipation.removeAll();
	if (earnedEvidenceGeneration == UINT64_MAX)
		earnedEvidenceGenerationExhausted = true;
	else
		++earnedEvidenceGeneration;
	earnedDeathClaimed = false;
	earnedDeathIdentity = EarnedFrsLifeIdentity();
}

void ThreatMap::resetEarnedLife() {
	Locker locker(&lockMutex);
	earnedParticipation.removeAll();
	earnedAdminTainted = false;
	earnedParticipationOverflowed = false;
	earnedDeathClaimed = false;
	earnedDeathIdentity = EarnedFrsLifeIdentity();
	if (earnedLifeSequence == UINT64_MAX)
		earnedLifeSequenceExhausted = true;
	else
		++earnedLifeSequence;
	if (earnedEvidenceGeneration == UINT64_MAX)
		earnedEvidenceGenerationExhausted = true;
	else
		++earnedEvidenceGeneration;
}

void ThreatMap::addDamage(CreatureObject* target, uint32 damage, String xp) {
	Locker locker(&lockMutex);

	ManagedReference<TangibleObject*> strongSelf = self.get();
	if (strongSelf == nullptr || strongSelf.get() == target)
		return;

	int idx = find(target);
	String xpToAward = "";

	if (xp == "") {
		WeaponObject* weapon = target->getWeapon();
		xpToAward = weapon->getXpType();
	} else
		xpToAward = xp;

	if (idx == -1) {
		ThreatMapEntry entry;
		entry.addDamage(xpToAward, damage);
		entry.addAggro(1);

		put(target, entry);
		registerObserver(target);

	} else {
		ThreatMapEntry* entry = &elementAt(idx).getValue();
		entry->addDamage(xpToAward, damage);
		entry->addAggro(1);
	}
}

void ThreatMap::removeAll(bool forceRemoveAll) {
	Locker locker(&lockMutex);

	removeObservers();

	for (int i = size() - 1; i >= 0; i--) {
		VectorMapEntry<ManagedReference<CreatureObject*> , ThreatMapEntry> *entry = &elementAt(i);

		ManagedReference<CreatureObject*> key = entry->getKey();
		ThreatMapEntry *value = &entry->getValue();

		ManagedReference<TangibleObject*> selfStrong = self.get();

		// these checks will determine if we should store the damage from the dropped aggressor
		Zone* keyZone = (key != nullptr ? key->getZone() : nullptr);
		Zone* selfZone = (selfStrong != nullptr ? selfStrong->getZone() : nullptr);

		uint32 keyPlanetCRC = (keyZone != nullptr ? keyZone->getPlanetCRC() : 0);
		uint32 selfPlanetCRC = (selfZone != nullptr ? selfZone->getPlanetCRC() : 0);

		if (key == nullptr || selfStrong == nullptr || key->isDead() || !key->isOnline() || keyPlanetCRC != selfPlanetCRC || forceRemoveAll) {
			remove(i);

			if (key != nullptr && threatMapObserver != nullptr)
				key->dropObserver(ObserverEventType::HEALINGRECEIVED, threatMapObserver);
		} else {
			value->setNonAggroDamage(value->getTotalDamage());
			value->addHeal(-value->getHeal()); // don't need to store healing
			value->clearAggro();
		}
	}

	earnedParticipation.removeAll();
	if (earnedEvidenceGeneration == UINT64_MAX)
		earnedEvidenceGenerationExhausted = true;
	else
		++earnedEvidenceGeneration;

	currentThreat = nullptr;
	threatMatrix.clear();
}

void ThreatMap::dropDamage(CreatureObject* target) {
	Locker llocker(&lockMutex);

	ManagedReference<TangibleObject*> selfStrong = self.get();
	if (target == nullptr || selfStrong == nullptr || target->isDead() || !target->isOnline() || target->getPlanetCRC() != selfStrong->getPlanetCRC()) {
		drop(target);

		if (target != nullptr && threatMapObserver != nullptr)
			target->dropObserver(ObserverEventType::HEALINGRECEIVED, threatMapObserver);
	} else {
		ThreatMapEntry *entry = &get(target);
		entry->setNonAggroDamage(entry->getTotalDamage());
		entry->addHeal(-entry->getHeal()); // don't need to store healing
		entry->clearAggro();
	}

	// Keep actual current-fight damage as a non-creditable denominator tombstone.
	// Delivery eligibility is revalidated later; removing this record would let a
	// remaining token hitter inherit the departed actor's share of the budget.
	if (target != nullptr) {
		const int earnedIndex = earnedParticipation.find(target->getObjectID());
		if (earnedIndex >= 0) {
			EarnedFrsParticipationEvidence& evidence =
					earnedParticipation.elementAt(earnedIndex).getValue();
			evidence.effectiveSupport = 0;
			evidence.creditActive = false;
		}
	}
	if (earnedEvidenceGeneration == UINT64_MAX)
		earnedEvidenceGenerationExhausted = true;
	else
		++earnedEvidenceGeneration;

	llocker.release();

	if (currentThreat == target)
		currentThreat = nullptr;
}

bool ThreatMap::setThreatState(CreatureObject* target, uint64 state, uint64 duration, uint64 cooldown) {
	Locker locker(&lockMutex);

	if((hasState(state) && isUniqueState(state))
			|| !cooldownTimerMap.isPast(String::valueOf(state)))
		return false;

	int idx = find(target);

	if (idx == -1) {
		ThreatMapEntry entry;
		entry.setThreatState(state);
		put(target, entry);
		registerObserver(target);

	} else {
		ThreatMapEntry* entry = &elementAt(idx).getValue();
		entry->setThreatState(state);
	}

	if(duration > 0) {
		Reference<ClearThreatStateTask*> clearThreat = new ClearThreatStateTask(self.get(), target, state);
		clearThreat->schedule(duration);
	}

	if(cooldown > 0) {
		cooldownTimerMap.updateToCurrentAndAddMili(String::valueOf(state), duration + cooldown);
	}

	if(isUniqueState(state)) {
		cooldownTimerMap.updateToCurrentTime("doEvaluation");
	}

#ifdef DEBUG
	System::out << "Setting threat state on "  << target->getObjectID() << ": " << state << endl;
#endif

	return true;
}

bool ThreatMap::hasState(uint64 state) {
	Locker locker(&lockMutex);

	for (int i = 0; i < size(); ++i) {
		ThreatMapEntry* entry = &elementAt(i).getValue();
		if(entry->hasState(state))
			return true;
	}

	return false;
}

bool ThreatMap::isUniqueState(uint64 state) {
	return state & ThreatStates::UNIQUESTATE;
}

void ThreatMap::clearThreatState(CreatureObject* target, uint64 state) {
	Locker locker(&lockMutex);

	int idx = find(target);

	if (idx != -1) {
		ThreatMapEntry* entry = &elementAt(idx).getValue();
		entry->clearThreatState(state);

#ifdef DEBUG
		System::out << "Clearing threat state on "  << target->getObjectID() << ": " << state << endl;
#endif
	}
}

uint32 ThreatMap::getTotalDamage() {
	Locker locker(&lockMutex);

	uint32 totalDamage = 0;

	for (int i = 0; i < size(); ++i) {
		ThreatMapEntry* entry = &elementAt(i).getValue();

		totalDamage += entry->getTotalDamage();
	}

	return totalDamage;
}

CreatureObject* ThreatMap::getHighestDamagePlayer() {
	Locker locker(&lockMutex);

	uint32 maxDamage = 0;
	VectorMap<uint64,uint32> damageMap;
	CreatureObject* player = nullptr;

	for (int i = 0; i < size(); ++i) {
		ThreatMapEntry* entry = &elementAt(i).getValue();

		uint32 totalDamage = entry->getTotalDamage();

		CreatureObject* creature = elementAt(i).getKey();

		if (creature->isPlayerCreature()) {
			if(!damageMap.contains(creature->getObjectID())){
				damageMap.put(creature->getObjectID(),totalDamage);
			} else {
				damageMap.get(creature->getObjectID()) += totalDamage;
			}

			if (damageMap.get(creature->getObjectID()) > maxDamage) {
				maxDamage = damageMap.get(creature->getObjectID());
				player = cast<CreatureObject*>(creature);
			}
		} else if (creature->isPet()) {
			CreatureObject* owner = creature->getLinkedCreature().get();

			if (owner != nullptr && owner->isPlayerCreature()) {
				if(!damageMap.contains(owner->getObjectID())){
					damageMap.put(owner->getObjectID(),totalDamage);
				} else {
					damageMap.get(owner->getObjectID()) += totalDamage;
				}

				if (damageMap.get(owner->getObjectID()) > maxDamage) {
					maxDamage = damageMap.get(owner->getObjectID());
					player = cast<CreatureObject*>(owner);
				}
			}
		}
	}

	return player;
}

CreatureObject* ThreatMap::getHighestDamageGroupLeader() {

	Locker locker(&lockMutex);

	VectorMap<uint64,uint32> groupDamageMap;
	int64 highestGroupDmg = 0;

	//Logger::Logger tlog("Threat");

	ManagedReference<CreatureObject*> leaderCreature = nullptr;

	for (int i = 0; i < size(); ++i) {
		ThreatMapEntry* entry = &elementAt(i).getValue();

		uint32 totalDamage = entry->getTotalDamage();

		CreatureObject* creature = elementAt(i).getKey();
		//tlog.info("Group id is " + String::valueOf(creature->getGroupID()),true);
		if (creature->isGrouped()) {

			Reference<CreatureObject*> thisleader = creature->getGroup()->getLeader();
			//tlog.info("leader is " + thisleader->getFirstName(),true);

			if (thisleader == nullptr || !thisleader->isPlayerCreature())
				break;

			if (!groupDamageMap.contains(creature->getGroupID())) {
				//tlog.info("first dmg for group " + String::valueOf(creature->getGroupID()) + " dmg: " + String::valueOf(totalDamage), true);
				groupDamageMap.put(creature->getGroupID(),totalDamage);

			} else {
				groupDamageMap.get(creature->getGroupID()) += totalDamage;
				//tlog.info("adding to group " + String::valueOf(creature->getGroupID()) + "  dmg total: " + String::valueOf(groupDamageMap.get(creature->getGroupID())) + " this player dmg: " + String::valueOf(totalDamage),true);
			}

			if (groupDamageMap.get(creature->getGroupID()) > highestGroupDmg) {
				highestGroupDmg = groupDamageMap.get(creature->getGroupID());
				leaderCreature = thisleader;
			}
		} else if (creature->isPet()) {
			CreatureObject* owner = creature->getLinkedCreature().get();

			if (owner != nullptr && owner->isPlayerCreature()) {
				if (owner->isGrouped()) {
					Reference<CreatureObject*> thisleader = owner->getGroup()->getLeader();

					if (thisleader == nullptr || !thisleader->isPlayerCreature())
						break;

					if (!groupDamageMap.contains(owner->getGroupID())) {
						groupDamageMap.put(owner->getGroupID(),totalDamage);
					} else {
						groupDamageMap.get(owner->getGroupID()) += totalDamage;
					}

					if (groupDamageMap.get(owner->getGroupID()) > highestGroupDmg) {
						highestGroupDmg = groupDamageMap.get(owner->getGroupID());
						leaderCreature = thisleader;
					}
				} else {
					if (!groupDamageMap.contains(owner->getObjectID())) {
						groupDamageMap.put(owner->getObjectID(),totalDamage);
					} else {
						groupDamageMap.get(owner->getObjectID()) += totalDamage;
					}

					if (totalDamage > highestGroupDmg) {
						highestGroupDmg = totalDamage;
						leaderCreature = owner;
					}
				}
			}
		} else {
			//tlog.info("adding single creature damage " + String::valueOf(totalDamage),true);
			groupDamageMap.put(creature->getObjectID(),totalDamage);

			if (totalDamage > highestGroupDmg) {
				highestGroupDmg = totalDamage;
				leaderCreature = creature;
			}

		}
	}
	//tlog.info("highest group is " + leaderCreature->getFirstName() + " damage of " + String::valueOf(highestGroupDmg),true);
	return leaderCreature;
}

CreatureObject* ThreatMap::getHighestThreatCreature() {
	Locker locker(&lockMutex);

	ManagedReference<CreatureObject*> currentThreat = this->currentThreat.get();

	if(currentThreat != nullptr && !currentThreat->isDead() && !currentThreat->isIncapacitated()
			&& !currentThreat->isDestroyed() && !cooldownTimerMap.isPast("doEvaluation"))
		return currentThreat;

	threatMatrix.clear();

	for (int i = 0; i < size(); ++i) {
		ThreatMapEntry* entry = &elementAt(i).getValue();
		CreatureObject* creature = elementAt(i).getKey();

		ManagedReference<CreatureObject*> selfStrong = cast<CreatureObject*>(self.get().get());

		if (!creature->isDead() && !creature->isIncapacitated() && creature->isInRange(selfStrong, 128.f) && creature->isAttackableBy(selfStrong))
			threatMatrix.add(creature, entry);
	}

	this->currentThreat = threatMatrix.getLargestThreat();

	cooldownTimerMap.updateToCurrentAndAddMili("doEvaluation", ThreatMap::EVALUATIONCOOLDOWN);
	return this->currentThreat.get().get();
}

void ThreatMap::addAggro(CreatureObject* target, int value, uint64 duration) {
	Locker locker(&lockMutex);

	ManagedReference<TangibleObject*> strongSelf = self.get();
	if (strongSelf == nullptr || strongSelf.get() == target)
		return;

	int idx = find(target);

	if (idx == -1) {
		ThreatMapEntry entry;
		entry.addAggro(value);
		put(target, entry);
		registerObserver(target);

	} else {
		ThreatMapEntry* entry = &elementAt(idx).getValue();
		entry->addAggro(value);
	}

	if(duration > 0) {
		Reference<RemoveAggroTask*> removeAggroTask = new RemoveAggroTask(self.get(), target, value);
		removeAggroTask->schedule(duration);
	}
}

void ThreatMap::removeAggro(CreatureObject* target, int value) {
	Locker locker(&lockMutex);

	int idx = find(target);

	if (idx != -1) {
		ThreatMapEntry* entry = &elementAt(idx).getValue();
		entry->removeAggro(value);
	}
}

void ThreatMap::clearAggro(CreatureObject* target) {
	Locker locker(&lockMutex);

	int idx = find(target);

	if (idx != -1) {
		ThreatMapEntry entry;
		entry.clearAggro();
	}
}

void ThreatMap::addHeal(CreatureObject* target, int value) {
	Locker locker(&lockMutex);

	ManagedReference<TangibleObject*> strongSelf = self.get();
	if (strongSelf == nullptr || strongSelf.get() == target)
		return;

	int idx = find(target);

	if (idx == -1) {
		ThreatMapEntry entry;
		entry.addHeal(value);
		entry.addAggro(1);
		put(target, entry);
		registerObserver(target);

	} else {
		ThreatMapEntry* entry = &elementAt(idx).getValue();
		entry->addHeal(value);
		entry->addAggro(1);
	}
}
