#include "server/zone/Zone.h"
#include "JediDiscipline.h"
#include "ForcePowersQueueCommand.h"
#include "server/zone/InRangeObjectsVector.h"

namespace {
class LightningArc final : public ForcePowersQueueCommand {
public:
	explicit LightningArc(ZoneProcessServer* server) : ForcePowersQueueCommand("jedilightningarc", server) {
		range = 32;
		minDamage = 800;
		maxDamage = 1200;
		damageMultiplier = 1;
		forceAttack = true;
		poolsToDamage = CombatManager::HEALTH;
		damageType = SharedWeaponObjectTemplate::ELECTRICITY;
		combatSpam = "forcelightning";
		animation = "force_lightning_1";
		accuracySkillMod = "forcelightning_accuracy";
		visMod = 0;
	}
	int doQueueCommand(CreatureObject*,const uint64&,const UnicodeString&) const override {return GENERALERROR;}
};
}

void JediDiscipline::onForceHit(CreatureObject* attacker, CreatureObject* target, uint32 command) {
	if (command != STRING_HASHCODE("forcethrow1") && command != STRING_HASHCODE("forcethrow2") &&
			command != STRING_HASHCODE("forcelightningsingle1") && command != STRING_HASHCODE("forcelightningsingle2")) return;
	if (!trained(attacker,"journeyman_force_manipulation_04")) return;
	const String exposure = "jediExposure:" + String::valueOf(target->getObjectID());
	if (command == STRING_HASHCODE("forcethrow1") || command == STRING_HASHCODE("forcethrow2")) {
		attacker->updateCooldownTimer(exposure,6000);
		return;
	}
	if (attacker->checkCooldownRecovery(exposure)) return;
	attacker->updateCooldownTimer(exposure,0);
	ManagedReference<CreatureObject*> source = attacker, primary = target;
	Core::getTaskManager()->executeTask([source,primary] {
		Locker guard(source);
		auto zone = source->getZone();
		if (!zone || primary->getZone()!=zone || !source->getPlayerObject() || !source->getPlayerObject()->isOnline() ||
				source->isDead() || source->isIncapacitated() || !trained(source,"journeyman_force_manipulation_04")) return;
		Vector<ManagedReference<CreatureObject*>> nearby;
		{
			ReadLocker read(zone);
			InRangeObjectsVector entries;
			zone->getInRangeObjects(primary->getWorldPositionX(),primary->getWorldPositionY(),8,&entries,false,false);
			for (int i=0;i<entries.size();++i) {
				auto object=static_cast<SceneObject*>(entries.getUnsafe(i));
				if (object!=primary && object!=source && object->isCreatureObject()) nearby.add(object->asCreatureObject());
			}
		}
		for (int i=0;i<nearby.size();++i) {
			auto other=nearby.get(i);
			Locker lock(other,source);
			if (other->getZone()!=zone || other->isDead() || other->isIncapacitated() || !source->hasDefender(other) ||
					!other->isAttackableBy(source) || !other->isInRange(primary,8) || !source->isInRange(other,32) ||
					!CollisionManager::checkLineOfSight(primary,other) || !CollisionManager::checkLineOfSight(source,other)) continue;
			LightningArc arc(source->getZoneProcessServer());
			arc.doCombatAction(source,other->getObjectID());
			break;
		}
	},"JediLightningArc");
}
