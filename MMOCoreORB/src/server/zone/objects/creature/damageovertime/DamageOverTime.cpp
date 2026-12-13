/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions. */


#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/objects/creature/VluPercentageSafety.h"
#include "templates/params/creature/CreatureState.h"
#include "engine/core/Core.h"
#include "engine/orb/DistributedObjectBroker.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/commands/effect/CommandEffect.h"
#include "DamageOverTime.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/frs/KnightPvpPolicy.h"
#include "server/zone/managers/faction/VluStronghold.h"
#include "server/zone/managers/jedi/PersonalJediTrialManager.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"

namespace {
	ManagedReference<CreatureObject*> findDotSource(ZoneServer* zoneServer, uint64 objectID) {
		if (objectID == 0)
			return nullptr;

		ManagedReference<CreatureObject*> source = zoneServer == nullptr ? nullptr :
				zoneServer->getObject(objectID).castTo<CreatureObject*>();
		if (source != nullptr)
			return source;

		DistributedObjectBroker* broker =
				dynamic_cast<DistributedObjectBroker*>(Core::getObjectBroker());
		if (broker == nullptr || broker->getObjectManager() == nullptr)
			return nullptr;
		Reference<DistributedObject*> distributedSource = broker->lookUp(objectID);
		return dynamic_cast<CreatureObject*>(distributedSource.get());
	}

	String getDotXpType(CreatureObject* attacker, uint64 dotType) {
		if (dotType == CommandEffect::FORCECHOKE)
			return "jedi_general";

		if (attacker == nullptr)
			return "";

		if (attacker->isPet())
			return "creaturehandler";

		WeaponObject* weapon = attacker->getWeapon();

		return weapon != nullptr ? weapon->getXpType() : "";
	}

#ifdef COMPILE_CORE3_TESTS
	std::function<void()> makeTickAcknowledgement(
			const std::shared_ptr<std::atomic<bool>>& completionSignal) {
		if (completionSignal == nullptr)
			return {};
		return [completionSignal] {
			completionSignal->store(true, std::memory_order_release);
		};
	}
#endif

	void runAuthorizedDelayedMutation(CreatureObject* victim,
			CreatureObject* attributionSource,
			KnightPvpPolicy::DelayedSourceKind sourceKind,
			uint64 controllerID, bool protectedSource,
			const std::function<void()>& mutation,
			const std::function<void()>& terminalAcknowledgement,
			uint8 retry = 0) {
		constexpr uint8 MAX_RETRIES = 64;
		try {
			const auto result = KnightPvpPolicy::runAuthorizedDelayedDamage(victim,
					attributionSource, sourceKind, controllerID, protectedSource, mutation);
			if (result != KnightPvpPolicy::DelayedDamageExecutionResult::CONTENDED) {
				if (terminalAcknowledgement)
					terminalAcknowledgement();
				return;
			}
			if (retry >= MAX_RETRIES) {
				Logger::console.error("DamageOverTime: delayed mutation lock contention exceeded retry limit");
				if (terminalAcknowledgement)
					terminalAcknowledgement();
				return;
			}

			Reference<CreatureObject*> victimRef = victim;
			Reference<CreatureObject*> sourceRef = attributionSource;
			Core::getTaskManager()->scheduleTask([victimRef, sourceRef, sourceKind,
					controllerID, protectedSource, mutation, terminalAcknowledgement, retry] {
				runAuthorizedDelayedMutation(victimRef, sourceRef, sourceKind,
						controllerID, protectedSource, mutation,
						terminalAcknowledgement, retry + 1);
			}, "AuthorizedDelayedDamageRetry", 5);
		} catch (...) {
			if (terminalAcknowledgement)
				terminalAcknowledgement();
			throw;
		}
	}
}

DamageOverTime::DamageOverTime() {
	setAttackerID(0);
	setType(CreatureState::BLEEDING);
	setAttribute(CreatureAttribute::HEALTH);
	strength = 0;
	setDuration(0);
	setExpires(Time((uint32) 0));
	setSecondaryStrength(0);
	delayedSourceKind = static_cast<uint8>(
			KnightPvpPolicy::DelayedSourceKind::LEGACY_UNKNOWN);
	responsiblePlayerID = 0;
	sourceWasProtectedKnight = false;
	trialOriginCaptured = false;
	trialOwnerID = 0;
	trialGeneration = 0;
	trialActorID = 0;
	addSerializableVariables();
}

DamageOverTime::DamageOverTime(CreatureObject* victim,
		CreatureObject* attacker,
		uint64 tp,
		uint8 attrib,
		uint32 str,
		uint32 dur,
		int secondaryStrength) {

	setAttackerID(0);
	if (attacker != nullptr)
		setAttackerID(attacker->getObjectID());
	const KnightPvpPolicy::DelayedDamageSource source =
			KnightPvpPolicy::captureDelayedDamageSource(attacker);
	delayedSourceKind = static_cast<uint8>(source.kind);
	responsiblePlayerID = source.controllerID;
	sourceWasProtectedKnight = source.protectedKnight;
	underworldGeneration = VluStronghold::generation(victim,attacker);
	const PersonalJediTrials::RegisteredDamageOverTimeOrigin trialOrigin =
			PersonalJediTrials::Manager::instance().captureRegisteredDamageOverTimeOrigin(
					victim, attacker);
	trialOriginCaptured = trialOrigin.captured;
	trialOwnerID = trialOrigin.ownerID;
	trialGeneration = trialOrigin.generation;
	trialActorID = trialOrigin.actorID;

	setType(tp);
	setAttribute(attrib);
	strength = str;
	setDuration(dur);
	setSecondaryStrength(secondaryStrength);
	applied.updateToCurrentTime();
	activate();

	addSerializableVariables();
}

DamageOverTime::DamageOverTime(const DamageOverTime& dot) : Object(), Serializable() {
	addSerializableVariables();

	attackerID = dot.attackerID;
	type = dot.type;
	attribute = dot.attribute;
	strength = dot.strength;
	duration = dot.duration;
	applied = dot.applied;
	expires = dot.expires;
	nextTick = dot.nextTick;
	secondaryStrength = dot.secondaryStrength;
	delayedSourceKind = dot.delayedSourceKind;
	responsiblePlayerID = dot.responsiblePlayerID;
	sourceWasProtectedKnight = dot.sourceWasProtectedKnight;
	underworldGeneration = dot.underworldGeneration;
	trialOriginCaptured = dot.trialOriginCaptured;
	trialOwnerID = dot.trialOwnerID;
	trialGeneration = dot.trialGeneration;
	trialActorID = dot.trialActorID;
#ifdef COMPILE_CORE3_TESTS
	testTickCompletionSignal = dot.testTickCompletionSignal;
#endif

}

DamageOverTime& DamageOverTime::operator=(const DamageOverTime& dot) {
	if (this == &dot)
		return *this;

	attackerID = dot.attackerID;
	type = dot.type;
	attribute = dot.attribute;
	strength = dot.strength;
	duration = dot.duration;
	applied = dot.applied;
	expires = dot.expires;
	nextTick = dot.nextTick;
	secondaryStrength = dot.secondaryStrength;
	delayedSourceKind = dot.delayedSourceKind;
	responsiblePlayerID = dot.responsiblePlayerID;
	sourceWasProtectedKnight = dot.sourceWasProtectedKnight;
	underworldGeneration = dot.underworldGeneration;
	trialOriginCaptured = dot.trialOriginCaptured;
	trialOwnerID = dot.trialOwnerID;
	trialGeneration = dot.trialGeneration;
	trialActorID = dot.trialActorID;
#ifdef COMPILE_CORE3_TESTS
	testTickCompletionSignal = dot.testTickCompletionSignal;
#endif


	return *this;
}

void DamageOverTime::executeTickTask(const std::function<void()>& task,
		const char* name) {
	Core::getTaskManager()->executeTask([task] { task(); }, name);
}

void DamageOverTime::addSerializableVariables() {
	addSerializableVariable("attackerID", &attackerID);
	addSerializableVariable("type", &type);
	addSerializableVariable("attribute", &attribute);
	addSerializableVariable("strength", &strength);
	addSerializableVariable("duration", &duration);
	addSerializableVariable("applied", &applied);
	addSerializableVariable("expires", &expires);
	addSerializableVariable("nextTick", &nextTick);
	addSerializableVariable("secondaryStrength", &secondaryStrength);
	addSerializableVariable("delayedSourceKind", &delayedSourceKind);
	addSerializableVariable("responsiblePlayerID", &responsiblePlayerID);
	addSerializableVariable("sourceWasProtectedKnight", &sourceWasProtectedKnight);
	addSerializableVariable("underworldGeneration", &underworldGeneration);
	addSerializableVariable("trialOriginCaptured", &trialOriginCaptured);
	addSerializableVariable("trialOwnerID", &trialOwnerID);
	addSerializableVariable("trialGeneration", &trialGeneration);
	addSerializableVariable("trialActorID", &trialActorID);

}

void to_json(nlohmann::json& j, const DamageOverTime& t) {
	j["attackerID"] = t.attackerID;
	j["type"] = t.type;
	j["attribute"] = t.attribute;
	j["strength"] = t.strength;
	j["duration"] = t.duration;
	j["applied"] = t.applied;
	j["expires"] = t.expires;
	j["nextTick"] = t.nextTick;
	j["secondaryStrength"] = t.secondaryStrength;
	j["delayedSourceKind"] = t.delayedSourceKind;
	j["responsiblePlayerID"] = t.responsiblePlayerID;
	j["sourceWasProtectedKnight"] = t.sourceWasProtectedKnight;
	j["underworldGeneration"] = t.underworldGeneration;
	j["trialOriginCaptured"] = t.trialOriginCaptured;
	j["trialOwnerID"] = t.trialOwnerID;
	j["trialGeneration"] = t.trialGeneration;
	j["trialActorID"] = t.trialActorID;
}

void DamageOverTime::activate() {
	expires.updateToCurrentTime();
	expires.addMiliTime(duration * 1000);
}

uint32 DamageOverTime::applyDot(CreatureObject* victim) {
	if (expires.isPast() || !nextTick.isPast())
		return 0;

	nextTick.updateToCurrentTime();

	uint32 power = 0;
	ZoneServer* zoneServer = victim == nullptr ? nullptr : victim->getZoneServer();
	ManagedReference<CreatureObject*> provenanceSource = findDotSource(zoneServer, attackerID);

	if (delayedSourceKind == static_cast<uint8>(
			KnightPvpPolicy::DelayedSourceKind::LEGACY_UNKNOWN)) {
		KnightPvpPolicy::DelayedDamageSource source;
		if (attackerID == 0) {
			source = KnightPvpPolicy::captureDelayedDamageSource(nullptr);
		} else if (provenanceSource != nullptr) {
			source = KnightPvpPolicy::captureDelayedDamageSource(provenanceSource);
		} else {
			source = {KnightPvpPolicy::DelayedSourceKind::LEGACY_UNKNOWN, 0, false};
		}
		delayedSourceKind = static_cast<uint8>(source.kind);
		responsiblePlayerID = source.controllerID;
		sourceWasProtectedKnight = source.protectedKnight;
	}

	ManagedReference<CreatureObject*> attacker = provenanceSource;
	// Voluntary policy retains the responsible player so delayed consent can be
	// revalidated after a proxy disappears. Forced mode must preserve the legacy
	// mutation attribution: an unresolved original attacker falls back to the
	// victim, while the captured controller remains separate policy provenance.
	if (attacker == nullptr && responsiblePlayerID != 0 &&
			KnightPvpPolicy::configuredMode() !=
					KnightPvpPolicy::Mode::FORCED_OVERT_PVP)
		attacker = findDotSource(zoneServer, responsiblePlayerID);
	if (attacker == nullptr)
		attacker = victim;

	switch(type) {
	case CreatureState::BLEEDING:
		power = doBleedingTick(victim, attacker, provenanceSource);
		nextTick.addMiliTime(20000);
		break;
	case CreatureState::POISONED:
		power = doPoisonTick(victim, attacker, provenanceSource);
		nextTick.addMiliTime(10000);
		break;
	case CreatureState::DISEASED:
		power = doDiseaseTick(victim, attacker, provenanceSource);
		nextTick.addMiliTime(40000);
		break;
	case CreatureState::ONFIRE:
		power = doFireTick(victim, attacker, provenanceSource);
		nextTick.addMiliTime(10000);
		break;
	case CommandEffect::FORCECHOKE:
		power = doForceChokeTick(victim, attacker, provenanceSource);
		nextTick.addMiliTime(5000);
		break;
	}

	return power;
}

uint32 DamageOverTime::initDot(CreatureObject* victim, CreatureObject* attacker) {
	uint32 power = 0;
	int absorptionMod = 0;
	nextTick.updateToCurrentTime();

	switch(type) {
	case CreatureState::BLEEDING:
		absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_bleeding")));
		nextTick.addMiliTime(20000);
		break;
	case CreatureState::ONFIRE:
		absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_fire")));
		nextTick.addMiliTime(10000);
		break;
	case CreatureState::POISONED:
		absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_poison")));
		nextTick.addMiliTime(10000);
		break;
	case CreatureState::DISEASED:
		absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_disease")));
		nextTick.addMiliTime(40000);
		break;
	case CommandEffect::FORCECHOKE:
		nextTick.addMiliTime(5000);
		strength *= ((100 - System::random(20)) * 0.01f);
		victim->showFlyText("combat_effects", "choke", 0xFF, 0, 0);

		break;
	}

	power = (uint32)(strength * (1.f - absorptionMod / 100.f));

	//victim->addDamage(attacker,1);

	return power;
}

uint32 DamageOverTime::doBleedingTick(CreatureObject* victim, CreatureObject* attacker,
		CreatureObject* provenanceSource) {
	// TODO: Do we try to resist again?
	// we need to allow dots to tick while incapped, but not do damage
	if (victim->isIncapacitated() && victim->isFeigningDeath() == false)
		return 0;

	uint32 attr = victim->getHAM(attribute);
	int absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_bleeding")));

	// absorption reduces the strength of a dot by the given %.
	int damage = (int)(strength * (1.f - absorptionMod / 100.f));
	if (attr < damage) {
		//System::out << "setting strength to " << attr -1 << endl;
		damage = attr - 1;
	}

	Reference<CreatureObject*> attackerRef = attacker;
	Reference<CreatureObject*> provenanceSourceRef = provenanceSource;
	Reference<CreatureObject*> victimRef = victim;
	auto attribute = this->attribute;
	auto dotType = this->type;

	auto sourceKind = delayedSourceKind;
	auto sourceControllerID = responsiblePlayerID;
	auto protectedSource = sourceWasProtectedKnight;
	const String strongholdOrigin = underworldGeneration;
	const PersonalJediTrials::RegisteredDamageOverTimeOrigin trialOrigin{
			trialOriginCaptured, trialOwnerID, trialGeneration, trialActorID};
#ifdef COMPILE_CORE3_TESTS
	const auto terminalAcknowledgement = makeTickAcknowledgement(testTickCompletionSignal);
#else
	const std::function<void()> terminalAcknowledgement;
#endif

	executeTickTask([victimRef, attackerRef, provenanceSourceRef,
			attribute, dotType, damage, sourceKind, sourceControllerID, protectedSource,
			trialOrigin, strongholdOrigin, terminalAcknowledgement] () {
		runAuthorizedDelayedMutation(victimRef, attackerRef,
				static_cast<KnightPvpPolicy::DelayedSourceKind>(sourceKind),
				sourceControllerID, protectedSource, [=] {
			VluStronghold::DamageLease strongholdDamage(victimRef,provenanceSourceRef,strongholdOrigin);
			if(!strongholdDamage.allowed())return;
			PersonalJediTrials::ScopedRegisteredDamageOverTime trialDamage(
				victimRef, provenanceSourceRef, trialOrigin);
		if (!trialDamage.mayApply())
			return;

		victimRef->inflictDamage(attackerRef, attribute, damage, false, getDotXpType(attackerRef, dotType), true, false);

		if (victimRef->hasAttackDelay())
			victimRef->removeAttackDelay();

		victimRef->playEffect("clienteffect/dot_bleeding.cef","");
		}, terminalAcknowledgement);
	}, "BleedTickLambda");

	return damage;
}

uint32 DamageOverTime::doFireTick(CreatureObject* victim, CreatureObject* attacker,
		CreatureObject* provenanceSource) {
	// we need to allow dots to tick while incapped, but not do damage
	if (victim->isIncapacitated() && victim->isFeigningDeath() == false)
		return 0;

	uint32 attr = victim->getHAM(attribute);
	int absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_fire")));

	// absorption reduces the strength of a dot by the given %.
	int damage = (int)(strength * (1.f - absorptionMod / 100.f));
	if (attr < damage) {
		//System::out << "setting strength to " << attr -1 << endl;
		damage = attr - 1;
	}

	int woundsToApply = (int)(secondaryStrength * (1.f + victim->getShockWounds() / 100.0f));
	int maxWoundsToApply = victim->getBaseHAM(attribute) - 1 - victim->getWounds(attribute);

	woundsToApply = Math::min(woundsToApply, maxWoundsToApply);

	Reference<CreatureObject*> attackerRef = attacker;
	Reference<CreatureObject*> provenanceSourceRef = provenanceSource;
	Reference<CreatureObject*> victimRef = victim;
	auto attribute = this->attribute;
	auto secondaryStrength = this->secondaryStrength;
	auto dotType = this->type;
	auto sourceKind = delayedSourceKind;
	auto sourceControllerID = responsiblePlayerID;
	auto protectedSource = sourceWasProtectedKnight;
	const String strongholdOrigin = underworldGeneration;
	const PersonalJediTrials::RegisteredDamageOverTimeOrigin trialOrigin{
			trialOriginCaptured, trialOwnerID, trialGeneration, trialActorID};
#ifdef COMPILE_CORE3_TESTS
	const auto terminalAcknowledgement = makeTickAcknowledgement(testTickCompletionSignal);
#else
	const std::function<void()> terminalAcknowledgement;
#endif

	executeTickTask([victimRef, attackerRef, provenanceSourceRef,
			attribute, dotType, woundsToApply, secondaryStrength, damage, sourceKind,
			sourceControllerID, protectedSource, trialOrigin, strongholdOrigin,
			terminalAcknowledgement] () {
		runAuthorizedDelayedMutation(victimRef, attackerRef,
				static_cast<KnightPvpPolicy::DelayedSourceKind>(sourceKind),
				sourceControllerID, protectedSource, [=] {
			VluStronghold::DamageLease strongholdDamage(victimRef,provenanceSourceRef,strongholdOrigin);
			if(!strongholdDamage.allowed())return;
			PersonalJediTrials::ScopedRegisteredDamageOverTime trialDamage(
				victimRef, provenanceSourceRef, trialOrigin);
		if (!trialDamage.mayApply())
			return;

		if (woundsToApply > 0) {
			// need to do damage to account for wounds first, or it will possibly get
			// applied twice
			if (attribute % 3 == 0)
				victimRef->inflictDamage(attackerRef, attribute, woundsToApply, true);

			victimRef->addWounds(attribute, woundsToApply, true, false);
		}

		victimRef->addShockWounds((int)(secondaryStrength * 0.075f));

		victimRef->inflictDamage(attackerRef, attribute - attribute % 3, damage, true, getDotXpType(attackerRef, dotType), true, false);
		if (victimRef->hasAttackDelay())
			victimRef->removeAttackDelay();

		victimRef->playEffect("clienteffect/dot_fire.cef","");
		}, terminalAcknowledgement);
	}, "FireTickLambda");

	return damage;
}

uint32 DamageOverTime::doPoisonTick(CreatureObject* victim, CreatureObject* attacker,
		CreatureObject* provenanceSource) {
	// we need to allow dots to tick while incapped, but not do damage
	if (victim->isIncapacitated() && victim->isFeigningDeath() == false)
		return 0;

	uint32 attr = victim->getHAM(attribute);

	int absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_poison")));
	

	int damage = (int)(strength);
	int damagePrt0;
	int damagePrt1 = 0;
	int damagePrt2 = 0;
	if (damage < 400)
		damagePrt0 = damage;
	else
		damagePrt0 = 400;
	if (damage > 400)
		damagePrt1 = damage - 400;
	if (damage > 1000){
		damagePrt2 = damage - 1000;
		damagePrt1 = 600;
	} 
	//int totalDamage = damage;
	//int tempDamage = 0;


	// absorption reduces the strength of a dot by the given %.
	if (damagePrt1 > 0){
		absorptionMod = Math::max(0, Math::min(25, victim->getSkillMod("absorption_poison"))) + 25;
		damagePrt1 = (int)(damagePrt1 * (1.f - absorptionMod / 100.f));
	}
	if (damagePrt2 > 0){
		absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_poison"))) + 25;
		damagePrt2 = (int)(damagePrt2 * (1.f - absorptionMod / 100.f));
	}
	int totalDamage = damagePrt0 + damagePrt1 + damagePrt2;
	if (attr < totalDamage) {
		//System::out << "setting strength to " << attr -1 << endl;
		damage = attr - 1;
	}

	Reference<CreatureObject*> attackerRef = attacker;
	Reference<CreatureObject*> provenanceSourceRef = provenanceSource;
	Reference<CreatureObject*> victimRef = victim;
	auto attribute = this->attribute;
	auto dotType = this->type;
	auto sourceKind = delayedSourceKind;
	auto sourceControllerID = responsiblePlayerID;
	auto protectedSource = sourceWasProtectedKnight;
	const String strongholdOrigin = underworldGeneration;
	const PersonalJediTrials::RegisteredDamageOverTimeOrigin trialOrigin{
			trialOriginCaptured, trialOwnerID, trialGeneration, trialActorID};
#ifdef COMPILE_CORE3_TESTS
	const auto terminalAcknowledgement = makeTickAcknowledgement(testTickCompletionSignal);
#else
	const std::function<void()> terminalAcknowledgement;
#endif

	executeTickTask([victimRef, attackerRef, provenanceSourceRef,
			attribute, dotType, totalDamage, sourceKind, sourceControllerID, protectedSource,
			trialOrigin, strongholdOrigin, terminalAcknowledgement] () {
		runAuthorizedDelayedMutation(victimRef, attackerRef,
				static_cast<KnightPvpPolicy::DelayedSourceKind>(sourceKind),
				sourceControllerID, protectedSource, [=] {
			VluStronghold::DamageLease strongholdDamage(victimRef,provenanceSourceRef,strongholdOrigin);
			if(!strongholdDamage.allowed())return;
			PersonalJediTrials::ScopedRegisteredDamageOverTime trialDamage(
				victimRef, provenanceSourceRef, trialOrigin);
		if (!trialDamage.mayApply())
			return;

		victimRef->inflictDamage(attackerRef, attribute, totalDamage, false, getDotXpType(attackerRef, dotType), true, false);
		if (victimRef->hasAttackDelay())
			victimRef->removeAttackDelay();

		victimRef->playEffect("clienteffect/dot_poisoned.cef","");
		}, terminalAcknowledgement);
	}, "PoisonTickLambda");

	return totalDamage;
}

uint32 DamageOverTime::doDiseaseTick(CreatureObject* victim, CreatureObject* attacker,
		CreatureObject* provenanceSource) {
	// we need to allow dots to tick while incapped, but not do damage
	if (victim->isIncapacitated() && victim->isFeigningDeath() == false)
		return 0;

	//int absorptionMod = Math::max(0, Math::min(50, victim->getSkillMod("absorption_disease")));
	int absorptionMod = 0;
	if (strength > 400 && victim->isPlayerCreature())
		absorptionMod = 75;
	
	// absorption reduces the strength of a dot by the given %.
	// make sure that the CM dots modify the strength
	int damage = (int)(strength * (1.f - absorptionMod / 100.f) * (1.f + victim->getShockWounds() / 100.0f));
	int maxDamage = victim->getBaseHAM(attribute) - 1 - victim->getWounds(attribute);

	damage = Math::min(damage, maxDamage);

	Reference<CreatureObject*> attackerRef = attacker;
	Reference<CreatureObject*> provenanceSourceRef = provenanceSource;
	Reference<CreatureObject*> victimRef = victim;
	auto attribute = this->attribute;
	auto strength = this->strength;
	auto sourceKind = delayedSourceKind;
	auto sourceControllerID = responsiblePlayerID;
	auto protectedSource = sourceWasProtectedKnight;
	const String strongholdOrigin = underworldGeneration;
	const PersonalJediTrials::RegisteredDamageOverTimeOrigin trialOrigin{
			trialOriginCaptured, trialOwnerID, trialGeneration, trialActorID};
#ifdef COMPILE_CORE3_TESTS
	const auto terminalAcknowledgement = makeTickAcknowledgement(testTickCompletionSignal);
#else
	const std::function<void()> terminalAcknowledgement;
#endif

	executeTickTask([victimRef, attackerRef, provenanceSourceRef,
			attribute, damage, strength, sourceKind, sourceControllerID, protectedSource,
			trialOrigin, strongholdOrigin, terminalAcknowledgement] () {
		runAuthorizedDelayedMutation(victimRef, attackerRef,
				static_cast<KnightPvpPolicy::DelayedSourceKind>(sourceKind),
				sourceControllerID, protectedSource, [=] {
			VluStronghold::DamageLease strongholdDamage(victimRef,provenanceSourceRef,strongholdOrigin);
			if(!strongholdDamage.allowed())return;
			PersonalJediTrials::ScopedRegisteredDamageOverTime trialDamage(
				victimRef, provenanceSourceRef, trialOrigin);
		if (!trialDamage.mayApply())
			return;

		if ((int)damage > 0) {
			// need to do damage to account for wounds first, or it will possibly get
			// applied twice
			if (attribute % 3 == 0)
				victimRef->inflictDamage(attackerRef, attribute, damage, true);

			victimRef->addWounds(attribute, damage, true, false);
		}

		victimRef->addShockWounds((int)(strength * 0.075f));

		if (victimRef->hasAttackDelay())
			victimRef->removeAttackDelay();

		victimRef->playEffect("clienteffect/dot_diseased.cef","");
		}, terminalAcknowledgement);
	}, "DiseaseTickLambda");

	return damage;
}

uint32 DamageOverTime::doForceChokeTick(CreatureObject* victim, CreatureObject* attacker,
		CreatureObject* provenanceSource) {
	// we need to allow dots to tick while incapped, but not do damage
	if (victim->isIncapacitated() && victim->isFeigningDeath() == false)
		return 0;

	Reference<CreatureObject*> attackerRef = attacker;
	Reference<CreatureObject*> provenanceSourceRef = provenanceSource;
	Reference<CreatureObject*> victimRef = victim;
	auto attribute = this->attribute;
	auto strength = this->strength;
	auto dotType = this->type;
	auto sourceKind = delayedSourceKind;
	auto sourceControllerID = responsiblePlayerID;
	auto protectedSource = sourceWasProtectedKnight;
	const String strongholdOrigin = underworldGeneration;
	const PersonalJediTrials::RegisteredDamageOverTimeOrigin trialOrigin{
			trialOriginCaptured, trialOwnerID, trialGeneration, trialActorID};
#ifdef COMPILE_CORE3_TESTS
	const auto terminalAcknowledgement = makeTickAcknowledgement(testTickCompletionSignal);
#else
	const std::function<void()> terminalAcknowledgement;
#endif
	/*if (attacker->isPlayerCreature())
		strength = strength * 2.0;*/

	executeTickTask([victimRef, attackerRef, provenanceSourceRef,
			attribute, dotType, strength, sourceKind, sourceControllerID, protectedSource,
			trialOrigin, strongholdOrigin, terminalAcknowledgement] () {
		runAuthorizedDelayedMutation(victimRef, attackerRef,
				static_cast<KnightPvpPolicy::DelayedSourceKind>(sourceKind),
				sourceControllerID, protectedSource, [=] {
			VluStronghold::DamageLease strongholdDamage(victimRef,provenanceSourceRef,strongholdOrigin);
			if(!strongholdDamage.allowed())return;
			PersonalJediTrials::ScopedRegisteredDamageOverTime trialDamage(
				victimRef, provenanceSourceRef, trialOrigin);
		if (!trialDamage.mayApply())
			return;

		uint32 chokeDam = strength;

		float jediBuffDamage = 0;
		float rawDamage = chokeDam;

		// Force Shield
		int forceShield = victimRef->getSkillMod("force_shield");
		if (forceShield > 0) {
			jediBuffDamage = rawDamage - (chokeDam *= VluPercentageSafety::remainingFraction(forceShield));
			victimRef->notifyObservers(ObserverEventType::FORCESHIELD, attackerRef, jediBuffDamage);
			CombatManager::instance()->sendMitigationCombatSpam(victimRef, nullptr, (int)jediBuffDamage, CombatManager::FORCESHIELD);
		}

		//PSG with lightsaber resistance only
		ManagedReference<ArmorObject*> psg = CombatManager::instance()->getPSGArmor(victimRef);
		if (psg != nullptr && !psg->isVulnerable(SharedWeaponObjectTemplate::LIGHTSABER)) {
			float armorReduction =  CombatManager::instance()->getArmorObjectReduction(psg, SharedWeaponObjectTemplate::LIGHTSABER);

		if (armorReduction > 0)
			chokeDam *= VluPercentageSafety::remainingFraction(armorReduction);

		}

		CombatManager::instance()->broadcastCombatSpam(attackerRef, victimRef, nullptr, chokeDam, "cbt_spam", "forcechoke_hit", 1);
		victimRef->inflictDamage(attackerRef, attribute, chokeDam, true, getDotXpType(attackerRef, dotType), true, false);

		if (victimRef->hasAttackDelay())
			victimRef->removeAttackDelay();

		victimRef->playEffect("clienteffect/pl_force_choke.cef", "");
		victimRef->sendSystemMessage("@combat_effects:choke_single");
		victimRef->showFlyText("combat_effects", "choke", 0xFF, 0, 0);
		}, terminalAcknowledgement);
	}, "ForceChokeTickLambda");

	return strength;

}

float DamageOverTime::reduceTick(float reduction) {
	//System::out << "reducing tick with reduction " << reduction << endl;
	if (reduction < 0.f) // this ensures we can't increase a dot strength
		return reduction;

	if (reduction >= strength) {
		expireTick();
		return reduction - strength;
	} else {
		//System::out << "strength before dotRed " << strength << endl;
		strength -= reduction;
		//System::out << "strength after dotRed " << strength << endl;
	}

	return 0.f;
}

void DamageOverTime::multiplyDuration(float multiplier) {
	Time newTime;
	// Expired DOTs and over-100% reductions must not wrap into huge lifetimes.
	const uint64 now = newTime.getMiliTime();
	const uint64 expiry = expires.getMiliTime();
	uint64 timeToAdd = expiry > now && multiplier > 0.f ? (expiry - now) * multiplier : 0;
	newTime.addMiliTime(timeToAdd);
	expires = newTime;

}
