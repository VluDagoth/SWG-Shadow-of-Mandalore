/*
 * DamageOverTime.h
 *
 *  Created on: 04/06/2010
 *      Author: victor
 */

#ifndef DAMAGEOVERTIME_H_
#define DAMAGEOVERTIME_H_

#include "engine/engine.h"

#include "engine/util/json_utils.h"

#ifdef COMPILE_CORE3_TESTS
#include <atomic>
#include <memory>
#endif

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

class DamageOverTime : public Serializable {
protected:
	uint64 attackerID;
	uint64 type;
	uint8 attribute;
	uint32 strength;
	uint32 duration;

	SerializableTime applied;
	SerializableTime expires;
	SerializableTime nextTick;
	int secondaryStrength;
	uint8 delayedSourceKind;
	uint64 responsiblePlayerID;
	bool sourceWasProtectedKnight;
	SerializableString underworldGeneration;
	bool trialOriginCaptured;
	uint64 trialOwnerID;
	uint64 trialGeneration;
	uint64 trialActorID;
#ifdef COMPILE_CORE3_TESTS
	std::shared_ptr<std::atomic<bool>> testTickCompletionSignal;
#endif

	void executeTickTask(const std::function<void()>& task, const char* name);

public:
	DamageOverTime();
	DamageOverTime(CreatureObject* victim, CreatureObject* attacker, uint64 tp,
			uint8 attrib, uint32 str, uint32 dur, int secondaryStr = 0);

	DamageOverTime(const DamageOverTime& dot);
	DamageOverTime& operator=(const DamageOverTime& dot);

	void addSerializableVariables();

	/*bool toBinaryStream(ObjectOutputStream* stream);
	bool parseFromBinaryStream(ObjectInputStream* stream);*/

	//~DamageOverTime();

	friend void to_json(nlohmann::json& j, const DamageOverTime& t);

	void activate();
	uint32 applyDot(CreatureObject* victim);
	uint32 initDot(CreatureObject* victim, CreatureObject* attacker);
	float reduceTick(float reduction);
	void expireTick() { expires.updateToCurrentTime(); }
	void multiplyDuration (float multiplier);

	// damage methods
	inline uint32 doBleedingTick(CreatureObject* victim, CreatureObject* attacker,
			CreatureObject* provenanceSource);
	inline uint32 doFireTick(CreatureObject* victim, CreatureObject* attacker,
			CreatureObject* provenanceSource);
	inline uint32 doPoisonTick(CreatureObject* victim, CreatureObject* attacker,
			CreatureObject* provenanceSource);
	inline uint32 doDiseaseTick(CreatureObject* victim, CreatureObject* attacker,
			CreatureObject* provenanceSource);
	inline uint32 doForceChokeTick(CreatureObject* victim, CreatureObject* attacker,
			CreatureObject* provenanceSource);

	// Setters
	inline void setAttackerID(uint64 value) {
		attackerID = value;
	}

	inline void setType(uint64 value) {
		type = value;
	}

	inline void setAttribute(uint8 value) {
		attribute = value;
	}

	inline void setStrength(uint32 value) {
		strength = value;
	}

	inline void setDuration(uint32 seconds) {
		duration = seconds;
	}

	inline void setExpires(const Time& time) {
		expires = time;
	}

	inline void setNextTick(const Time& tick) {
		nextTick = tick;
	}

	inline void setSecondaryStrength(int str){
		secondaryStrength = str;
	}
	//Getters
	inline uint64 getAttackerID() {
		return attackerID;
	}

	inline uint64 getType() {
		return type;
	}

	inline uint8 getAttribute() {
		return attribute;
	}

	inline uint32 getStrength() {
		return strength;
	}

	inline uint32 getDuration() {
		return duration;
	}

	inline bool isActivated() {
		return !expires.isPast();
	}

	inline bool isPast() {
		return expires.isPast();
	}

	inline bool isFuture() {
		return expires.isFuture();
	}

	inline bool isPresent() {
		return expires.isPresent();
	}

	inline bool nextTickPast() {
		return nextTick.isPast();
	}

	inline Time getApplied() {
		return applied;
	}

	inline Time getNextTick() {
		return nextTick;
	}

	inline Time getExpires() {
		return expires;
	}

	inline int getSecondaryStrength() {
		return secondaryStrength;
	}

	inline uint8 getDelayedSourceKind() const {
		return delayedSourceKind;
	}

	inline uint64 getResponsiblePlayerID() const {
		return responsiblePlayerID;
	}

	inline bool wasSourceProtectedKnight() const {
		return sourceWasProtectedKnight;
	}

	inline bool hasCapturedTrialOrigin() const { return trialOriginCaptured; }
	inline uint64 getTrialOwnerID() const { return trialOwnerID; }
	inline uint64 getTrialGeneration() const { return trialGeneration; }
	inline uint64 getTrialActorID() const { return trialActorID; }

#ifdef COMPILE_CORE3_TESTS
	// Gives engine-linked tests a lifetime-safe acknowledgement from the actual
	// scheduled callback. It is neither serialized nor present in release builds.
	inline void setTestTickCompletionSignal(
			const std::shared_ptr<std::atomic<bool>>& signal) {
		testTickCompletionSignal = signal;
	}
#endif


};


#endif /* DAMAGEOVERTIME_H_ */
