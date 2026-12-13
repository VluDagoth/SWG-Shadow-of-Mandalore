#include "ForceWeakenDebuffDurationEvent.h"
#include "server/zone/objects/creature/buffs/ForceWeakenDebuff.h"
#include "templates/params/creature/CreatureAttribute.h"

void ForceWeakenDebuffImplementation::initializeTransientMembers() {
	BuffImplementation::initializeTransientMembers();
}

void ForceWeakenDebuffImplementation::activate(bool applyModifiers) {
	if (creature.get() != nullptr) {
		Locker locker(creature.get());
		Locker lockerX(_this.getReferenceUnsafeStaticCast(),creature.get());

		if (creature.get()->isIncapacitated() || creature.get()->isDead()) {
			return;
		}

		if (percentageMode) {
			if (counter != 0) {
				Reference<ForceWeakenDebuffDurationEvent*> weakenCheck = creature.get()->getPendingTask("forceWeakenTick").castTo<ForceWeakenDebuffDurationEvent*>();
				if (weakenCheck == nullptr) {
					fwBuffEvent = new ForceWeakenDebuffDurationEvent(creature.get(), _this.getReferenceUnsafeStaticCast(), true);
					creature.get()->addPendingTask("forceWeakenTick", fwBuffEvent, (int64)getBuffDuration() * 1000);
				}
				return;
			}

			BuffImplementation::activate(false);
			for (int attribute = 0; attribute < 9; ++attribute) {
				int oldMax = creature.get()->getMaxHAM(attribute);
				int wounds = creature.get()->getWounds(attribute);
				int oldEffectiveMax = Math::max(1, oldMax - wounds);
				int reduction = Math::min(Math::max(0, oldMax - wounds - 1),
					Math::max(0, (int)(oldMax * percentageAmount / 100.f + 0.5f)));
				if (reduction <= 0)
					continue;

				int oldCurrent = creature.get()->getHAM(attribute);
				creature.get()->addMaxHAM(attribute, -reduction, true);
				hamDebuffAmount.put(attribute, -reduction);

				if (attribute % 3 == 0 && oldMax > 0) {
					int newEffectiveMax = Math::max(1, oldEffectiveMax - reduction);
					int newCurrent = Math::max(1, (int)(oldCurrent * (newEffectiveMax / (float)oldEffectiveMax) + 0.5f));
					creature.get()->setHAM(attribute, Math::min(newCurrent, newEffectiveMax), true);
				}
			}

			counter = 1;
			fwBuffEvent = new ForceWeakenDebuffDurationEvent(creature.get(), _this.getReferenceUnsafeStaticCast(), true);
			creature.get()->addPendingTask("forceWeakenTick", fwBuffEvent, time);
			return;
		}

		if (counter == 0) {
			BuffImplementation::activate(false);

			doHealthActionMindTick(true);

			counter++;

			Reference<ForceWeakenDebuffDurationEvent*> weakenCheck = creature.get()->getPendingTask("forceWeakenTick").castTo<ForceWeakenDebuffDurationEvent*>();

			if (weakenCheck == nullptr) {
				fwBuffEvent = new ForceWeakenDebuffDurationEvent(creature.get(), _this.getReferenceUnsafeStaticCast());
				creature.get()->addPendingTask("forceWeakenTick", fwBuffEvent, FORCE_WEAKEN_TICK_SECONDS * 1000);
			}
		} else if (counter < FORCE_WEAKEN_TICK_COUNT) { //Ramp up weaken effect
			doHealthActionMindTick(true);

			counter++;

			Reference<ForceWeakenDebuffDurationEvent*> weakenCheck = creature.get()->getPendingTask("forceWeakenTick").castTo<ForceWeakenDebuffDurationEvent*>();

			if (weakenCheck != nullptr) {
				weakenCheck->reschedule(FORCE_WEAKEN_TICK_SECONDS * 1000);
			}
		} else if (counter == FORCE_WEAKEN_TICK_COUNT) {
			counter++;

			Reference<ForceWeakenDebuffDurationEvent*> weakenCheck = creature.get()->getPendingTask("forceWeakenTick").castTo<ForceWeakenDebuffDurationEvent*>();

			if (weakenCheck != nullptr) {
				//Schedule for start of ramp down period, considering time already taken
				weakenCheck->reschedule(time - (FORCE_WEAKEN_RAMP_SECONDS * 1000) - (FORCE_WEAKEN_TICK_COUNT * FORCE_WEAKEN_TICK_SECONDS * 1000));
			}
		} else if (counter <= FORCE_WEAKEN_TICK_COUNT*2) { //Ramp down weaken effect
			doHealthActionMindTick(false);

			counter++;

			Reference<ForceWeakenDebuffDurationEvent*> weakenCheck = creature.get()->getPendingTask("forceWeakenTick").castTo<ForceWeakenDebuffDurationEvent*>();

			if (weakenCheck != nullptr) {
				weakenCheck->reschedule(FORCE_WEAKEN_TICK_SECONDS * 1000);
			}
		}
	}
}

void ForceWeakenDebuffImplementation::deactivate(bool removeModifiers) {
	BuffImplementation::deactivate(false);
}

void ForceWeakenDebuffImplementation::doHealthActionMindTick(bool weaken) {
	Locker locker(creature.get());
	Locker lockerX(_this.getReferenceUnsafeStaticCast(),creature.get());

	if (!creature.get()->isIncapacitated() && !creature.get()->isDead()) {
		int tickDebuffAmount = 0;

		//Determine random weakening (or restoring) amount for this tick based on range
		if (creature.get()->isKnockedDown() || creature.get()->isProne()) {
			tickDebuffAmount = ((fwKdMaxAmount - FORCE_WEAKEN_RAND_SCALE) + System::random(FORCE_WEAKEN_RAND_SCALE)) / FORCE_WEAKEN_TICK_COUNT;
		} else {
			tickDebuffAmount = ((fwStdMaxAmount - FORCE_WEAKEN_RAND_SCALE) + System::random(FORCE_WEAKEN_RAND_SCALE)) / FORCE_WEAKEN_TICK_COUNT;
		}

		for (int i = 0; i < hamDebuffAmount.size(); ++i) {
			VectorMapEntry<int, int> currentAttribute = hamDebuffAmount.elementAt(i);

			if (weaken) { //Weakening
				int currentMaxValue = creature.get()->getMaxHAM(currentAttribute.getKey());
				int currentWounds = creature.get()->getWounds(currentAttribute.getKey());

				//Prevent weakening below 1
				if (currentMaxValue - currentWounds - tickDebuffAmount < 1) {
					creature.get()->addMaxHAM(currentAttribute.getKey(), -(currentMaxValue - currentWounds - 1) ,true);

					hamDebuffAmount.put(currentAttribute.getKey(), currentAttribute.getValue() - (currentMaxValue - currentWounds - 1));
				} else {
					creature.get()->addMaxHAM(currentAttribute.getKey(), -tickDebuffAmount ,true);

					hamDebuffAmount.put(currentAttribute.getKey(), currentAttribute.getValue() - tickDebuffAmount);
				}
			} else if (hamDebuffAmount.elementAt(i).getValue() < 0) { //Restoring
				if (-currentAttribute.getValue() < tickDebuffAmount) {
					tickDebuffAmount = -currentAttribute.getValue();
				}

				creature.get()->addMaxHAM(currentAttribute.getKey(), tickDebuffAmount ,true);

				hamDebuffAmount.put(currentAttribute.getKey(), currentAttribute.getValue() + tickDebuffAmount);
			}
		}
	}
}

void ForceWeakenDebuffImplementation::clearBuffEvent() {
	Locker locker(creature.get());
	Locker lockerX(_this.getReferenceUnsafeStaticCast(),creature.get());

	if (fwBuffEvent != nullptr) {
		creature.get()->removePendingTask("forceWeakenTick");

		if (fwBuffEvent->isScheduled())
			fwBuffEvent->cancel();
	}

	for (int i = 0; i < hamDebuffAmount.size(); ++i) {
		int attribute = hamDebuffAmount.elementAt(i).getKey();
		int applied = hamDebuffAmount.elementAt(i).getValue();
		float currentRatio = 1.f;
		if (percentageMode && attribute % 3 == 0 && creature.get()->getMaxHAM(attribute) > 0) {
			int effectiveMax = Math::max(1, creature.get()->getMaxHAM(attribute) - creature.get()->getWounds(attribute));
			currentRatio = Math::max(0.f, Math::min(1.f, creature.get()->getHAM(attribute) / (float)effectiveMax));
		}

		creature.get()->addMaxHAM(attribute, -applied, true);
		if (percentageMode && attribute % 3 == 0) {
			int restoredEffectiveMax = Math::max(1, creature.get()->getMaxHAM(attribute) - creature.get()->getWounds(attribute));
			int restoredCurrent = creature.get()->getHAM(attribute) <= 0 ? 0 :
				Math::max(1, (int)(restoredEffectiveMax * currentRatio + 0.5f));
			creature.get()->setHAM(attribute, Math::min(restoredCurrent, restoredEffectiveMax), true);
		}

		hamDebuffAmount.put(attribute, 0);
	}

	BuffImplementation::clearBuffEvent();
}
