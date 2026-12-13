#include "gtest/gtest.h"
#include "server/zone/objects/tangible/weapon/WeaponObject.h"
#include "server/zone/objects/tangible/component/lightsaber/LightsaberCrystalComponent.h"
#include "server/zone/objects/tangible/component/Component.h"
#include "server/zone/objects/tangible/powerup/PowerupObject.h"
#include "templates/tangible/SharedWeaponObjectTemplate.h"
#include "server/zone/managers/object/ObjectManager.h"
#include "server/zone/objects/manufactureschematic/craftingvalues/CraftingValues.h"
#include <cstdlib>

namespace {
class SliceTemplate : public SharedWeaponObjectTemplate {
public:
	SliceTemplate(bool jedi) {
		if (jedi) addDerivedFile("object/weapon/melee/sword/base/shared_crafted_lightsaber_base.iff");
		minDamage = 2500; maxDamage = 3200;
		experimentalSubGroupTitles->add("mindamage"); experimentalMin->add(2500); experimentalMax->add(2510);
		experimentalSubGroupTitles->add("maxdamage"); experimentalMin->add(3200); experimentalMax->add(3220);
	}
};
class SliceWeaponImpl : public WeaponObjectImplementation {
public:
	using WeaponObjectImplementation::readObjectMember;
	Reference<SliceTemplate*> testTemplate;
	void attach(DistributedObjectStub* stub, bool jedi) {
		_setStub(stub); testTemplate = new SliceTemplate(jedi); weaponTemplate = testTemplate;
		minDamage = 2500; maxDamage = 3200; attackSpeed = 4.8f; maxCondition = 1000; conditionDamage = 0;
	}
	void powerup(PowerupObject* pup) { powerupObject = pup; }
	float rawMin() const { return minDamage; }
	float rawMax() const { return maxDamage; }
	float rawSpeed() const { return attackSpeed; }
};
class SliceWeapon : public WeaponObject {
public:
	SliceWeaponImpl* impl;
	SliceWeapon(bool jedi = true) : WeaponObject(DummyConstructorParameter::instance()) {
		impl = new SliceWeaponImpl(); _setImplementation(impl); impl->attach(this, jedi);
	}
};
class SliceCrystalImpl : public LightsaberCrystalComponentImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); color = 31; damage = 225; attackSpeed = -0.6f;
		sacHealth = -9; sacAction = -9; sacMind = -9; woundChance = 4; floatForceCost = -9.9f; maxCondition = 1400; conditionDamage = 0; }
};
class SliceCrystal : public LightsaberCrystalComponent {
public:
	SliceCrystal() : LightsaberCrystalComponent(DummyConstructorParameter::instance()) {
		auto impl = new SliceCrystalImpl(); _setImplementation(impl); impl->attach(this);
	}
};
void put(SceneObject* parent, SceneObject* child) {
	parent->getContainerObjects()->put(child->getObjectID(), child); child->setParent(parent, false);
}
Reference<TangibleObject*> inventory(SliceWeapon* weapon) {
	Reference<TangibleObject*> inv = new TangibleObject(); inv->_setObjectID(9500001);
	inv->initializeContainerObjectsMap(); inv->setParent(weapon, false); weapon->getSlottedObjects()->put("saber_inv", inv.get()); return inv;
}
}

class SaberSliceIntegrityTest : public ::testing::Test {
public:
	static void SetUpTestSuite() {
		if (std::getenv("VLU_SABER_ISOLATED_TESTS")) ObjectManager::setSingletonInstance(new ObjectManager(false));
	}
};

TEST_F(SaberSliceIntegrityTest, TenThousandCyclesNeverCompoundSliceConditionOrPowerup) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(); Reference<SliceCrystal*> crystal = new SliceCrystal();
	weapon->setSliced(true); weapon->setDamageSlice(.35f); weapon->setSpeedSlice(.2f);
	weapon->setConditionDamage(300, false);
	Reference<PowerupObject*> pup = new PowerupObject(); pup->addPowerupStat("maxDamage", "damage", "damage", .5f); weapon->impl->powerup(pup);
	const float before = weapon->getMaxDamage(); const float speed = weapon->getAttackSpeed();
	for (int i = 0; i < 10000; ++i) { weapon->adjustSaberCrystalStats(crystal, 1); weapon->adjustSaberCrystalStats(crystal, -1); }
	EXPECT_FLOAT_EQ(3200, weapon->impl->rawMax()); EXPECT_FLOAT_EQ(2500, weapon->impl->rawMin());
	EXPECT_FLOAT_EQ(before, weapon->getMaxDamage()); EXPECT_NEAR(speed, weapon->getAttackSpeed(), .00001f);
}

TEST_F(SaberSliceIntegrityTest, SliceIncludesOnlyBaseAndRetainsCrystals) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(); Reference<SliceCrystal*> crystal = new SliceCrystal();
	weapon->adjustSaberCrystalStats(crystal, 1); weapon->setDamageSlice(.35f); weapon->setSliced(true);
	EXPECT_FLOAT_EQ(3200 * 1.35f + 225, weapon->getMaxDamage());
	EXPECT_FLOAT_EQ(2500 * 1.35f + 225, weapon->getMinDamage());
	weapon->adjustSaberCrystalStats(crystal, -1); EXPECT_FLOAT_EQ(3200 * 1.35f, weapon->getMaxDamage());
}

TEST_F(SaberSliceIntegrityTest, InflatedLegacySaberResetsOnceAndKeepsSliceCrystalsAndJournal) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(); auto inv = inventory(weapon);
	Reference<SliceCrystal*> crystal = new SliceCrystal(); crystal->_setObjectID(9500002); put(inv, crystal);
	weapon->setMinDamage(531037.3125f); weapon->setMaxDamage(798959.6875f); weapon->setSliced(true); weapon->setDamageSlice(.32f);
	weapon->refreshSaberCrystalDamage(); weapon->reconcileSaberSliceDamage();
	EXPECT_FLOAT_EQ(3200 * 1.32f + 225, weapon->getMaxDamage());
	EXPECT_FALSE(weapon->getLuaStringData("vlu_saber_slice_original_damage").isEmpty());
	const float repaired = weapon->getMaxDamage();
	weapon->refreshSaberCrystalDamage(); weapon->reconcileSaberSliceDamage(); EXPECT_FLOAT_EQ(repaired, weapon->getMaxDamage());
	EXPECT_EQ(1, inv->getContainerObjectsSize());
}

TEST_F(SaberSliceIntegrityTest, LegitimateExperimentationAndUnslicedCustomDamageArePreserved) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(); weapon->setMinDamage(2510); weapon->setMaxDamage(3220); weapon->setSliced(true); weapon->setDamageSlice(.26f);
	weapon->reconcileSaberSliceDamage(); EXPECT_FLOAT_EQ(3220 * 1.26f, weapon->getMaxDamage());
	EXPECT_TRUE(weapon->getLuaStringData("vlu_saber_slice_original_damage").isEmpty());
	Reference<SliceWeapon*> custom = new SliceWeapon(); custom->setMinDamage(5000); custom->setMaxDamage(6000);
	custom->reconcileSaberSliceDamage(); EXPECT_FLOAT_EQ(6000, custom->getMaxDamage());
}

TEST_F(SaberSliceIntegrityTest, UnknownDamageBearingIngredientRequiresReviewNotBlindReset) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(); Reference<TangibleObject*> components = new TangibleObject();
	components->initializeContainerObjectsMap(); weapon->getSlottedObjects()->put("crafted_components", components.get());
	Reference<Component*> part = new Component(); part->_setObjectID(9500003); part->addProperty("maxdamage", 5000, 0, "damage"); put(components, part);
	weapon->setMinDamage(6000); weapon->setMaxDamage(8000); weapon->setSliced(true); weapon->setDamageSlice(.3f);
	weapon->reconcileSaberSliceDamage(); EXPECT_FLOAT_EQ(8000, weapon->impl->rawMax());
	EXPECT_TRUE(weapon->getLuaStringData("vlu_saber_slice_original_damage").isEmpty());
}

TEST_F(SaberSliceIntegrityTest, SerializedBaselineAndContributionSurviveCloneAndReload) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(); Reference<SliceCrystal*> crystal = new SliceCrystal();
	weapon->initializeContainerObjectsMap();
	weapon->reconcileSaberSliceDamage(); weapon->adjustSaberCrystalStats(crystal, 1);
	ObjectOutputStream out; weapon->writeObject(&out); ObjectInputStream in; out.copy(&in, 0); in.reset();
	Reference<SliceWeapon*> clone = new SliceWeapon();
	uint16 fields = in.readShort(); int found = 0;
	for (int i=0; i<fields; ++i) {
		uint32 name=in.readInt(), size=in.readInt(); int start=in.getOffset();
		for (const char* key : {"WeaponObject.saberBaseMinDamage", "WeaponObject.saberBaseMaxDamage", "WeaponObject.saberCrystalDamage"}) {
			if (name==String(key).hashCode()) { EXPECT_TRUE(clone->impl->readObjectMember(&in,name)); ++found; }
		}
		in.setOffset(start+size);
	}
	EXPECT_EQ(3,found); clone->reconcileSaberSliceDamage(); clone->setSliced(true); clone->setDamageSlice(.35f);
	EXPECT_FLOAT_EQ(3200 * 1.35f + 225, clone->getMaxDamage());
}

TEST_F(SaberSliceIntegrityTest, NonSaberSliceBehaviorIsUnchanged) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(false); weapon->setSliced(true); weapon->setDamageSlice(.35f);
	weapon->reconcileSaberSliceDamage(); EXPECT_FLOAT_EQ(3200 * 1.35f, weapon->getMaxDamage());
}

TEST_F(SaberSliceIntegrityTest, CustomTrainingSaberRetainsUnlockBaselineNotStockTemplateDamage) {
	Reference<SliceWeapon*> weapon = new SliceWeapon();
	weapon->setLuaStringData("customJediRole", "restored_saber");
	weapon->setMinDamage(240142.34375f); weapon->setMaxDamage(284447.53125f);
	weapon->setSliced(true); weapon->setDamageSlice(.31f); weapon->reconcileSaberSliceDamage();
	EXPECT_FLOAT_EQ(1000 * 1.31f, weapon->getMinDamage());
	EXPECT_FLOAT_EQ(1200 * 1.31f, weapon->getMaxDamage());
}

TEST_F(SaberSliceIntegrityTest, ActualCraftingResultBecomesAuthoritativeIncludingExtraComponentDamage) {
	Reference<SliceWeapon*> weapon = new SliceWeapon();
	CraftingValues values;
	for (const char* name : {"mindamage", "maxdamage", "attackspeed", "attackhealthcost", "attackactioncost", "attackmindcost", "forcecost"}) {
		float value = String(name) == "mindamage" ? 6500 : String(name) == "maxdamage" ? 8200 : 5;
		values.addExperimentalProperty("test", name, value, value, 0, false, 1);
		values.setCurrentValue(name, value);
	}
	weapon->updateCraftingValues(&values, true); weapon->setSliced(true); weapon->setDamageSlice(.35f);
	weapon->reconcileSaberSliceDamage(); EXPECT_FLOAT_EQ(8200 * 1.35f, weapon->getMaxDamage());
	EXPECT_TRUE(weapon->getLuaStringData("vlu_saber_slice_original_damage").isEmpty());
}

TEST_F(SaberSliceIntegrityTest, ActualCrystalBreakageSubtractsOnceWithoutMultiplyingSlice) {
	Reference<SliceWeapon*> weapon = new SliceWeapon(); auto inv = inventory(weapon);
	Reference<SliceCrystal*> crystal = new SliceCrystal(); crystal->_setObjectID(9500004); put(inv, crystal);
	weapon->adjustSaberCrystalStats(crystal, 1); weapon->setSliced(true); weapon->setDamageSlice(.35f);
	Reference<TangibleObject*> attacker = new TangibleObject();
	crystal->inflictDamage(attacker, 0, 2000, true, false);
	EXPECT_TRUE(crystal->isDestroyed()); EXPECT_FLOAT_EQ(3200 * 1.35f, weapon->getMaxDamage());
	crystal->inflictDamage(attacker, 0, 2000, true, false);
	EXPECT_FLOAT_EQ(3200 * 1.35f, weapon->getMaxDamage());
	weapon->refreshSaberCrystalDamage(); EXPECT_FLOAT_EQ(3200 * 1.35f, weapon->getMaxDamage());
}
