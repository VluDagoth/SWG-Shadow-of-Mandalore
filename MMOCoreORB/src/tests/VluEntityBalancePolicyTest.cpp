#include "gtest/gtest.h"
#include "server/zone/objects/creature/VluEntityBalancePolicy.h"
#include <limits>
#include "server/zone/objects/creature/VluEntityHam.h"

namespace {
class BalanceCreatureImpl : public CreatureObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) {
		_setStub(stub);
		for (int i=0;i<9;++i) {
			baseHAM.add(10000); maxHamList.add(10000);
			hamList.add(i%3 == 0 ? 4000 : 10000); wounds.add(0);
		}
	}
};
class BalanceCreature : public CreatureObject {
public:
	BalanceCreature():CreatureObject(DummyConstructorParameter::instance()) {
		auto impl=new BalanceCreatureImpl(); _setImplementation(impl); impl->attach(this);
		initializeContainerObjectsMap();
	}
};
}

TEST(VluEntityBalancePolicy, ActualHamMigrationPreservesFractionAndDoesNotStack) {
	Reference<BalanceCreature*> creature=new BalanceCreature();
	VluEntityHam::reconcile(creature);
	EXPECT_EQ(17500,creature->getMaxHAM(0));
	EXPECT_EQ(7000,creature->getHAM(0));
	EXPECT_EQ(String("1"),creature->getLuaStringData(VluEntityHam::MARKER));
	VluEntityHam::reconcile(creature);
	EXPECT_EQ(17500,creature->getMaxHAM(0));
	EXPECT_EQ(7000,creature->getHAM(0));
}

TEST(VluEntityBalancePolicy, ActualHamMigrationKeepsDepletedPoolsDepleted) {
	Reference<BalanceCreature*> creature=new BalanceCreature();
	creature->setHAM(0,0,false);
	VluEntityHam::reconcile(creature);
	EXPECT_EQ(0,creature->getHAM(0));
}

TEST(VluEntityBalancePolicy, IncreaseAndOverflow) {
	EXPECT_EQ(175000, VluEntityBalancePolicy::increased(100000));
	EXPECT_EQ(262500, VluEntityBalancePolicy::increased(150000));
	EXPECT_EQ(1750000, VluEntityBalancePolicy::increased(1000000));
	EXPECT_EQ(0, VluEntityBalancePolicy::increased(0));
	EXPECT_EQ(std::numeric_limits<int>::max(),
		VluEntityBalancePolicy::increased(std::numeric_limits<int>::max()));
}

TEST(VluEntityBalancePolicy, WearAndPlayerExclusion) {
	EXPECT_DOUBLE_EQ(43.75, VluEntityBalancePolicy::proportionalWear(100, 25, 175));
	EXPECT_DOUBLE_EQ(175, VluEntityBalancePolicy::proportionalWear(100, 100, 175));
	EXPECT_DOUBLE_EQ(175, VluEntityBalancePolicy::proportionalWear(0, 0, 175));
	EXPECT_DOUBLE_EQ(175, VluEntityBalancePolicy::proportionalWear(100,
		std::numeric_limits<double>::quiet_NaN(), 175));
	EXPECT_DOUBLE_EQ(1, VluEntityBalancePolicy::outgoingMultiplier(true));
	EXPECT_DOUBLE_EQ(1.75, VluEntityBalancePolicy::outgoingMultiplier(false));
}
