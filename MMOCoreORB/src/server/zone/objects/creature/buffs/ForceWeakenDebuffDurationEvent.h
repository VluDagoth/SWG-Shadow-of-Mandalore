/*
				Copyright <SWGEmu>
		See file COPYING for copying conditions.*/

#ifndef FORCEWEAKENDEBUFFDURATIONEVENT_H_
#define FORCEWEAKENDEBUFFDURATIONEVENT_H_

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/buffs/Buff.h"

namespace server {
 namespace zone {
  namespace objects {
   namespace creature {
    namespace buffs {

		class ForceWeakenDebuffDurationEvent : public Task {
			ManagedWeakReference<CreatureObject*> creatureObject;
			ManagedWeakReference<Buff*> buffObject;
			bool removeOnRun;

		public:
			ForceWeakenDebuffDurationEvent(CreatureObject* creature, Buff* buff, bool removeAtExpiration = false) : Task((int64) buff->getBuffDuration() * 1000) {
				creatureObject = creature;
				buffObject = buff;
				removeOnRun = removeAtExpiration;
			}

			void run() {
				ManagedReference<CreatureObject*> creature = creatureObject.get();
				ManagedReference<Buff*> buff = buffObject.get();

				if (creature == nullptr || buff == nullptr)
					return;

				Locker locker(creature);
				Locker clocker(buff, creature);

				if (removeOnRun)
					creature->removeBuff(buff);
				else
					buff->activate(false);
			}

			void setBuffObject(Buff* buff) {
				buffObject = buff;
			}
		};
    }
   }
  }
 }
}

using namespace server::zone::objects::creature::buffs;

#endif /* FORCEWEAKENDEBUFFDURATIONEVENT_H_ */
