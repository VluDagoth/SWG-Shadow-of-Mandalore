#include "gtest/gtest.h"
#include "server/zone/managers/loot/VluVehicleLootPolicy.h"
#include "server/zone/objects/tangible/deed/vehicle/VehicleDeed.h"
#include "templates/tangible/VehicleDeedTemplate.h"
#include <cstdlib>

namespace {
class DurabilityDeedImpl : public VehicleDeedImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	int health() const { return hitPoints; }
	void restoreHealth(int value) { hitPoints = value; }
	int restoreHealthField(ObjectInputStream* stream) {
		// Decode the actual generated persisted field, without attempting to
		// resolve unrelated zone references in this deliberately serverless test.
		const int count = stream->readShort();
		int restored = 0;
		for (int i = 0; i < count; ++i) {
			const uint32 key = stream->readInt();
			const uint32 size = stream->readInt();
			const int end = stream->getOffset() + size;
			if (key == 0x11c2fd9f && readObjectMember(stream, key)) ++restored;
			stream->setOffset(end);
		}
		return restored;
	}
};
class DurabilityDeed : public VehicleDeed {
public:
	DurabilityDeedImpl* impl;
	DurabilityDeed() : VehicleDeed(DummyConstructorParameter::instance()) {
		impl = new DurabilityDeedImpl(); _setImplementation(impl); impl->attach(this);
		initializeContainerObjectsMap();
	}
};
void healthProperty(CraftingValues& values, float value) {
	values.addExperimentalProperty("exp_durability", "hit_points", 1000, 25000, 0, false, ValuesMap::LINEARCOMBINE);
	values.setCurrentValue("hit_points", value);
}
}

TEST(VluVehicleDurability, FreshFixedStatDeedsRetainTwentyFiveThousand) {
	Reference<DurabilityDeed*> deed = new DurabilityDeed();
	EXPECT_EQ(25000, deed->impl->health());
	CraftingValues empty;
	VluVehicleLootPolicy::prepare(true, &empty);
	deed->updateCraftingValues(&empty, true);
	EXPECT_EQ(25000, deed->impl->health());
	EXPECT_FALSE(empty.hasProperty("hit_points"));
}

TEST(VluVehicleDurability, LootFloorPreservesEveryHigherRoll) {
	for (int value : {0, 1000, 1500, 2500, 10000, 24999, 25000, 50000, 1000000}) {
		Reference<DurabilityDeed*> deed = new DurabilityDeed();
		CraftingValues values; healthProperty(values, value);
		VluVehicleLootPolicy::prepare(deed->isVehicleDeedObject(), &values);
		deed->updateCraftingValues(&values, true);
		EXPECT_EQ(value < 25000 ? 25000 : value, deed->impl->health());
		VluVehicleLootPolicy::prepare(true, &values);
		deed->updateCraftingValues(&values, true);
		EXPECT_EQ(value < 25000 ? 25000 : value, deed->impl->health());
	}
}

TEST(VluVehicleDurability, CraftingStillUsesTheActualExperimentedResult) {
	Reference<DurabilityDeed*> deed = new DurabilityDeed();
	CraftingValues values;
	healthProperty(values, 12500);
	deed->updateCraftingValues(&values, true);
	EXPECT_EQ(12500, deed->impl->health());
	values.setCurrentValue("hit_points", 24000);
	deed->updateCraftingValues(&values, false);
	EXPECT_EQ(24000, deed->impl->health());
}

TEST(VluVehicleDurability, NonVehicleLootAndOtherPropertiesAreUnchanged) {
	CraftingValues values; healthProperty(values, 1500);
	values.addExperimentalProperty("other", "hitpoints", 1, 100, 0, false, ValuesMap::LINEARCOMBINE);
	values.setCurrentValue("hitpoints", 75);
	VluVehicleLootPolicy::prepare(false, &values);
	EXPECT_FLOAT_EQ(1500, values.getCurrentValue("hit_points"));
	VluVehicleLootPolicy::prepare(true, &values);
	EXPECT_FLOAT_EQ(75, values.getCurrentValue("hitpoints"));
	VluVehicleLootPolicy::prepare(true, nullptr);
}

TEST(VluVehicleDurability, ExistingSavedDeedsAreNotMigratedOrRepaired) {
	Reference<DurabilityDeed*> deed = new DurabilityDeed();
	deed->impl->restoreHealth(1700); // persisted field overwrites constructor default
	ObjectOutputStream saved; deed->writeObject(&saved);
	Reference<DurabilityDeed*> restored = new DurabilityDeed();
	ObjectInputStream input(saved.getBuffer(), saved.size());
	ASSERT_EQ(1, restored->impl->restoreHealthField(&input));
	EXPECT_EQ(1700, restored->impl->health());
	CraftingValues empty;
	restored->updateCraftingValues(&empty, true);
	EXPECT_EQ(1700, restored->impl->health());
}

TEST(VluVehicleDurability, NativeTemplateReadRaisesOnlyLowHealthCeilings) {
	Lua lua; lua.init();
	ASSERT_TRUE(lua.runString(R"(
		vehicleDurabilityRow = {controlDeviceObjectTemplate='object/intangible/vehicle/jetpack_pcd.iff',
		 generatedObjectTemplate='object/mobile/vehicle/jetpack.iff',
		 experimentalSubGroupTitles={'hit_points','hitpoints','speed'},
		 experimentalMin={1000,10,1}, experimentalMax={2500,100,20}}
	)"));
	auto row = lua.getGlobalObject("vehicleDurabilityRow");
	VehicleDeedTemplate data; data.readObject(&row); row.pop();
	ASSERT_EQ(3, data.getExperimentalMax()->size());
	EXPECT_FLOAT_EQ(25000, data.getExperimentalMax()->get(0));
	EXPECT_FLOAT_EQ(100, data.getExperimentalMax()->get(1));
	EXPECT_FLOAT_EQ(20, data.getExperimentalMax()->get(2));
	EXPECT_FLOAT_EQ(1000, data.getExperimentalMin()->get(0));
	ASSERT_TRUE(lua.runString("vehicleDurabilityRow.experimentalMax[1]=1000000"));
	row = lua.getGlobalObject("vehicleDurabilityRow");
	data.readObject(&row); row.pop();
	EXPECT_FLOAT_EQ(1000000, data.getExperimentalMax()->get(0));
}

TEST(VluVehicleDurability, RegisteredVehicleCatalogueUsesNativeTemplateAndDeedPath) {
	const char* path = std::getenv("VLU_VEHICLE_DURABILITY_FIXTURE");
	ASSERT_NE(nullptr, path) << "Run the active Lua catalogue audit first";
	Lua lua; lua.init(); ASSERT_TRUE(lua.runFile(path));
	auto rows = lua.getGlobalObject("vehicleDurabilityRows");
	ASSERT_GE(rows.getTableSize(), 40);
	for (int i = 1; i <= rows.getTableSize(); ++i) {
		auto row = rows.getObjectAt(i);
		SCOPED_TRACE(row.getStringField("id").toCharArray());
		VehicleDeedTemplate data; data.readObject(&row);
		auto maxima = row.getObjectField("experimentalMax");
		for (int n = 0; n < data.getExperimentalSubGroupTitles()->size(); ++n) {
			if (data.getExperimentalSubGroupTitles()->get(n) != "hit_points") continue;
			const float previous = maxima.getFloatAt(n + 1);
			EXPECT_FLOAT_EQ(previous < 25000 ? 25000 : previous, data.getExperimentalMax()->get(n));
		}
		maxima.pop();
		Reference<DurabilityDeed*> deed = new DurabilityDeed();
		CraftingValues values; healthProperty(values, 1500);
		VluVehicleLootPolicy::prepare(deed->isVehicleDeedObject(), &values);
		deed->updateCraftingValues(&values, true);
		EXPECT_EQ(25000, deed->impl->health());
		row.pop();
	}
	rows.pop();
}
