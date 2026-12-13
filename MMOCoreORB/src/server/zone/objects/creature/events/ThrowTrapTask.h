/*
 * ThrowTrapTask.h
 *
 *  Created on: Nov 20, 2010
 *      Author: da
 */

#ifndef THROWTRAPTASK_H_
#define THROWTRAPTASK_H_

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/managers/combat/CombatManager.h"
#include "server/zone/managers/collision/CollisionManager.h"

namespace server {
namespace zone {
namespace objects {
namespace creature {
namespace events {

class ThrowTrapTask : public Task {
	ManagedReference<CreatureObject* > player;
	ManagedReference<CreatureObject* > target;
	ManagedReference<Buff*> buff;
	StringIdChatParameter message;
	int damage;
	short pool;
	bool hit;
	float maxRange;
public:
	ThrowTrapTask(CreatureObject* p, CreatureObject* t,
			Buff* b, const StringIdChatParameter& m, short po, int d, bool h, float range) : Task(2300) {
		player = p;
		target = t;
		buff = b;
		message = m;
		damage = d;
		pool = po;
		hit = h;
		maxRange = range;
	}

	virtual ~ThrowTrapTask() {
	}

	void run() {
		if (player == nullptr || target == nullptr)
			return;

		Locker locker2(player);

		player->removePendingTask("throwtrap");

		Locker locker(target, player);
		// Throw and impact are separated in time. Never damage someone who has
		// become protected, changed planet, died, or moved beyond the throw.
		if (player->getZone() == nullptr || player->getZone() != target->getZone() ||
			player->isDead() || player->isIncapacitated() || target->isDead() ||
			target->isIncapacitated() || target->isPet() || !target->isAttackableBy(player) ||
			!player->isInRange(target, maxRange) || !CollisionManager::checkLineOfSight(player, target)) return;

		if(!CombatManager::instance()->startCombat(player, target))
			return;

		player->sendSystemMessage(message);

		if(hit) {

			// All trap control effects share a victim cooldown in PvP. Damage still
			// lands during immunity; cycling trap types cannot permanently lock a player.
			if(buff != nullptr && (!target->isPlayerCreature() ||
				target->checkCooldownRecovery("vluRangerTrapControl"))) {
				Locker buffLocker(buff);
				if (target->isPlayerCreature()) target->updateCooldownTimer("vluRangerTrapControl", 20000);

				target->addBuff(buff);
			}

			target->inflictDamage(player, pool, damage, true);

			//Not sure on exact xp value, estimate now and update later
			int xp = target->getLevel() * 15;
			ManagedReference<PlayerManager*> playerManager = player->getZoneServer()->getPlayerManager();
			if(playerManager != nullptr && !target->isPlayerCreature())
				playerManager->awardExperience(player, "trapping", xp, true);
		}

	}
};

}
}
}
}
}

using namespace server::zone::objects::creature::events;

#endif /* THROWTRAPTASK_H_ */
