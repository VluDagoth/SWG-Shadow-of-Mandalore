#include "gtest/gtest.h"
#include "server/zone/objects/tangible/component/Component.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "server/zone/objects/tangible/powerup/PowerupObject.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/managers/loot/LootStatBounds.h"
#include <cstdlib>

namespace {
class RepairWeaponImplementation : public WeaponObjectImplementation {
public:
	using WeaponObjectImplementation::readObjectMember;
	Reference<SharedWeaponObjectTemplate*> testTemplate;
	void attach(DistributedObjectStub* stub) {
		_setStub(stub);
		testTemplate = new SharedWeaponObjectTemplate();
		testTemplate->addDerivedFile("object/weapon/melee/sword/base/shared_crafted_lightsaber_base.iff");
		weaponTemplate = testTemplate;
	}
	float rawMax() const { return maxDamage; }
	void withPowerup(PowerupObject* value) { powerupObject = value; }
};
class RepairWeapon : public WeaponObject {
public:
	RepairWeaponImplementation* implementation;
	RepairWeapon() : WeaponObject(DummyConstructorParameter::instance()) {
		implementation = new RepairWeaponImplementation();
		_setImplementation(implementation); implementation->attach(this);
	}
};
class RepairCrystalImplementation : public LightsaberCrystalComponentImplementation {
public:
	void attach(DistributedObjectStub* stub) {
		_setStub(stub); color = 31; damage = 225; sacHealth = -9;
		sacAction = -9; sacMind = -9; woundChance = 4;
		floatForceCost = -9.9f; attackSpeed = -0.6f;
	}
};
class RepairCrystal : public LightsaberCrystalComponent {
public:
	RepairCrystal() : LightsaberCrystalComponent(DummyConstructorParameter::instance()) {
		auto implementation = new RepairCrystalImplementation();
		_setImplementation(implementation); implementation->attach(this);
	}
};
void put(SceneObject* parent, SceneObject* child) {
	parent->getContainerObjects()->put(child->getObjectID(), child);
	child->setParent(parent, false);
}
Reference<Component*> motor(uint64 id = 9400001) {
	Reference<Component*> result = new Component();
	result->_setObjectID(id);
	result->setServerObjectCRC(String("object/tangible/component/weapon/vibro_unit_nightsister.iff").hashCode());
	result->setCustomObjectName("Meatlump Vibro Motor (Legendary)", false);
	result->addProperty("mindamage", 284271, 0, "damage");
	result->addProperty("maxdamage", 559523, 0, "damage");
	result->setUseCount(946, false);
	return result;
}
void originalCrystalRecord(LightsaberCrystalComponent* crystal) {
	crystal->setLuaStringData("vlu_crystal_bounds_v1", "1");
	crystal->setLuaStringData("vlu_crystal_was_destroyed", "0");
	crystal->setLuaStringData("vlu_crystal_old_damage", "-551652794");
	crystal->setLuaStringData("vlu_crystal_old_health", "5109943");
	crystal->setLuaStringData("vlu_crystal_old_action", "85918369");
	crystal->setLuaStringData("vlu_crystal_old_mind", "377881883");
	crystal->setLuaStringData("vlu_crystal_old_wounds", "4");
	crystal->setLuaStringData("vlu_crystal_old_force", "-10.18");
	crystal->setLuaStringData("vlu_crystal_old_speed", "-0.63");
}
}

class MeatlumpLootCapsTest : public ::testing::Test {
public:
	static void SetUpTestSuite() {
		// Opt-in isolated harness: no galaxy/TRE/SQL configuration is loaded.
		// Run only in a fresh temporary working directory with empty databases.
		if (std::getenv("VLU_LOOT_ISOLATED_TESTS") != nullptr)
			ObjectManager::setSingletonInstance(new ObjectManager(false));
	}
};

TEST_F(MeatlumpLootCapsTest, ExistingMotorCapPreservesStackAndSurvivesRename) {
	auto item = motor();
	item->enforceMeatlumpDamageCap();
	EXPECT_FLOAT_EQ(78000, item->getAttributeValue("maxdamage"));
	EXPECT_EQ(946, item->getUseCount());
	const float minimum = item->getAttributeValue("mindamage");
	item->setCustomObjectName("Renamed motor", false);
	EXPECT_TRUE(item->isMeatlumpMotor());
	item->enforceMeatlumpDamageCap();
	EXPECT_FLOAT_EQ(minimum, item->getAttributeValue("mindamage"));
	EXPECT_FALSE(item->getLuaStringData("vlu_meatlump_original_damage").isEmpty());
}

TEST_F(MeatlumpLootCapsTest, NewMotorLootRollSpansRequestedRangeAndRetainsRatio) {
	float minimum = 1500, maximum = 3000;
	VluLootStatBounds::applyMotorLootRoll(minimum, maximum, 0);
	EXPECT_FLOAT_EQ(55000, maximum);
	EXPECT_FLOAT_EQ(27500, minimum);
	VluLootStatBounds::applyMotorLootRoll(minimum, maximum, 11500);
	EXPECT_FLOAT_EQ(66500, maximum);
	EXPECT_FLOAT_EQ(33250, minimum);
	VluLootStatBounds::applyMotorLootRoll(minimum, maximum, 23000);
	EXPECT_FLOAT_EQ(78000, maximum);
	EXPECT_FLOAT_EQ(39000, minimum);
	for (int roll = 0; roll <= 23000; ++roll) {
		VluLootStatBounds::applyMotorLootRoll(minimum, maximum, roll);
		EXPECT_GE(maximum, 55000);
		EXPECT_LE(maximum, 78000);
		EXPECT_FLOAT_EQ(maximum * 0.5f, minimum);
	}
}

TEST_F(MeatlumpLootCapsTest, OtherNightsisterMotorIsUnchanged) {
	auto item = motor();
	item->setCustomObjectName("Nightsister Vibro Blade Unit (Legendary)", false);
	item->enforceMeatlumpDamageCap();
	EXPECT_FALSE(item->isMeatlumpMotor());
	EXPECT_FLOAT_EQ(559523, item->getAttributeValue("maxdamage"));
}

TEST_F(MeatlumpLootCapsTest, RetainedIngredientIdentifiesWeaponAndAllowsSlice) {
	Reference<RepairWeapon*> weapon = new RepairWeapon();
	weapon->initializeContainerObjectsMap();
	Reference<TangibleObject*> components = new TangibleObject(), satchel = new TangibleObject();
	components->_setObjectID(9400002); satchel->_setObjectID(9400003);
	components->initializeContainerObjectsMap(); satchel->initializeContainerObjectsMap();
	weapon->getSlottedObjects()->put("crafted_components", components.get());
	put(components, satchel);
	auto item = motor(); put(satchel, item);
	weapon->setMinDamage(363884); weapon->setMaxDamage(709932);
	weapon->setMaxCondition(1000); weapon->setConditionDamage(0, false);
	weapon->enforceMeatlumpDamageCap();
	EXPECT_FLOAT_EQ(78000, weapon->getMaxDamage());
	EXPECT_GT(weapon->getMinDamage(), 39000);
	EXPECT_LT(weapon->getMinDamage(), 41000);
	weapon->setSliced(true); weapon->setDamageSlice(0.35f);
	EXPECT_FLOAT_EQ(105300, weapon->getMaxDamage());
	Reference<PowerupObject*> powerup = new PowerupObject();
	powerup->addPowerupStat("maxDamage", "damage", "damage", 1.0f);
	weapon->implementation->withPowerup(powerup);
	EXPECT_FLOAT_EQ(106353, weapon->getMaxDamage());
	weapon->implementation->withPowerup(nullptr);
	ObjectOutputStream out; weapon->writeObject(&out);
	ObjectInputStream in; out.copy(&in, 0); in.reset();
	Reference<RepairWeapon*> restored = new RepairWeapon();
	restored->setMaxCondition(1000); restored->setConditionDamage(0, false);
	bool found = false;
	// Read generated named fields, not ZoneReference data requiring a galaxy.
	uint16 fields = in.readShort();
	for (int i = 0; i < fields; ++i) {
		uint32 name = in.readInt(), size = in.readInt();
		int start = in.getOffset();
		if (name == String("WeaponObject.meatlumpMotorWeapon").hashCode() ||
				name == String("WeaponObject.minDamage").hashCode() ||
				name == String("WeaponObject.maxDamage").hashCode()) {
			ASSERT_TRUE(restored->implementation->readObjectMember(&in, name));
			if (name == String("WeaponObject.meatlumpMotorWeapon").hashCode()) found = true;
		}
		in.setOffset(start + size);
	}
	ASSERT_TRUE(found);
	restored->setSliced(true); restored->setDamageSlice(0.35f);
	EXPECT_FLOAT_EQ(105300, restored->getMaxDamage());
}

TEST_F(MeatlumpLootCapsTest, MotorInsideAnotherCraftedComponentIsDetected) {
	Reference<WeaponObject*> weapon = new WeaponObject();
	Reference<TangibleObject*> outer = new TangibleObject(), inner = new TangibleObject();
	Reference<Component*> intermediate = new Component();
	outer->_setObjectID(9400200); inner->_setObjectID(9400201); intermediate->_setObjectID(9400202);
	outer->initializeContainerObjectsMap(); inner->initializeContainerObjectsMap();
	weapon->getSlottedObjects()->put("crafted_components", outer.get());
	put(outer, intermediate);
	intermediate->getSlottedObjects()->put("crafted_components", inner.get());
	auto item = motor(9400203); put(inner, item);
	weapon->setMinDamage(60000); weapon->setMaxDamage(100000);
	weapon->setMaxCondition(1000); weapon->setConditionDamage(0, false);
	weapon->enforceMeatlumpDamageCap();
	EXPECT_FLOAT_EQ(78000, weapon->getMaxDamage());
}

TEST_F(MeatlumpLootCapsTest, UnrelatedHighDamageWeaponIsNotCapped) {
	Reference<WeaponObject*> weapon = new WeaponObject();
	weapon->setMinDamage(363884); weapon->setMaxDamage(709932);
	weapon->setMaxCondition(1000); weapon->setConditionDamage(0, false);
	weapon->enforceMeatlumpDamageCap();
	EXPECT_FLOAT_EQ(709932, weapon->getMaxDamage());
}

TEST_F(MeatlumpLootCapsTest, ActualRandomGeneratorHasValidSignedAndHighLevelBounds) {
	Reference<LightsaberCrystalComponent*> crystal = new LightsaberCrystalComponent();
	for (int level : {1, 60, 100, 280, 350, 500, 600, 10000}) {
		for (int i = 0; i < 1000; ++i) {
			int damage = crystal->getRandomizedStat(0, 75, level);
			int cost = crystal->getRandomizedStat(0, -9, level);
			float speed = crystal->getRandomizedStat(0.0f, -0.6f, level);
			EXPECT_GE(damage, 0); EXPECT_LE(damage, 75);
			EXPECT_GE(cost, -9); EXPECT_LE(cost, 0);
			EXPECT_GE(speed, -0.6f); EXPECT_LE(speed, 0.0f);
		}
	}
	EXPECT_EQ(75, crystal->getRandomizedStat(0, 75, 600));
	EXPECT_EQ(-9, crystal->getRandomizedStat(0, -9, 600));
}

TEST_F(MeatlumpLootCapsTest, InstalledCrystalReplayIsIdempotentAndCloneSafe) {
	Reference<RepairWeapon*> weapon = new RepairWeapon(); weapon->_setObjectID(9400100);
	Reference<TangibleObject*> inventory = new TangibleObject(); inventory->_setObjectID(9400101);
	inventory->initializeContainerObjectsMap(); inventory->setParent(weapon, false);
	weapon->getSlottedObjects()->put("saber_inv", inventory.get());
	Reference<RepairCrystal*> crystal = new RepairCrystal(); crystal->_setObjectID(9400102);
	put(inventory, crystal); originalCrystalRecord(crystal);
	weapon->setMinDamage(float(-551652794.0 + 1000));
	weapon->setMaxDamage(float(-551652794.0 + 1200));
	weapon->setHealthAttackCost(5109963);
	weapon->repairInstalledCrystalStats();
	float repairedMax = weapon->implementation->rawMax();
	EXPECT_NEAR(1425, repairedMax, 32); // persisted float lost low bits at 551M
	EXPECT_EQ(11, weapon->getHealthAttackCost(false));
	weapon->repairInstalledCrystalStats();
	EXPECT_FLOAT_EQ(repairedMax, weapon->implementation->rawMax());
	Reference<RepairCrystal*> clone = new RepairCrystal();
	originalCrystalRecord(clone); clone->onCloneObject(crystal);
	EXPECT_TRUE(clone->getLuaStringData("vlu_crystal_bounds_v1").isEmpty());
	weapon->deleteLuaStringData("vlu_crystal_applied_9400102");
	originalCrystalRecord(clone); clone->onCloneObject(crystal);
	EXPECT_EQ(String("1"), clone->getLuaStringData("vlu_crystal_bounds_v1"));
}
