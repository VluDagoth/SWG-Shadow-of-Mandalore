#include "gtest/gtest.h"
#include "server/zone/objects/intangible/CreaturePetControlPolicy.h"
#include "server/zone/objects/creature/ai/Creature.h"

TEST(CreaturePetControlPolicy, OnlyCreatureHandlerDevicesConsumeCapacity) {
	Reference<Creature*> pet = new Creature();
	Reference<PetControlDevice*> device = new PetControlDevice();
	EXPECT_FALSE(CreaturePetControlPolicy::countsForCreatureHandler(nullptr));
	EXPECT_FALSE(CreaturePetControlPolicy::countsForCreatureHandler(pet));
	pet->setControlDevice(device);
	for (int type : {PetManager::FACTIONPET, PetManager::DROIDPET, PetManager::CREATUREPET}) {
		device->setPetType(type);
		EXPECT_EQ(type == PetManager::CREATUREPET,
			CreaturePetControlPolicy::countsForCreatureHandler(pet));
	}
	pet->setControlDevice(nullptr);
}

TEST(CreaturePetControlPolicy, FactionCreatureLevelDoesNotConsumeCreatureBudget) {
	Reference<Creature*> faction = new Creature();
	Reference<Creature*> creature = new Creature();
	Reference<PetControlDevice*> factionDevice = new PetControlDevice();
	Reference<PetControlDevice*> creatureDevice = new PetControlDevice();
	factionDevice->setPetType(PetManager::FACTIONPET);
	creatureDevice->setPetType(PetManager::CREATUREPET);
	faction->setControlDevice(factionDevice);
	creature->setControlDevice(creatureDevice);
	int count = 0, level = 0;
	if (CreaturePetControlPolicy::countsForCreatureHandler(faction)) { ++count; level += 300; }
	if (CreaturePetControlPolicy::countsForCreatureHandler(creature)) { ++count; level += 65; }
	EXPECT_EQ(1, count);
	EXPECT_EQ(140, level + 75); // A new BE pet fits exactly; a faction pet adds zero.
	faction->setControlDevice(nullptr);
	creature->setControlDevice(nullptr);
}
