/*
 * ThreatMap.h
 *
 *  Created on: 13/07/2010
 *      Author: victor
 */

#ifndef THREATMAP_H_
#define THREATMAP_H_



#include "engine/engine.h"
#include "ThreatMatrix.h"
#include "server/zone/objects/tangible/threat/ThreatMapObserver.h"
#include "server/zone/objects/creature/variables/CooldownTimerMap.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include <vector>

namespace server {
namespace zone {
namespace objects {
namespace creature {
class CreatureObject;
}
}
}
}

using namespace server::zone::objects::creature;

struct EarnedFrsLifeIdentity {
	uint64 victimID = 0;
	uint64 lifeSequence = 0;
	uint64 deathTime = 0;

	bool isValid() const {
		return victimID != 0 && lifeSequence != 0 && deathTime != 0;
	}
};

struct EarnedFrsParticipationEvidence {
	uint64 actorID = 0;
	uint64 petOwnerID = 0;
	uint64 effectiveDamage = 0;
	uint64 effectiveSupport = 0;
	uint64 lastDamageMillis = 0;
	bool creaturePet = false;
	bool creditActive = false;
};


namespace server {
namespace zone {
namespace objects {
namespace tangible {
namespace threat {

//#define DEBUG

class ThreatMapEntry : public VectorMap<String, uint32> {

	int aggroMod;
	uint64 threatBitmask;
	int healAmount;
	uint32 nonAggroDamageTotal;
	uint64 lastDamageMillis;

public:
	ThreatMapEntry() {
		setNullValue(0);
		aggroMod = 0;
		threatBitmask = 0;
		healAmount = 0;
		nonAggroDamageTotal = 0;
		lastDamageMillis = 0;
	}

	ThreatMapEntry(const ThreatMapEntry& e) : VectorMap<String, uint32>(e) {
		setNullValue(0);
		aggroMod = e.aggroMod;
		threatBitmask = e.threatBitmask;
		healAmount = e.healAmount;
		nonAggroDamageTotal = e.nonAggroDamageTotal;
		lastDamageMillis = e.lastDamageMillis;
	}

	ThreatMapEntry& operator=(const ThreatMapEntry& e) {
		if (this == &e)
			return *this;

		aggroMod = e.aggroMod;
		threatBitmask = e.threatBitmask;
		healAmount = e.healAmount;
		nonAggroDamageTotal = e.nonAggroDamageTotal;
		lastDamageMillis = e.lastDamageMillis;

		VectorMap<String, uint32>::operator=(e);

		return *this;
	}

	void addDamage(WeaponObject* weapon, uint32 damage);
	void addDamage(String xp, uint32 damage);

	void setThreatState(uint64 state);
	bool hasState(uint64 state);
	void clearThreatState(uint64 state);

	void addAggro(int value) {
		aggroMod += value;
	}

	void addHeal(int value) {
		healAmount += value;
	}

	int getHeal() {
		return healAmount;
	}

	int getAggroMod() {
		return aggroMod;
	}

	void removeAggro(int value) {
		aggroMod -= value;
	}

	void clearAggro() {
		aggroMod = 0;
	}

	uint32 getTotalDamage() {
		uint32 totalDamage = 0;

		for (int i = 0; i < size(); i++)
			totalDamage += elementAt(i).getValue();

		return totalDamage;
	}

	uint64 getLastDamageMillis() const {
		return lastDamageMillis;
	}

	void setNonAggroDamage(uint32 amount) {
		nonAggroDamageTotal = amount;
	}

	uint32 getNonAggroDamage() {
		return nonAggroDamageTotal;
	}
};

class ThreatMap : public VectorMap<ManagedReference<CreatureObject*> , ThreatMapEntry> {
public:
	/// Time between normal target evaluation
	enum {
		EVALUATIONCOOLDOWN = 24000
	};

protected:
	ManagedWeakReference<TangibleObject*> self;
	CooldownTimerMap cooldownTimerMap;
	ManagedWeakReference<CreatureObject*> currentThreat;
	ThreatMatrix threatMatrix;
	ManagedReference<ThreatMapObserver*> threatMapObserver;
	mutable Mutex lockMutex;
	// Earned-FRS-only transient evidence; never participates in ordinary aggro/XP.
	VectorMap<uint64, EarnedFrsParticipationEvidence> earnedParticipation;
	bool earnedAdminTainted = false;
	bool earnedParticipationOverflowed = false;
	bool earnedDeathClaimed = false;
	bool earnedLifeSequenceExhausted = false;
	uint64 earnedLifeSequence = 1;
	bool earnedEvidenceGenerationExhausted = false;
	uint64 earnedEvidenceGeneration = 1;
	EarnedFrsLifeIdentity earnedDeathIdentity;

public:
	ThreatMap(TangibleObject* me) : VectorMap<ManagedReference<CreatureObject*> , ThreatMapEntry>(1, 0) {
		self = me;
		currentThreat = nullptr;
		setNoDuplicateInsertPlan();
	}

	ThreatMap(const ThreatMap& map) : VectorMap<ManagedReference<CreatureObject*> , ThreatMapEntry>(map), lockMutex() {
		Locker earnedLocker(&map.lockMutex);
		setNoDuplicateInsertPlan();
		self = map.self;
		currentThreat = map.currentThreat;
		threatMapObserver = map.threatMapObserver;
		threatMatrix = map.threatMatrix;
		cooldownTimerMap = map.cooldownTimerMap;
		earnedParticipation = map.earnedParticipation;
		earnedAdminTainted = map.earnedAdminTainted;
		earnedParticipationOverflowed = map.earnedParticipationOverflowed;
		earnedDeathClaimed = map.earnedDeathClaimed;
		earnedLifeSequenceExhausted = map.earnedLifeSequenceExhausted;
		earnedLifeSequence = map.earnedLifeSequence;
		earnedEvidenceGenerationExhausted = map.earnedEvidenceGenerationExhausted;
		earnedEvidenceGeneration = map.earnedEvidenceGeneration;
		earnedDeathIdentity = map.earnedDeathIdentity;
	}

	ThreatMap& operator=(const ThreatMap& map) {
		if (this == &map)
			return *this;

		Locker sourceLocker(&map.lockMutex);
		Locker destinationLocker(&lockMutex);
		setNoDuplicateInsertPlan();
		self = map.self;
		currentThreat = map.currentThreat;
		threatMapObserver = map.threatMapObserver;
		threatMatrix = map.threatMatrix;
		cooldownTimerMap = map.cooldownTimerMap;
		earnedParticipation = map.earnedParticipation;
		earnedAdminTainted = map.earnedAdminTainted;
		earnedParticipationOverflowed = map.earnedParticipationOverflowed;
		earnedDeathClaimed = map.earnedDeathClaimed;
		earnedLifeSequenceExhausted = map.earnedLifeSequenceExhausted;
		earnedLifeSequence = map.earnedLifeSequence;
		earnedEvidenceGenerationExhausted = map.earnedEvidenceGenerationExhausted;
		earnedEvidenceGeneration = map.earnedEvidenceGeneration;
		earnedDeathIdentity = map.earnedDeathIdentity;

		VectorMap<ManagedReference<CreatureObject*> , ThreatMapEntry>::operator =(map);

		return *this;
	}


	~ThreatMap() {
	}

	void removeAll(bool forceRemoveAll = false);

	void removeObservers();

	void addDamage(CreatureObject* target, uint32 damage, String xp = "");
	void addEarnedEffectiveDamage(CreatureObject* actor, uint64 damage);
	void addEarnedEffectiveSupport(CreatureObject* actor, uint64 support,
			uint64 expectedEvidenceGeneration);
	uint64 captureEarnedEvidenceGeneration();
	void taintEarnedEvent();
	void taintEarnedEventIfAdministrative(CreatureObject* actor);
	bool isEarnedEventTainted();
	bool isEarnedParticipationOverflowed();
	bool claimEarnedDeath(uint64 victimID, uint64 deathTime);
	EarnedFrsLifeIdentity getEarnedDeathIdentity();
	void copyEarnedParticipation(std::vector<EarnedFrsParticipationEvidence>& output);
	void discardEarnedRewardEvidence();
	void resetEarnedLife();
	void dropDamage(CreatureObject* target);

	bool setThreatState(CreatureObject* target, uint64 state, uint64 duration = 0, uint64 cooldown = 0);
	void clearThreatState(CreatureObject* target, uint64 state);

	bool hasState(uint64 state);
	bool isUniqueState(uint64 state);

	CreatureObject* getHighestDamagePlayer();
	CreatureObject* getHighestDamageGroupLeader();

	CreatureObject* getHighestThreatCreature();
	uint32 getTotalDamage();

	void addAggro(CreatureObject* target, int value, uint64 duration = 0);
	void removeAggro(CreatureObject* target, int value);
	void clearAggro(CreatureObject* target);

	void addHeal(CreatureObject* target, int value);
private:

	void registerObserver(CreatureObject* target);

};

}
}
}
}
}

using namespace server::zone::objects::tangible::threat;

#endif /* THREATMAP_H_ */
