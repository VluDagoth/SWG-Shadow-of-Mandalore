#include "gtest/gtest.h"
#include "server/zone/managers/loot/VluMeleeLootPolicy.h"
#include "templates/SharedTangibleObjectTemplate.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "server/zone/objects/manufactureschematic/craftingvalues/CraftingValues.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include <limits>
#include <fstream>
#include <cstdlib>

namespace {
const String sword = "object/tangible/component/weapon/sword_core.iff";
class MeleeComponentImpl : public ComponentImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void useTemplate(SharedObjectTemplate* data) { templateObject = data; }
};
class MeleeComponent : public Component {
public:
	MeleeComponentImpl* impl;
	MeleeComponent() : Component(DummyConstructorParameter::instance()) {
		impl = new MeleeComponentImpl(); _setImplementation(impl); impl->attach(this);
	}
};
class MeleeWeaponImpl : public WeaponObjectImplementation {
public:
	Reference<SharedWeaponObjectTemplate*> data;
	void attach(DistributedObjectStub* stub) {
		_setStub(stub);
		data = new SharedWeaponObjectTemplate();
		data->setFullTemplateString("object/weapon/melee/sword/sword_01.iff");
		weaponTemplate = data;
		templateObject = data;
	}
};
class MeleeWeapon : public WeaponObject {
public:
	MeleeWeapon() : WeaponObject(DummyConstructorParameter::instance()) {
		auto impl = new MeleeWeaponImpl(); _setImplementation(impl); impl->attach(this);
	}
};
Reference<Component*> makeMeleeComponent(float minimum = 50, float maximum = 100) {
	Reference<Component*> item = new Component();
	item->addProperty("mindamage", minimum, 1, "damage");
	item->addProperty("maxdamage", maximum, 1, "damage");
	item->addProperty("attackspeed", -0.5f, 2, "speed");
	item->addProperty("hitpoints", 700, 0, "durability");
	item->setUseCount(750, false);
	return item;
}
}

TEST(VluMeleeLoot, EveryBoundedRollIsEightyPercentOfMotorRange) {
	EXPECT_FLOAT_EQ(44000, VluMeleeLootPolicy::FLOOR);
	EXPECT_FLOAT_EQ(62400, VluMeleeLootPolicy::CEILING);
	auto item = makeMeleeComponent();
	for (int roll = -1; roll <= VluMeleeLootPolicy::ROLL_SPAN + 1; ++roll) {
		item->changeAttributeValue("mindamage", 50);
		item->changeAttributeValue("maxdamage", 100);
		ASSERT_TRUE(VluMeleeLootPolicy::apply(item, "sword_core", sword, roll));
		const float expected = 44000 + std::max(0, std::min(roll, 18400));
		EXPECT_FLOAT_EQ(expected, item->getAttributeValue("maxdamage"));
		EXPECT_FLOAT_EQ(expected * .5f, item->getAttributeValue("mindamage"));
	}
	EXPECT_EQ(750, item->getUseCount());
	EXPECT_FLOAT_EQ(-.5f, item->getAttributeValue("attackspeed"));
	EXPECT_FLOAT_EQ(700, item->getAttributeValue("hitpoints"));
	EXPECT_EQ(1, item->getAttributePrecision("maxdamage"));
}

TEST(VluMeleeLoot, ExactTemplatesCoverAliasesWithoutTouchingUnrelatedPartsOrMotor) {
	auto item = makeMeleeComponent();
	for (const char* leaf : {"sword_core", "reinforcement_core_advanced", "rancor_tooth",
		"acklay_bone_reinforcement_core", "wampa_jaw", "spider_spine", "geonosian_sword_core",
		"geonosian_solidifying_agent", "geonosian_power_cube_yellow", "vibro_unit_advanced"}) {
		const String path = String("object/tangible/component/weapon/") + leaf + ".iff";
		EXPECT_TRUE(VluMeleeLootPolicy::apply(item, "custom_alias", path, 18400));
		EXPECT_FLOAT_EQ(62400, item->getAttributeValue("maxdamage"));
	}
	for (const char* path : {"object/tangible/component/armor/sword_core.iff",
		"object/tangible/component/weapon/blaster_rifle_barrel.iff",
		"object/tangible/component/weapon/lightsaber/lightsaber_module_force_crystal.iff",
		"object/tangible/component/weapon/sword_core_fake.iff",
		"object/weapon/melee/sword/sword_core.iff"}) {
		EXPECT_FALSE(VluMeleeLootPolicy::apply(item, "sword_core", path, 0));
		EXPECT_FLOAT_EQ(62400, item->getAttributeValue("maxdamage"));
	}
	EXPECT_FALSE(VluMeleeLootPolicy::apply(item, "meatlump_vibro_motor",
		"object/tangible/component/weapon/vibro_unit_nightsister.iff", 0));
	EXPECT_FALSE(VluMeleeLootPolicy::eligible(nullptr, "sword_core", sword));
}

TEST(VluMeleeLoot, FinalNativeComponentUpdateDoesNotMultiplyTheNewRollAgain) {
	Reference<SharedTangibleObjectTemplate*> data = new SharedTangibleObjectTemplate();
	data->setFullTemplateString(sword);
	Reference<MeleeComponent*> item = new MeleeComponent();
	item->impl->useTemplate(data);
	CraftingValues values;
	for (const char* key : {"mindamage", "maxdamage", "attackspeed", "hitpoints", "attackactioncost"})
		values.addExperimentalProperty(key, key, 0, 100, 1, false, ValuesMap::LINEARCOMBINE);
	values.setCurrentValue("mindamage", 10); values.setCurrentValue("maxdamage", 20);
	values.setCurrentValue("attackspeed", -.1f); values.setCurrentValue("hitpoints", 20);
	values.setCurrentValue("attackactioncost", 8);
	item->updateCraftingValues(&values, true);
	EXPECT_FLOAT_EQ(150, item->getAttributeValue("mindamage"));
	EXPECT_FLOAT_EQ(300, item->getAttributeValue("maxdamage"));
	const auto count = item->getUseCount();
	ASSERT_TRUE(VluMeleeLootPolicy::apply(item, "sword_core", sword, 18400));
	EXPECT_FLOAT_EQ(62400, item->getAttributeValue("maxdamage"));
	EXPECT_FLOAT_EQ(31200, item->getAttributeValue("mindamage"));
	EXPECT_FLOAT_EQ(-.5f, item->getAttributeValue("attackspeed"));
	EXPECT_FLOAT_EQ(100, item->getAttributeValue("hitpoints"));
	EXPECT_FLOAT_EQ(0, item->getAttributeValue("attackactioncost"));
	EXPECT_EQ(count, item->getUseCount());
}

TEST(VluMeleeLoot, MissingZeroInvertedAndNonFiniteDamageAreHandledWithoutNewProperties) {
	Reference<Component*> item = new Component();
	item->addProperty("attackspeed", -.2f, 1, "speed");
	EXPECT_FALSE(VluMeleeLootPolicy::apply(item, "fine_tuned_vibro_motor", sword, 0));
	EXPECT_EQ(1, item->getPropertyCount());
	item->addProperty("maxdamage", 100, 1, "damage");
	EXPECT_TRUE(VluMeleeLootPolicy::apply(item, "geo_spider_fang", sword, 0));
	EXPECT_FALSE(item->hasKey("mindamage"));
	EXPECT_FLOAT_EQ(44000, item->getAttributeValue("maxdamage"));
	auto inverted = makeMeleeComponent(200, 100);
	EXPECT_TRUE(VluMeleeLootPolicy::apply(inverted, "sword_core", sword, 0));
	EXPECT_FLOAT_EQ(22000, inverted->getAttributeValue("mindamage"));
	auto zero = makeMeleeComponent(0, 0);
	EXPECT_FALSE(VluMeleeLootPolicy::apply(zero, "sword_core", sword, 0));
	auto invalid = makeMeleeComponent(std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN());
	EXPECT_FALSE(VluMeleeLootPolicy::apply(invalid, "sword_core", sword, 0));
}

TEST(VluMeleeLoot, NormalFinishedWeaponDamageAndSlicingAreNotClampedByLootPolicy) {
	Reference<WeaponObject*> weapon = new MeleeWeapon();
	weapon->setMinDamage(40000); weapon->setMaxDamage(62400);
	weapon->setMaxCondition(1000); weapon->setConditionDamage(0, false);
	weapon->setSliced(true); weapon->setDamageSlice(.35f);
	EXPECT_FLOAT_EQ(84240, weapon->getMaxDamage());
	// The policy is attached only to createLootObject, never finished weapons.
	EXPECT_FALSE(VluMeleeLootPolicy::eligibleTemplate("object/weapon/melee/sword/sword_01.iff"));
}

TEST(VluMeleeLoot, ActiveLuaDamageIdentitiesSurviveNativeComponentMultipliers) {
	const char* fixture = std::getenv("VLU_MELEE_LOOT_FIXTURE");
	if (!fixture) GTEST_SKIP() << "Set VLU_MELEE_LOOT_FIXTURE to audit-generated active Lua rows";
	std::ifstream input(fixture);
	ASSERT_TRUE(input.good());
	std::string id, path;
	int hasMin, hasMax, count = 0;
	float minLow, minHigh, maxLow, maxHigh;
	while (input >> id >> path >> hasMin >> minLow >> minHigh >> hasMax >> maxLow >> maxHigh) {
		SCOPED_TRACE(id);
		for (int endpoint : {0, 1}) {
			Reference<SharedTangibleObjectTemplate*> data = new SharedTangibleObjectTemplate();
			data->setFullTemplateString(path.c_str());
			Reference<MeleeComponent*> item = new MeleeComponent();
			item->impl->useTemplate(data);
			CraftingValues values;
			if (hasMin) {
				values.addExperimentalProperty("damage", "mindamage", 0, 1000000, 1, false, ValuesMap::LINEARCOMBINE);
				values.setCurrentValue("mindamage", endpoint ? minHigh : minLow);
			}
			if (hasMax) {
				values.addExperimentalProperty("damage", "maxdamage", 0, 1000000, 1, false, ValuesMap::LINEARCOMBINE);
				values.setCurrentValue("maxdamage", endpoint ? maxHigh : maxLow);
			}
			item->updateCraftingValues(&values, true);
			const int properties = item->getPropertyCount(), stack = item->getUseCount();
			ASSERT_TRUE(VluMeleeLootPolicy::apply(item, id.c_str(), path.c_str(), endpoint ? 18400 : 0));
			EXPECT_FLOAT_EQ(endpoint ? 62400 : 44000, item->getAttributeValue(hasMax ? "maxdamage" : "mindamage"));
			EXPECT_EQ(properties, item->getPropertyCount());
			EXPECT_EQ(stack, item->getUseCount());
		}
		++count;
	}
	EXPECT_TRUE(input.eof());
	EXPECT_GE(count, 37);
}
