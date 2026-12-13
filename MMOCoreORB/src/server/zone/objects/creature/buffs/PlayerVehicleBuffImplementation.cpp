#include "engine/engine.h"

#include "server/zone/objects/creature/buffs/PlayerVehicleBuff.h"

#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/VluMountMovement.h"

#include "server/zone/managers/creature/PetManager.h"
#include "server/zone/ZoneServer.h"



void PlayerVehicleBuffImplementation::applyAllModifiers() {

	if (!modsApplied) {
		applyAttributeModifiers();
		applySkillModifiers();
		applyStates();
		modsApplied = true;

		updateRiderSpeeds();
	}
}

void PlayerVehicleBuffImplementation::removeAllModifiers() {

	if (modsApplied) {
		removeAttributeModifiers();
		removeSkillModifiers();
		removeStates();
		modsApplied = false;

		updateRiderSpeeds();
	}
}

void PlayerVehicleBuffImplementation::activate(bool applyModifiers) {
		BuffImplementation::activate(applyModifiers);
		//Send start message to mount rider
		if (!startMessage.isEmpty()) {

			ManagedReference<CreatureObject*> rider = creature.get()->getSlottedObject("rider").castTo<CreatureObject*>();

			if(rider != nullptr) {
				rider->sendSystemMessage(startMessage);
			}
		}

}

void PlayerVehicleBuffImplementation::deactivate(bool removeModifiers) {
		BuffImplementation::deactivate(removeModifiers);
		//Send end message to mount rider
		if (!endMessage.isEmpty()) {

			ManagedReference<CreatureObject*> rider = creature.get()->getSlottedObject("rider").castTo<CreatureObject*>();

			if(rider != nullptr) {
				rider->sendSystemMessage(endMessage);
			}
		}

}

void PlayerVehicleBuffImplementation::updateRiderSpeeds() {

	ManagedReference<CreatureObject*> vehicle = creature.get();
	ManagedReference<CreatureObject*> rider = vehicle->getSlottedObject("rider").castTo<CreatureObject*>();

	if (rider == nullptr) // Our rider is gone
		return;

	Core::getTaskManager()->executeTask([=] () {
		Locker riderLock(rider);
		Locker crossLock(vehicle, rider);

		if (!rider->isRidingMount() || rider->getParent().get() != vehicle.get()) // Ignore delayed updates from a former mount.
			return;

		// Speed hack buffer
		SpeedMultiplierModChanges* changeBuffer = rider->getSpeedMultiplierModChanges();
		const int bufferSize = changeBuffer->size();

		// Drop old change off the buffer
		if (bufferSize > 5) {
			changeBuffer->remove(0);
		}

		// get vehicle speed
		float newSpeed = VluMountMovement::speed(vehicle->getServerObjectCRC(), vehicle->getSpeedMultiplierMod(), vehicle->getLuaStringData("vlu_recruiter_walker_mode").toCharArray());

		// Add a fake "skillmod" change
		changeBuffer->add(SpeedModChange(rider->getRunSpeed() > 0 ? newSpeed / rider->getRunSpeed() : 1.0f));

		// Commit changebuffer ?
		rider->updateToDatabase();

		// Update riders speed to match mount speed
		rider->setRunSpeed(newSpeed);
	}, "UpdateRiderSpeedsLambda");
}
