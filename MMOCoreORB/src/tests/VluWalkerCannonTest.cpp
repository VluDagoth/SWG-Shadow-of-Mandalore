#include "gtest/gtest.h"
#include "server/zone/objects/creature/commands/VluWalkerCannonCommand.h"
#include <limits>
#include "server/zone/objects/creature/VluWalkerDurability.h"
#include "server/zone/objects/creature/sui/VluWalkerCannonMenu.h"
#include "server/zone/objects/tangible/wearables/ArmorObject.h"
#include "server/zone/managers/combat/VluMobAccuracyPolicy.h"

TEST(VluMobAccuracy, LevelThresholdsAndAllRolls) {
	for (int level : {1, 99, 100, 199, 200, 299, 300, 350}) {
		const int expected = level >= 300 ? 99 : level >= 200 ? 95 : level >= 100 ? 90 : 85;
		const int minimum = VluMobAccuracyPolicy::floor(true, false, false, false, true, level);
		EXPECT_EQ(expected, minimum);
		int successes = 0;
		for (int roll = 0; roll < 100; ++roll)
			if (VluMobAccuracyPolicy::bypass(minimum, roll)) ++successes;
		EXPECT_EQ(expected, successes);
	}
	EXPECT_FALSE(VluMobAccuracyPolicy::bypass(99, -1));
	EXPECT_FALSE(VluMobAccuracyPolicy::bypass(99, 100));
}

TEST(VluMobAccuracy, ExcludesPlayersPetsVehiclesAndNpcTargets) {
	EXPECT_EQ(0, VluMobAccuracyPolicy::floor(false, false, false, false, true, 350));
	EXPECT_EQ(0, VluMobAccuracyPolicy::floor(true, true, false, false, true, 350));
	EXPECT_EQ(0, VluMobAccuracyPolicy::floor(true, false, true, false, true, 350));
	EXPECT_EQ(0, VluMobAccuracyPolicy::floor(true, false, false, true, true, 350));
	EXPECT_EQ(0, VluMobAccuracyPolicy::floor(true, false, false, false, false, 350));
	for (int roll = 0; roll < 100; ++roll) EXPECT_FALSE(VluMobAccuracyPolicy::bypass(0, roll));
}

namespace {
const char* const walkers[] = {
	"tcg_at_pt_walker", "walker_at_rt_camo", "walker_at_rt_reg", "walker_at_xt",
	"walker_at_xt_player", "vehicle_atpt", "vehicle_atrt", "vehicle_atxt",
	"walker_at_st", "hoth_at_st", "temp_walker1", "vehicle_atst", "vehicle_atat"
};
class CannonPilotImpl : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost) {
		_setStub(stub);
		if (ghost != nullptr) slottedObjects.put("ghost", ghost);
	}
	bool isPlayerCreature() override { return true; }
};
class CannonPilot : public CreatureObject {
public:
	CannonPilot(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
		auto impl = new CannonPilotImpl(); _setImplementation(impl); impl->attach(this, ghost);
	}
};
class WalkerFixtureImpl : public VehicleObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) {
		_setStub(stub);
		for (int i=0; i<9; ++i) {
			baseHAM.add(300); hamList.add(300); maxHamList.add(300); wounds.add(0);
		}
	}
};
class WalkerFixture : public VehicleObject {
public:
	WalkerFixture() : VehicleObject(DummyConstructorParameter::instance()) {
		auto impl = new WalkerFixtureImpl(); _setImplementation(impl); impl->attach(this);
	}
};
class RecordingCannonCallback : public VluWalkerCannonCallback {
public:
	int calls = 0;
	uint64 target = 0, vehicle = 0;
	RecordingCannonCallback() : VluWalkerCannonCallback(nullptr) {}
	void dispatch(CreatureObject*, uint64 targetID, uint64 vehicleID) override {
		++calls; target = targetID; vehicle = vehicleID;
	}
};
}

TEST(VluWalkerCannon, NormalTwoFieldReplyDispatchesServerHeldTarget) {
	Reference<CreatureObject*> pilot = new CreatureObject();
	Reference<VehicleObject*> vehicle = new VehicleObject();
	vehicle->_setObjectID(123);
	Reference<SuiListBox*> list = new SuiListBox(pilot, VluWalkerCannonMenu::WINDOW_TYPE);
	list->setUsingObject(vehicle);
	list->addMenuItem("Target", 456);
	RecordingCannonCallback callback;
	Vector<UnicodeString> args; args.add(UnicodeString("0")); args.add(UnicodeString("arbitrary client caption"));
	callback.run(pilot, list, 0, &args);
	EXPECT_EQ(1, callback.calls); EXPECT_EQ(456u, callback.target); EXPECT_EQ(123u, callback.vehicle);
	callback.run(pilot, list, 1, &args); EXPECT_EQ(1, callback.calls);
	for (const char* row : {"-1", "1", "9999", "", "0oops"}) {
		args.set(0, UnicodeString(row)); callback.run(pilot, list, 0, &args);
	}
	EXPECT_EQ(1, callback.calls);
	args.removeAll(); callback.run(pilot, list, 0, &args); EXPECT_EQ(1, callback.calls);
}

TEST(VluWalkerCannon, Existing300HamTracksHullDamageDecayAndRepair) {
	Reference<WalkerFixture*> walker = new WalkerFixture();
	walker->setMaxCondition(1000000, false);
	walker->setConditionDamage(250000, false);
	walker->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/walker_at_st.iff"));
	EXPECT_EQ(300, walker->getHAM(0));
	VluWalkerDurability::reconcile(walker);
	for (int pool : {0,3,6}) {
		EXPECT_EQ(1000000, walker->getBaseHAM(pool)); EXPECT_EQ(1000000, walker->getMaxHAM(pool));
		EXPECT_EQ(750000, walker->getHAM(pool));
	}
	walker->inflictDamage(walker, 0, 15000, true, false);
	EXPECT_EQ(735000, walker->getHAM(0));
	walker->healDamage(walker, 0, 265000, false);
	for (int pool : {0,3,6}) EXPECT_EQ(1000000, walker->getHAM(pool));
	walker->setConditionDamage(123.5f, false);
	// Native condition getter exposes whole units (truncates fractional wear).
	EXPECT_EQ(999877, walker->getHAM(0));
	VluWalkerDurability::reconcile(walker);
	EXPECT_EQ(123, walker->getConditionDamage());
	EXPECT_EQ(300, walker->getHAM(1));
}

TEST(VluWalkerCannon, AllWalkerIdentitiesMigrateWearWithoutRepairOrReenabling) {
	for (const char* name : walkers) {
		Reference<WalkerFixture*> walker = new WalkerFixture();
		walker->setMaxCondition(100000, false); walker->setConditionDamage(50000, false);
		walker->setServerObjectCRC((String("object/mobile/vehicle/")+name+".iff").hashCode());
		VluWalkerDurability::reconcile(walker);
		for (int pool : {0,3,6}) EXPECT_EQ(500000, walker->getHAM(pool));
		EXPECT_FLOAT_EQ(500000, walker->getConditionDamage());
		walker->setDisabled(true); walker->setConditionDamage(1000000, false);
		VluWalkerDurability::reconcile(walker);
		EXPECT_TRUE(walker->isDisabled()); EXPECT_EQ(0, walker->getHAM(0));
	}
}

TEST(VluWalkerCannon, OrdinaryVehiclesKeepTheirHamAndCondition) {
	Reference<WalkerFixture*> vehicle = new WalkerFixture();
	vehicle->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/speederbike.iff"));
	vehicle->setMaxCondition(1000, false); vehicle->setConditionDamage(250, false);
	VluWalkerDurability::reconcile(vehicle);
	EXPECT_EQ(1000, vehicle->getMaxCondition()); EXPECT_EQ(300, vehicle->getHAM(0));
}

TEST(VluWalkerCannon, GcwPlatingPersistsWithoutFreeRepairAndCoolingIsBounded) {
	Reference<WalkerFixture*> walker = new WalkerFixture();
	walker->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/walker_at_st.iff"));
	walker->setMaxCondition(1000000, false); walker->setConditionDamage(250000, false);
	walker->setLuaStringData("vlu_gcw_upgrade_walker_plating", "3");
	VluWalkerDurability::reconcile(walker);
	EXPECT_EQ(1750000, walker->getMaxCondition());
	EXPECT_EQ(437500, walker->getConditionDamage());
	EXPECT_EQ(1312500, walker->getHAM(0));
	VluWalkerDurability::reconcile(walker);
	EXPECT_EQ(437500, walker->getConditionDamage());
	for (int level = 1; level <= 3; ++level) {
		walker->setLuaStringData("vlu_gcw_upgrade_walker_cooling", String::valueOf(level));
		EXPECT_EQ(3000 - 300 * level, VluWalkerCannonCommand::cooldown(walker));
	}
	walker->setLuaStringData("vlu_gcw_upgrade_walker_cooling", "999");
	EXPECT_EQ(3000, VluWalkerCannonCommand::cooldown(walker));
}

TEST(VluWalkerCannon, GcwArmorTierUsesNativeResistanceConsumerWithoutCompounding) {
	Reference<ArmorObject*> armor = new ArmorObject();
	armor->setMaxCondition(1000, false); armor->setConditionDamage(0, false);
	armor->setKinetic(80);
	EXPECT_FLOAT_EQ(80, armor->getKinetic());
	for (int level = 1; level <= 3; ++level) {
		armor->setLuaStringData("vlu_gcw_upgrade_armor_resistance", String::valueOf(level));
		EXPECT_FLOAT_EQ(80 + 2 * level, armor->getKinetic());
		EXPECT_FLOAT_EQ(80 + 2 * level, armor->getKinetic());
	}
	armor->setLuaStringData("vlu_gcw_upgrade_armor_resistance", "bad");
	EXPECT_FLOAT_EQ(80, armor->getKinetic());
}

TEST(VluWalkerCannon, ExactWalkerIdentityAndNativeHeavyArmor) {
	Reference<VehicleObject*> vehicle = new VehicleObject();
	for (const char* name : walkers) {
		String path = String("object/mobile/vehicle/") + name + ".iff";
		EXPECT_TRUE(VluWalkerPolicy::isWalkerTemplate(path.toCharArray()));
		vehicle->setServerObjectCRC(path.hashCode());
		EXPECT_EQ(3u, vehicle->getArmor()) << name;
		for (int wear : {0, 500000, 1000000}) {
			vehicle->setMaxCondition(1000000);
			vehicle->setConditionDamage(wear, false);
			EXPECT_FLOAT_EQ(75, vehicle->getKinetic());
			EXPECT_FLOAT_EQ(75, vehicle->getEnergy());
			EXPECT_FLOAT_EQ(75, vehicle->getElectricity());
			EXPECT_FLOAT_EQ(75, vehicle->getStun());
			EXPECT_FLOAT_EQ(75, vehicle->getBlast());
			EXPECT_FLOAT_EQ(75, vehicle->getHeat());
			EXPECT_FLOAT_EQ(75, vehicle->getCold());
			EXPECT_FLOAT_EQ(75, vehicle->getAcid());
			EXPECT_FLOAT_EQ(75, vehicle->getLightSaber());
			EXPECT_EQ(wear, vehicle->getConditionDamage());
		}
	}
	for (const char* path : {"object/mobile/atst.iff", "object/mobile/atat.iff",
		"object/mobile/vehicle/speederbike.iff", "object/building/player/atat_house.iff", ""}) {
		EXPECT_FALSE(VluWalkerPolicy::isWalkerTemplate(path));
		vehicle->setServerObjectCRC(String(path).hashCode());
		EXPECT_EQ(0u, vehicle->getArmor());
		vehicle->setConditionDamage(0, false);
		EXPECT_FLOAT_EQ(30, vehicle->getKinetic());
		EXPECT_FLOAT_EQ(25, vehicle->getEnergy());
		EXPECT_FLOAT_EQ(25, vehicle->getLightSaber());
	}
}

TEST(VluWalkerCannon, ExistingWearAndDestroyedStateAreNotHealed) {
	using namespace VluWalkerPolicy;
	EXPECT_EQ(0, migratedDamage(100000, 0));
	EXPECT_EQ(500000, migratedDamage(100000, 50000));
	EXPECT_EQ(MAX_CONDITION, migratedDamage(100000, 100000));
	EXPECT_EQ(MAX_CONDITION, migratedDamage(100000, 999999));
	EXPECT_EQ(MAX_CONDITION, migratedDamage(0, 0));
	EXPECT_EQ(MAX_CONDITION, migratedDamage(100, std::numeric_limits<double>::quiet_NaN()));
	EXPECT_EQ(MAX_CONDITION, migratedDamage(100, std::numeric_limits<double>::infinity()));
}

TEST(VluWalkerCannon, MissingPilotNpcAndMissingGhostFailBeforeServerAccess) {
	VluWalkerCannonCommand command("vluwalkercannon", nullptr);
	EXPECT_EQ(int(QueueCommand::INVALIDSTATE), command.doQueueCommand(nullptr, 7, "9"));
	Reference<CreatureObject*> npc = new CreatureObject();
	EXPECT_EQ(int(QueueCommand::INVALIDSTATE), command.doQueueCommand(npc, 7, "9"));
	Reference<CannonPilot*> pilot = new CannonPilot(nullptr);
	EXPECT_EQ(int(QueueCommand::INVALIDSTATE), command.doQueueCommand(pilot, 7, "9"));
}

TEST(VluWalkerCannon, OfflinePilotCannotUseStaleMenu) {
	VluWalkerCannonCommand command("vluwalkercannon", nullptr);
	Reference<PlayerObject*> ghost = new PlayerObject();
	ghost->setOffline();
	Reference<CannonPilot*> pilot = new CannonPilot(ghost);
	EXPECT_EQ(int(QueueCommand::INVALIDSTATE), command.doQueueCommand(pilot, 7, "9"));
}

TEST(VluWalkerCannon, RechargeDoesNotDependOnPilotWeaponSpeed) {
	VluWalkerCannonCommand command("vluwalkercannon", nullptr);
	EXPECT_FLOAT_EQ(3.f, command.getCommandDuration(nullptr, ""));
	EXPECT_FLOAT_EQ(3.f, command.getCommandDurationForTarget(nullptr, nullptr, ""));
	EXPECT_EQ(100, VluWalkerPolicy::CANNON_RANGE);
	EXPECT_EQ(3000, VluWalkerPolicy::CANNON_COOLDOWN_MS);
	EXPECT_EQ(25000, VluWalkerPolicy::CANNON_MIN_DAMAGE);
	EXPECT_EQ(50000, VluWalkerPolicy::CANNON_MAX_DAMAGE);
}
