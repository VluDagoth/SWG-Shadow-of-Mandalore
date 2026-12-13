#include "JediStrikeCommand.h"
#include "server/zone/managers/objectcontroller/ObjectController.h"

namespace {
bool hostile(CreatureObject* jedi, CreatureObject* victim, float range) {
	return victim && victim != jedi && jedi->getZone() && jedi->getZone() == victim->getZone() &&
		!victim->isIncapacitated() && !victim->isDead() && victim->isAttackableBy(jedi) &&
		jedi->isInRange(victim,range) && CollisionManager::checkLineOfSight(jedi,victim);
}

class CrushPulse final : public ForcePowersQueueCommand {
public:
	CrushPulse(ZoneProcessServer* server, int pulse) : ForcePowersQueueCommand("forcecrush",server) {
		range = 24;
		minDamage = 1200 * pulse;
		maxDamage = 1800 * pulse;
		poolsToDamage = CombatManager::HEALTH;
		forceAttack = true;
		damageMultiplier = 1;
		accuracySkillMod = "forceknockdown_accuracy";
		damageType = SharedWeaponObjectTemplate::KINETIC;
		animation = "force_choke_1";
		combatSpam = "forcechoke";
	}
	int doQueueCommand(CreatureObject*,const uint64&,const UnicodeString&) const override { return GENERALERROR; }
};
}

int JediStrikeCommand::doQueueCommand(CreatureObject* jedi, const uint64& target, const UnicodeString&) const {
	auto ghost = jedi->getPlayerObject();
	if (!ghost || !ghost->hasAbility(getCharacterAbility()) || !checkStateMask(jedi) ||
			!checkInvalidLocomotions(jedi) || jedi->isRidingMount() || jedi->isDead() ||
			jedi->isIncapacitated() || isWearingArmor(jedi)) return INVALIDSTATE;
	auto selected = server->getZoneServer()->getObject(target);
	ManagedReference<CreatureObject*> victim = selected ? selected->asCreatureObject() : nullptr;
	if (!victim || victim == jedi) return INVALIDTARGET;
	Locker cross(victim,jedi);
	if (!hostile(jedi,victim,range)) return INVALIDTARGET;
	if (PersonalJediTrials::Manager::instance().blocksBladeCommand(jedi,this)) return GENERALERROR;
	if (name == "bladeriposte") {
		if (!jedi->getWeapon() || !jedi->getWeapon()->isJediWeapon()) return INVALIDWEAPON;
		if (jedi->checkCooldownRecovery("jediRiposteWindow") || !jedi->checkCooldownRecovery(name)) return GENERALERROR;
		int result = CombatQueueCommand::doCombatAction(jedi,target);
		if (result == SUCCESS) jedi->updateCooldownTimer(name,8000);
		return result;
	}

	if (name == "forcecrush") {
		const int cost = getEffectiveForceCost(jedi,victim);
		if (!jedi->checkCooldownRecovery(name) || ghost->getForcePower()<cost) return GENERALERROR;
		ghost->setForcePower(ghost->getForcePower()-cost);
		jedi->updateCooldownTimer(name,45000);
		jedi->updateCooldownTimer("jediCrushChannel",3500);
		ManagedReference<CreatureObject*> caster = jedi;
		const auto origin = caster->getWorldPosition();
		const auto cell = caster->getParentID();
		const auto movement = ghost->getClientLastMovementStamp();
		for (int tick = 1; tick <= 3; ++tick)
			Core::getTaskManager()->scheduleTask([this,caster,victim,origin,cell,movement,tick] {
				Locker actorLock(caster);
				Locker targetLock(victim,caster);
				if (caster->checkCooldownRecovery("jediCrushChannel")) return;
				auto player = caster->getPlayerObject();
				if (!player || !player->isOnline() || !player->hasAbility(getCharacterAbility()) ||
						player->getClientLastMovementStamp()!=movement || caster->getParentID()!=cell || caster->getWorldPosition().distanceTo(origin)>0.5f ||
						caster->isDead() || caster->isIncapacitated() || caster->isKnockedDown() || caster->isStunned() ||
						!hostile(caster,victim,24) || isWearingArmor(caster)) {
					caster->updateCooldownTimer("jediCrushChannel",0);
					return;
				}
				CrushPulse pulse(server,tick);
				const int health = victim->getHAM(CreatureAttribute::HEALTH);
				if (pulse.doCombatAction(caster,victim->getObjectID()) == SUCCESS &&
						victim->getHAM(CreatureAttribute::HEALTH) < health && !victim->isDead()) {
					if (isPlayerControlledCombatant(victim)) victim->setSnaredState(1);
					else victim->setRootedState(1);
				}
			},"JediForceCrush",tick*1000);
		return SUCCESS;
	}

	if (!jedi->checkCooldownRecovery("jediForceDrain")) return GENERALERROR;
	int before[3];
	for (int i=0;i<3;++i) before[i]=victim->getHAM(i*3);
	const int result = doCombatAction(jedi,target);
	if (result != SUCCESS) return result;
	jedi->updateCooldownTimer("jediForceDrain",12000);
	for (int i=0;i<3;++i) {
		const int amount = (before[i] - std::max(0,victim->getHAM(i*3))) / 2;
		if (amount>0) jedi->healDamage(jedi,i*3,amount,true);
	}
	return SUCCESS;
}
