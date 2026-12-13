#include "JediTechniqueCommand.h"
#include "VluPikemanCombat.h"
#include "server/zone/InRangeObjectsVector.h"
#include "server/zone/managers/collision/CollisionManager.h"

namespace {
bool legalHeal(CreatureObject* jedi, CreatureObject* patient, int radius) {
	return jedi->getZone() && patient && patient->isPlayerCreature() &&
		patient->getZone() == jedi->getZone() && !patient->isDead() && !patient->isIncapacitated() &&
		(jedi == patient || (patient->isHealableBy(jedi) && jedi->isInRange(patient, radius) &&
			CollisionManager::checkLineOfSight(jedi, patient)));
}

void heal(CreatureObject* jedi, CreatureObject* patient, int attr, int percent) {
	const int maximum = patient->getMaxHAM(attr) - patient->getWounds(attr);
	const int amount = std::min(maximum - patient->getHAM(attr), int(int64(maximum) * percent / 100));
	if (amount > 0) patient->healDamage(jedi, attr, amount, true);
}

void areaHeal(CreatureObject* jedi, const String& ability) {
	Vector<ManagedReference<CreatureObject*>> patients;
	patients.add(jedi);
	{
		auto zone = jedi->getZone();
		ReadLocker read(zone);
		InRangeObjectsVector nearby;
		zone->getInRangeObjects(jedi->getWorldPositionX(), jedi->getWorldPositionY(), 20, &nearby, false, false);
		for (int i = 0; i < nearby.size(); ++i) {
			auto object = static_cast<SceneObject*>(nearby.getUnsafe(i));
			if (object != jedi && object->isPlayerCreature()) patients.add(object->asCreatureObject());
		}
	}
	for (int i = 0; i < patients.size(); ++i) {
		auto patient = patients.get(i);
		Locker lock(patient, jedi);
		if (!legalHeal(jedi, patient, 20)) continue;
		if (patient != jedi && !(jedi->getGroupID() && jedi->getGroupID() == patient->getGroupID()) &&
				!(jedi->getFaction() && jedi->getFaction() == patient->getFaction())) continue;
		if (ability == "areahealhealth" || ability == "areahealall") heal(jedi, patient, CreatureAttribute::HEALTH, 25);
		if (ability == "areahealaction" || ability == "areahealall") heal(jedi, patient, CreatureAttribute::ACTION, 25);
		if (ability == "areahealmind" || ability == "areahealall") heal(jedi, patient, CreatureAttribute::MIND, 25);
	}
}

void renewal(CreatureObject* jedi, CreatureObject* patient) {
	const int strength = JediDiscipline::alignment(jedi) == JediDiscipline::Side::Light ? 15 : 12;
	for (int attr : {CreatureAttribute::HEALTH, CreatureAttribute::ACTION, CreatureAttribute::MIND})
		heal(jedi, patient, attr, strength);
}
}

int JediTechniqueCommand::doQueueCommand(CreatureObject* jedi, const uint64& target, const UnicodeString&) const {
	auto ghost = jedi->getPlayerObject();
	if (!ghost || !ghost->hasAbility(getCharacterAbility()) || !jedi->getZone() ||
			jedi->isDead() || jedi->isIncapacitated() || jedi->isRidingMount() ||
			!checkStateMask(jedi) || !checkInvalidLocomotions(jedi)) return INVALIDSTATE;
	const int admission = doCommonJediSelfChecks(jedi);
	if (admission != SUCCESS) return admission;
	const bool form = name.beginsWith("form");
	const bool area = name.beginsWith("areaheal");
	const String cooldown = form ? String("jediSaberForm") : area ? String("jediAreaHeal") : name;
	if (!jedi->checkCooldownRecovery(cooldown)) {
		jedi->sendSystemMessage("That Jedi technique is still recovering.");
		return GENERALERROR;
	}
	int seconds = duration, recovery = 0;
	auto saber = jedi->getWeapon();
	if ((form || name == "ataruleap" || name == "bladeintercept") && (!saber || !saber->isJediWeapon()))
		return INVALIDWEAPON;
	if (form) {
		if (jedi->hasBuff(name.hashCode())) return GENERALERROR;
		for (const char* old : {"formsoresu","formdjemso","formataru"}) jedi->removeBuff(String(old).hashCode());
		seconds = 3600;
		recovery = 15;
	} else if (name.beginsWith("forcestealth")) {
		if (!JediDiscipline::tier(jedi,JediDiscipline::Side::Dark) || !jedi->checkCooldownRecovery("jediDisguise"))
			return GENERALERROR;
		const char* aliases[] = {"Teren Voss (Dockworker)","Ari Denal (Surveyor)","Eris Venn (Trader)","Ren Taro (Courier)"};
		const int mode = name == "forcestealth1" ? 1 : name == "forcestealth2" ? 2 : 3;
		jedi->setLuaStringData("jediDisguiseMode",String::valueOf(mode));
		if (mode==3) jedi->setLuaStringData("jediDisguiseAlias",aliases[System::random(3)]);
		jedi->updateCooldownTimer("jediDisguiseActive",30000);
		jedi->updateCooldownTimer("jediDisguise",120000);
		doForceCost(jedi);
		jedi->broadcastPvpStatusBitmask();
		ManagedReference<CreatureObject*> caster=jedi;
		Core::getTaskManager()->scheduleTask([caster] {
			Locker lock(caster);
			if (!caster->checkCooldownRecovery("jediDisguiseActive")) return;
			caster->broadcastPvpStatusBitmask();
			caster->setLuaStringData("jediDisguiseMode","");
			caster->setLuaStringData("jediDisguiseAlias","");
		},"JediDisguiseExpiry",30001);
		return SUCCESS;
	} else if (name == "forcefocus") {
		if (!JediDiscipline::tier(jedi, JediDiscipline::Side::Light)) return GENERALERROR;
		seconds = 30;
		recovery = 90;
	} else if (name == "forcerage") {
		const int rank = JediDiscipline::tier(jedi, JediDiscipline::Side::Dark);
		if (!rank) return GENERALERROR;
		seconds = 30 + 30 * rank;
		recovery = 240;
	} else if (name == "forcesurge") {
		for (const auto state : {CreatureState::IMMOBILIZED, CreatureState::FROZEN}) {
			jedi->removeBuff(Long::hashCode(state));
			jedi->clearState(state);
		}
		seconds = 8;
		recovery = 45;
	} else if (name == "ataruleap") {
		if (!jedi->hasBuff(STRING_HASHCODE("formataru"))) return INVALIDSTATE;
		const auto angle = jedi->getDirectionAngle();
		if (!VluPikemanCombat::move(jedi, jedi->getPositionX()+4*std::sin(angle), jedi->getPositionY()+4*std::cos(angle))) return INVALIDSTATE;
		seconds = 4;
		recovery = 12;
	} else if (area) {
		doForceCost(jedi);
		jedi->updateCooldownTimer(cooldown, 10000);
		areaHeal(jedi, name);
		return SUCCESS;
	} else if (name == "forcerenewal" || name == "bladeintercept" || name == "forcediagnosis" || name == "forcetreatment") {
		auto selected = server->getZoneServer()->getObject(target);
		ManagedReference<CreatureObject*> patient = target == 0 ? jedi : selected ? selected->asCreatureObject() : nullptr;
		if (!patient) return INVALIDTARGET;
		Locker lock(patient,jedi);
		bool guard = name == "bladeintercept";
		if (!legalHeal(jedi, patient, guard ? 8 : 16) || !jedi->checkCooldownRecovery(cooldown) ||
				doJediForceCostCheck(jedi) != SUCCESS) return INVALIDTARGET;
		if (name == "forcediagnosis" || name == "forcetreatment") {
			const char* labels[] = {"bleeding","poison","disease","fire"};
			const uint64 states[] = {CreatureState::BLEEDING,CreatureState::POISONED,CreatureState::DISEASED,CreatureState::ONFIRE};
			String conditions;
			for (int i=0; i<4; ++i) {
				if (!patient->hasState(states[i])) continue;
				if (!conditions.isEmpty()) conditions += ", ";
				conditions += labels[i];
				if (name=="forcetreatment") {
					patient->healDot(states[i],1000000,false);
					break;
				}
			}
			if (name=="forcediagnosis") {
				jedi->sendSystemMessage(patient->getDisplayedName() + String(" — ") +
					(conditions.isEmpty() ? String("no active afflictions") : conditions));
			} else if (conditions.isEmpty()) return GENERALERROR;
			doForceCost(jedi);
			jedi->updateCooldownTimer(cooldown,name=="forcediagnosis" ? 1000 : 12000);
			return SUCCESS;
		}
		if (guard && (patient == jedi || !jedi->getGroupID() || jedi->getGroupID() != patient->getGroupID())) return INVALIDTARGET;
		doForceCost(jedi);
		jedi->updateCooldownTimer(cooldown, guard ? 35000 : 45000);
		if (guard) {
			patient->setLuaStringData("jediBladeGuardian", String::valueOf(jedi->getObjectID()));
			patient->updateCooldownTimer("jediBladeIntercept", 6000);
		} else {
			if (patient->isBleeding()) patient->healDot(CreatureState::BLEEDING,1000000,false);
			else if (patient->isPoisoned()) patient->healDot(CreatureState::POISONED,1000000,false);
			renewal(jedi,patient);
			ManagedReference<CreatureObject*> caster = jedi;
			for (int pulse = 1; pulse <= 4; ++pulse)
				Core::getTaskManager()->scheduleTask([caster,patient] {
					Locker casterLock(caster);
					Locker patientLock(patient,caster);
					if (!caster->isDead() && !caster->isIncapacitated() && caster->getPlayerObject() &&
							caster->getPlayerObject()->isOnline() && caster->getPlayerObject()->hasAbility("forceRenewal") &&
							legalHeal(caster,patient,16)) renewal(caster,patient);
				}, "JediForceRenewal", pulse*2000);
		}
		return SUCCESS;
	} else return GENERALERROR;

	ManagedReference<Buff*> buff = new Buff(jedi, name.hashCode(), seconds, BuffType::JEDI);
	Locker lock(buff);
	if (name == "forcefocus") {
		const int rank = JediDiscipline::tier(jedi,JediDiscipline::Side::Light);
		buff->setSkillModifier("saber_block", 5*rank);
		for (const char* defense : {"melee_defense","ranged_defense"}) buff->setSkillModifier(defense,10*rank);
		for (const char* defense : {"stun_defense","dizzy_defense","blind_defense","intimidate_defense","knockdown_defense","posture_change_down_defense","posture_change_up_defense"})
			buff->setSkillModifier(defense,15*rank);
		buff->setSkillModifier("private_jedi_focus_penalty",5+15*rank);
	} else if (name == "forcerage") {
		const int rank = JediDiscipline::tier(jedi,JediDiscipline::Side::Dark);
		for (const char* category : {"onehandlightsaber","twohandlightsaber","polearmlightsaber"}) {
			if (rank == 1 && String(category) == "polearmlightsaber") continue;
			buff->setSkillModifier(String(category)+"_accuracy",50*rank);
			buff->setSkillModifier(String(category)+"_speed", std::min(100,35*rank));
		}
		buff->setSkillModifier("private_jedi_rage",rank);
		buff->setSpeedMultiplierMod(1.f + 0.1f*rank);
		buff->setAccelerationMultiplierMod(1.f + 0.1f*rank);
	} else if (name == "forcesurge") {
		buff->setSpeedMultiplierMod(1.4f);
		buff->setAccelerationMultiplierMod(1.4f);
		jedi->updateCooldownTimer("jediSurgeDiscount",8000);
	} else if (name == "formataru") {
		buff->setSkillModifier("melee_defense",-15);
		buff->setSkillModifier("ranged_defense",-15);
	}
	jedi->addBuff(buff);
	doForceCost(jedi);
	jedi->updateCooldownTimer(cooldown,recovery*1000);
	return SUCCESS;
}
