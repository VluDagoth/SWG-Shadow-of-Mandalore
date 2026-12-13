#include "gtest/gtest.h"
#include "server/zone/objects/creature/VluVehicleLegacyDurability.h"
#include "server/zone/objects/creature/VehicleObject.h"
#include "server/zone/objects/tangible/deed/vehicle/VehicleDeed.h"
#include <limits>

namespace {
// Decode real generated fields, but not zone references which require a live
// ZoneServer. Tests exercise actual notifyLoadFromDatabase on serverless objects.
template<class Base> class LegacyFields : public Base {
public:
	int restore(ObjectInputStream* stream) {
		const int count = stream->readShort(); int fields = 0;
		for (int i=0; i<count; ++i) {
			const uint32 key=stream->readInt(), size=stream->readInt();
			const int end=stream->getOffset()+size;
			if (key==0x11c2fd9f || key==0x00f53ca7 || key==0x0a4a80d3 || key==0x9c2e3029 || key==0x6352a44d)
				if (Base::readObjectMember(stream,key)) ++fields;
			stream->setOffset(end);
		}
		return fields;
	}
	void attach(DistributedObjectStub* stub) { this->_setStub(stub); }
};
class LegacyDeedImpl : public LegacyFields<VehicleDeedImplementation> {
public:
	void health(int n) { hitPoints=n; }
	int health() const { return hitPoints; }
};
class LegacyDeed : public VehicleDeed {
public:
	LegacyDeedImpl* impl;
	LegacyDeed() : VehicleDeed(DummyConstructorParameter::instance()) {
		impl=new LegacyDeedImpl(); _setImplementation(impl); impl->attach(this);
		initializeContainerObjectsMap();
	}
};
class LegacyVehicleImpl : public LegacyFields<VehicleObjectImplementation> {
public:
	float rawDamage() const { return conditionDamage; }
	void setup(int maximum, float damage, bool disabled) {
		maxCondition=maximum; conditionDamage=damage;
		if (disabled) optionsBitmask |= OptionBitmask::DISABLED;
		for (int i=0;i<9;++i) {
			baseHAM.add(300); hamList.add(300); maxHamList.add(300); wounds.add(0);
		}
	}
};
class LegacyVehicle : public VehicleObject {
public:
	LegacyVehicleImpl* impl;
	LegacyVehicle(int maximum=1500,float damage=0,bool disabled=false) : VehicleObject(DummyConstructorParameter::instance()) {
		impl=new LegacyVehicleImpl(); _setImplementation(impl); impl->attach(this);
		initializeContainerObjectsMap(); impl->setup(maximum,damage,disabled);
	}
};
template<class Object> void roundTrip(Object* source,Object* target,int count) {
	ObjectOutputStream saved; source->writeObject(&saved);
	ObjectInputStream input(saved.getBuffer(),saved.size());
	EXPECT_EQ(count,target->impl->restore(&input));
}
}

TEST(VluVehicleLegacyDurability, ActualLoadHookUpgradesStoredVehicleWithoutRepair) {
	Reference<LegacyVehicle*> vehicle=new LegacyVehicle(1500,350.5f);
	vehicle->notifyLoadFromDatabase();
	EXPECT_EQ(25000,vehicle->getMaxCondition());
	EXPECT_FLOAT_EQ(350.5f,vehicle->impl->rawDamage());
	EXPECT_FALSE(vehicle->isDisabled());
	EXPECT_EQ(300,vehicle->getHAM(0)); // No unrelated HAM rewrite.
	EXPECT_EQ(String("1"),vehicle->getLuaStringData(VluVehicleLegacyDurability::MARKER));
}

TEST(VluVehicleLegacyDurability, EveryLowerHullCeilingGetsTheFloor) {
	for (int health : {1,1000,1500,3000,10000,24999}) {
		Reference<LegacyVehicle*> vehicle=new LegacyVehicle(health,0);
		vehicle->notifyLoadFromDatabase();
		EXPECT_EQ(25000,vehicle->getMaxCondition());
		EXPECT_FLOAT_EQ(0,vehicle->getConditionDamage());
	}
}

TEST(VluVehicleLegacyDurability, HigherValuesAndWalkersNeverReduced) {
	for (int health : {25000,50000,1000000,1250000}) {
		Reference<LegacyVehicle*> vehicle=new LegacyVehicle(health,500);
		vehicle->notifyLoadFromDatabase();
		EXPECT_EQ(health,vehicle->getMaxCondition());
		EXPECT_FLOAT_EQ(500,vehicle->getConditionDamage());
	}
}

TEST(VluVehicleLegacyDurability, LegacyWalkerUsesOriginalHullForExistingMigration) {
	for (bool disabled : {false,true}) {
		Reference<LegacyVehicle*> walker=new LegacyVehicle(1500,disabled?1500:300,disabled);
		walker->setServerObjectCRC(STRING_HASHCODE("object/mobile/vehicle/walker_at_st.iff"));
		walker->notifyLoadFromDatabase();
		EXPECT_EQ(1000000,walker->getMaxCondition());
		EXPECT_FLOAT_EQ(disabled?1000000:200000,walker->getConditionDamage());
		EXPECT_EQ(disabled,walker->isDisabled());
		VluWalkerDurability::reconcile(walker);
		EXPECT_FLOAT_EQ(disabled?1000000:200000,walker->getConditionDamage());
	}
}

TEST(VluVehicleLegacyDurability, DestroyedAndDisabledHullsStayDestroyedAndDisabled) {
	for (float damage : {1500.f,2000.f,30000.f}) {
		Reference<LegacyVehicle*> vehicle=new LegacyVehicle(1500,damage,true);
		vehicle->notifyLoadFromDatabase();
		EXPECT_EQ(25000,vehicle->getMaxCondition());
		EXPECT_FLOAT_EQ(damage<25000?25000:damage,vehicle->getConditionDamage());
		EXPECT_TRUE(vehicle->isDisabled());
		EXPECT_TRUE(vehicle->isDestroyed());
	}
	Reference<LegacyVehicle*> flagOnly=new LegacyVehicle(1500,20,true);
	flagOnly->notifyLoadFromDatabase();
	EXPECT_TRUE(flagOnly->isDisabled());
	EXPECT_FLOAT_EQ(20,flagOnly->getConditionDamage());
}

TEST(VluVehicleLegacyDurability, InvalidDamageNotSilentlyRepaired) {
	Reference<LegacyVehicle*> vehicle=new LegacyVehicle(1500,std::numeric_limits<float>::infinity(),true);
	vehicle->notifyLoadFromDatabase();
	EXPECT_EQ(25000,vehicle->getMaxCondition());
	EXPECT_TRUE(std::isinf(vehicle->impl->rawDamage()));
	EXPECT_TRUE(vehicle->isDisabled());
}

TEST(VluVehicleLegacyDurability, CreatureMountAndOrdinaryItemsExcluded) {
	Reference<CreatureObject*> pet=new CreatureObject();
	pet->setMaxCondition(1500,false);
	EXPECT_FALSE(VluVehicleLegacyDurability::reconcileVehicle(pet));
	VluVehicleLegacyDurability::markNew(pet);
	EXPECT_EQ(1500,pet->getMaxCondition());
	EXPECT_TRUE(pet->getLuaStringData(VluVehicleLegacyDurability::MARKER).isEmpty());
	Reference<TangibleObject*> item=new TangibleObject(); int health=1500;
	EXPECT_FALSE(VluVehicleLegacyDurability::reconcileDeed(item,health));
	EXPECT_EQ(1500,health);
	VluVehicleLegacyDurability::markNew(nullptr);
	EXPECT_FALSE(VluVehicleLegacyDurability::reconcileVehicle(nullptr));
}

TEST(VluVehicleLegacyDurability, ExistingUnusedDeedActualLoadAndHigherValue) {
	for (int health : {0,1500,24000,25000,50000,1000000}) {
		Reference<LegacyDeed*> deed=new LegacyDeed(); deed->impl->health(health);
		deed->setConditionDamage(125,false);
		deed->notifyLoadFromDatabase();
		EXPECT_EQ(health<25000?25000:health,deed->impl->health());
		EXPECT_FLOAT_EQ(125,deed->getConditionDamage());
	}
}

TEST(VluVehicleLegacyDurability, FreshCraftQualitySurvivesSaveReload) {
	Reference<LegacyDeed*> deed=new LegacyDeed();
	VluVehicleLegacyDurability::markNew(deed);
	CraftingValues values;
	values.addExperimentalProperty("exp_durability","hit_points",1000,25000,0,false,ValuesMap::LINEARCOMBINE);
	values.setCurrentValue("hit_points",12500);
	deed->updateCraftingValues(&values,true);
	Reference<LegacyDeed*> restored=new LegacyDeed();
	roundTrip(deed.get(),restored.get(),5);
	restored->notifyLoadFromDatabase();
	EXPECT_EQ(12500,restored->impl->health());
}

TEST(VluVehicleLegacyDurability, FreshUnpackedMountQualitySurvivesSaveReload) {
	Reference<LegacyVehicle*> vehicle=new LegacyVehicle(18000,500);
	VluVehicleLegacyDurability::markNew(vehicle);
	Reference<LegacyVehicle*> restored=new LegacyVehicle();
	roundTrip(vehicle.get(),restored.get(),4);
	restored->notifyLoadFromDatabase();
	EXPECT_EQ(18000,restored->getMaxCondition());
	EXPECT_FLOAT_EQ(500,restored->getConditionDamage());
}

TEST(VluVehicleLegacyDurability, OldSerializedDeedWithoutMarkerUpgradesOnce) {
	Reference<LegacyDeed*> deed=new LegacyDeed(); deed->impl->health(1700);
	Reference<LegacyDeed*> restored=new LegacyDeed();
	roundTrip(deed.get(),restored.get(),5);
	EXPECT_EQ(1700,restored->impl->health());
	restored->notifyLoadFromDatabase();
	EXPECT_EQ(25000,restored->impl->health());
	Reference<LegacyDeed*> again=new LegacyDeed();
	roundTrip(restored.get(),again.get(),5);
	again->notifyLoadFromDatabase();
	EXPECT_EQ(25000,again->impl->health());
	EXPECT_FALSE(again->getLuaStringData(VluVehicleLegacyDurability::MARKER).isEmpty());
}

TEST(VluVehicleLegacyDurability, OldSerializedVehicleKeepsWearAcrossRepeatedReloads) {
	Reference<LegacyVehicle*> vehicle=new LegacyVehicle(1500,350.5f);
	Reference<LegacyVehicle*> restored=new LegacyVehicle();
	roundTrip(vehicle.get(),restored.get(),4);
	restored->notifyLoadFromDatabase();
	EXPECT_EQ(25000,restored->getMaxCondition());
	EXPECT_FLOAT_EQ(350.5f,restored->impl->rawDamage());
	restored->setConditionDamage(550.5f,false);
	Reference<LegacyVehicle*> again=new LegacyVehicle();
	roundTrip(restored.get(),again.get(),4);
	again->notifyLoadFromDatabase();
	EXPECT_EQ(25000,again->getMaxCondition());
	EXPECT_FLOAT_EQ(550.5f,again->impl->rawDamage());
}

TEST(VluVehicleLegacyDurability, DisabledFlagAndDamageSurviveSerializedReload) {
	Reference<LegacyVehicle*> vehicle=new LegacyVehicle(1500,1500,true);
	vehicle->notifyLoadFromDatabase();
	Reference<LegacyVehicle*> restored=new LegacyVehicle();
	roundTrip(vehicle.get(),restored.get(),4);
	restored->notifyLoadFromDatabase();
	EXPECT_TRUE(restored->isDisabled());
	EXPECT_TRUE(restored->isDestroyed());
	EXPECT_FLOAT_EQ(25000,restored->getConditionDamage());
}
