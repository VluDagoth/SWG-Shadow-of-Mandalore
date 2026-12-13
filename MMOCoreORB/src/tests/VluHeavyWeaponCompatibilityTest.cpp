#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/tangible/weapon/VluHeavyWeaponCompatibility.h"

namespace {
class CompatibilityWeaponImpl : public WeaponObjectImplementation {
public:
	void attach(DistributedObjectStub* stub, const char* path, int savedType) {
		_setStub(stub);
		serverObjectCRC = String(path).hashCode();
		weaponTemplate = new SharedWeaponObjectTemplate();
		weaponTemplate->setFullTemplateString(path);
		gameObjectType = savedType;
		useCount = 17;
		minDamage = 123;
		maxDamage = 456;
	}
	bool unchanged(int savedType) {
		return gameObjectType == savedType && useCount == 17 && minDamage == 123 && maxDamage == 456;
	}
};
class CompatibilityWeapon : public WeaponObject {
public:
	CompatibilityWeaponImpl* impl;
	CompatibilityWeapon(const char* path, int savedType = SceneObjectType::SPECIALHEAVYWEAPON)
		: WeaponObject(DummyConstructorParameter::instance()) {
		impl = new CompatibilityWeaponImpl();
		_setImplementation(impl);
		impl->attach(this, path, savedType);
	}
};
const char* flamePaths[] = {
	"object/weapon/ranged/rifle/rifle_flame_thrower_light.iff",
	"object/weapon/ranged/heavy/som_republic_flamer.iff",
	"object/weapon/ranged/heavy/som_lava_cannon.iff",
	"object/weapon/ranged/heavy/heavy_carbonite_rifle.iff",
	"object/weapon/ranged/heavy/heavy_pvp.iff",
	"object/weapon/ranged/heavy/vlu_laser_eraser.iff"
};
const char* acidPaths[] = {
	"object/weapon/ranged/heavy/heavy_cr1_blast_cannon.iff",
	"object/weapon/ranged/heavy/heavy_mandalorian.iff",
	"object/weapon/ranged/heavy/heavy_pulse_cannon.iff",
	"object/weapon/ranged/heavy/heavy_rebel.iff"
};
}

TEST(VluHeavyWeaponCompatibility, AllSixFlameVariantsAdmitPlayersOnly) {
	for (auto path : flamePaths) {
		SCOPED_TRACE(path);
		Reference<CompatibilityWeapon*> weapon = new CompatibilityWeapon(path);
		EXPECT_FALSE(weapon->isFlameThrower()); // Reproduce the original rejection.
		EXPECT_TRUE(VluHeavyWeaponCompatibility::flame(true, weapon));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::flame(false, weapon));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::acid(true, weapon));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::charged(true, weapon));
		EXPECT_TRUE(weapon->impl->unchanged(SceneObjectType::SPECIALHEAVYWEAPON));
	}
}

TEST(VluHeavyWeaponCompatibility, AllFourAcidVariantsAdmitPlayersOnly) {
	for (auto path : acidPaths) {
		SCOPED_TRACE(path);
		Reference<CompatibilityWeapon*> weapon = new CompatibilityWeapon(path);
		EXPECT_FALSE(weapon->isHeavyAcidRifle());
		EXPECT_TRUE(VluHeavyWeaponCompatibility::acid(true, weapon));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::acid(false, weapon));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::flame(true, weapon));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::charged(true, weapon));
	}
}

TEST(VluHeavyWeaponCompatibility, StoredChargedLaunchersKeepTypesChargesAndStats) {
	for (auto path : {"object/weapon/ranged/heavy/ep3_loot_corellian.iff",
			"object/weapon/ranged/heavy/ep3_loot_void.iff"}) {
		for (int type : {SceneObjectType::SPECIALHEAVYWEAPON, SceneObjectType::RIFLE}) {
			Reference<CompatibilityWeapon*> weapon = new CompatibilityWeapon(path, type);
			EXPECT_FALSE(weapon->isHeavyWeapon());
			for (int repeat = 0; repeat < 5; ++repeat) {
				EXPECT_TRUE(VluHeavyWeaponCompatibility::charged(true, weapon));
				EXPECT_FALSE(VluHeavyWeaponCompatibility::charged(false, weapon));
				EXPECT_FALSE(VluHeavyWeaponCompatibility::flame(true, weapon));
				EXPECT_FALSE(VluHeavyWeaponCompatibility::acid(true, weapon));
				EXPECT_TRUE(weapon->impl->unchanged(type));
			}
		}
	}
}

TEST(VluHeavyWeaponCompatibility, StockFamiliesAndNpcAdmissionRemainUnchanged) {
	Reference<CompatibilityWeapon*> flame = new CompatibilityWeapon("object/weapon/ranged/rifle/rifle_flame_thrower.iff");
	Reference<CompatibilityWeapon*> acid = new CompatibilityWeapon("object/weapon/ranged/rifle/rifle_acid_beam.iff");
	Reference<CompatibilityWeapon*> heavy = new CompatibilityWeapon("object/weapon/ranged/heavy/heavy_rocket_launcher.iff", SceneObjectType::HEAVYWEAPON);
	for (bool player : {false, true}) {
		EXPECT_TRUE(VluHeavyWeaponCompatibility::flame(player, flame));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::acid(player, flame));
		EXPECT_TRUE(VluHeavyWeaponCompatibility::acid(player, acid));
		EXPECT_FALSE(VluHeavyWeaponCompatibility::flame(player, acid));
		EXPECT_TRUE(VluHeavyWeaponCompatibility::charged(player, heavy));
	}
}

TEST(VluHeavyWeaponCompatibility, UnrelatedWeaponsAndNullNeverGainSpecialFamilies) {
	for (auto path : {"object/weapon/ranged/rifle/rifle_lightning.iff",
			"object/weapon/ranged/rifle/rifle_beam.iff", "object/weapon/ranged/pistol/pistol_launcher.iff",
			"object/weapon/ranged/heavy/unregistered_flame.iff"}) {
		Reference<CompatibilityWeapon*> weapon = new CompatibilityWeapon(path);
		for (bool player : {false, true}) {
			EXPECT_FALSE(VluHeavyWeaponCompatibility::flame(player, weapon));
			EXPECT_FALSE(VluHeavyWeaponCompatibility::acid(player, weapon));
			EXPECT_FALSE(VluHeavyWeaponCompatibility::charged(player, weapon));
		}
	}
	EXPECT_FALSE(VluHeavyWeaponCompatibility::flame(true, nullptr));
	EXPECT_FALSE(VluHeavyWeaponCompatibility::acid(true, nullptr));
	EXPECT_FALSE(VluHeavyWeaponCompatibility::charged(true, nullptr));
}
