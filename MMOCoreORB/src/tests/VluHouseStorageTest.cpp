#include "gtest/gtest.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/tangible/terminal/guild/GuildTerminal.h"
#include "templates/building/SharedBuildingObjectTemplate.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/scene/TransferErrorCode.h"

namespace {
class StorageTemplate : public SharedBuildingObjectTemplate {
public:
	StorageTemplate(const char* path, int lots, bool civic = false, bool commercial = false) {
		setFullTemplateString(path);
		lotSize = lots;
		cityMaintenanceBase = civic ? 100 : 0;
		baseMaintenanceRate = 10;
		cityRankRequired = commercial ? 2 : 0;
	}
};
class StorageBuildingImpl : public BuildingObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void useTemplate(SharedObjectTemplate* value) { templateObject = value; }
	void makeStatic() { staticObject = true; }
	void addGuildTerminal(GuildTerminal* value) { childObjects.add(value); }
};
class StorageBuilding : public BuildingObject {
public:
	StorageBuildingImpl* impl;
	StorageBuilding() : BuildingObject(DummyConstructorParameter::instance()) {
		impl = new StorageBuildingImpl(); _setImplementation(impl); impl->attach(this);
		initializeContainerObjectsMap();
	}
};
class StorageCellImpl : public CellObjectImplementation {
public:
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
	void restoreParent(BuildingObject* building) { parent = building; }
};
class StorageCell : public CellObject {
public:
	StorageCellImpl* impl;
	StorageCell() : CellObject(DummyConstructorParameter::instance()) {
		impl = new StorageCellImpl(); _setImplementation(impl); impl->attach(this);
		initializeContainerObjectsMap();
	}
};
const char* house = "object/building/player/player_house_tatooine_small_style_01.iff";
}

TEST(VluHouseStorage, AllLotSizesAndCustomHousesHaveFifteenHundred) {
	for (const char* path : {house, "object/building/player/player_house_naboo_large_style_01.iff",
		"object/building/player/yt1300_house.iff", "object/building/player/yt1300.iff",
		"object/building/player/ns_hut.iff", "object/building/player/atat_house.iff",
		"object/building/player/generic_large_window_s01.iff", "object/building/player/sorosub.iff"}) {
		for (int lots : {0, 1, 2, 3, 5, 10, 20, 255}) {
			Reference<StorageTemplate*> data = new StorageTemplate(path, lots);
			Reference<StorageBuilding*> building = new StorageBuilding();
			building->impl->useTemplate(data);
			EXPECT_EQ(1500u, building->getMaximumNumberOfPlayerItems());
			EXPECT_EQ(lots, data->getLotSize());
		}
	}
}

TEST(VluHouseStorage, GuildHallLimitDoesNotRequireLoadedChildrenOrMembership) {
	for (const char* name : {"corellia_style_01", "generic_style_01", "naboo_style_01", "tatooine_style_01", "tatooine_style_02"}) {
		const String path = String("object/building/player/player_guildhall_") + name + ".iff";
		Reference<StorageTemplate*> data = new StorageTemplate(path.toCharArray(), 5);
		Reference<StorageBuilding*> building = new StorageBuilding();
		building->impl->useTemplate(data);
		EXPECT_FALSE(building->isGuildHall()); // children not yet restored
		EXPECT_EQ(2500u, building->getMaximumNumberOfPlayerItems());
	}
	Reference<StorageTemplate*> data = new StorageTemplate("object/building/player/vlu_custom_hall.iff", 2);
	Reference<StorageBuilding*> building = new StorageBuilding();
	building->impl->useTemplate(data);
	Reference<GuildTerminal*> terminal = new GuildTerminal();
	building->impl->addGuildTerminal(terminal);
	EXPECT_TRUE(building->isGuildHall());
	EXPECT_EQ(2500u, building->getMaximumNumberOfPlayerItems());
}

TEST(VluHouseStorage, RepeatedQueriesPreserveSerializedBuildingState) {
	Reference<StorageTemplate*> data = new StorageTemplate(house, 2);
	Reference<StorageBuilding*> building = new StorageBuilding();
	building->impl->useTemplate(data);
	building->setServerObjectCRC(String(house).hashCode());
	ObjectOutputStream before, after;
	building->writeObject(&before);
	for (int i = 0; i < 20; ++i) EXPECT_EQ(1500u, building->getMaximumNumberOfPlayerItems());
	building->writeObject(&after);
	ASSERT_EQ(before.size(), after.size());
	EXPECT_EQ(0, memcmp(before.getBuffer(), after.getBuffer(), before.size()));
	// Existing objects use the current template policy: no placement-time
	// capacity field, owner flag, migration marker or redeeding is required.
	Reference<StorageTemplate*> refreshed = new StorageTemplate(house, 5);
	building->impl->useTemplate(refreshed);
	EXPECT_EQ(1500u, building->getMaximumNumberOfPlayerItems());
}

TEST(VluHouseStorage, ExcludedStructuresKeepTheirExistingLimits) {
	for (const char* path : {"object/building/player/player_merchant_tent_style_01.iff",
		"object/building/player/construction_structure.iff",
		"object/building/player/construction/construction_player_house_tatooine_small_style_01.iff",
		"object/building/faction_perk/vlu_rebel_base.iff", "object/building/general/tatooine_house.iff"}) {
		for (int lots : {0, 2, 5, 30}) {
			Reference<StorageTemplate*> data = new StorageTemplate(path, lots);
			Reference<StorageBuilding*> building = new StorageBuilding();
			building->impl->useTemplate(data);
			EXPECT_EQ(uint32(lots == 0 ? 5000 : Math::min(5000, lots * 250)), building->getMaximumNumberOfPlayerItems());
		}
	}
	Reference<StorageBuilding*> building = new StorageBuilding();
	EXPECT_EQ(0u, building->getMaximumNumberOfPlayerItems());
	Reference<StorageTemplate*> civic = new StorageTemplate(house, 2, true);
	building->impl->useTemplate(civic);
	EXPECT_EQ(1500u, building->getMaximumNumberOfPlayerItems());
	Reference<StorageTemplate*> commercial = new StorageTemplate(house, 2, false, true);
	building->impl->useTemplate(commercial);
	EXPECT_EQ(1500u, building->getMaximumNumberOfPlayerItems());
	Reference<StorageTemplate*> ordinary = new StorageTemplate(house, 2);
	building->impl->useTemplate(ordinary); building->impl->makeStatic();
	EXPECT_EQ(500u, building->getMaximumNumberOfPlayerItems());
}

TEST(VluHouseStorage, CityServicesIncludeExistingCivicCommercialAndZeroLotBuildings) {
	for (const char* service : {"cantina", "theater", "hospital", "cityhall", "cloning", "bank", "shuttleport"}) {
		for (const char* planet : {"corellia", "naboo", "tatooine"}) {
			const String path = String("object/building/player/city/") + service + "_" + planet + ".iff";
			for (int lots : {0, 2, 5}) {
				Reference<StorageTemplate*> data = new StorageTemplate(path.toCharArray(), lots, true, true);
				Reference<StorageBuilding*> building = new StorageBuilding();
				building->impl->useTemplate(data);
				ObjectOutputStream before, after;
				building->writeObject(&before);
				EXPECT_EQ(1500u, building->getMaximumNumberOfPlayerItems());
				building->writeObject(&after);
				ASSERT_EQ(before.size(), after.size());
				EXPECT_EQ(0, memcmp(before.getBuffer(), after.getBuffer(), before.size()));
				building->impl->makeStatic();
				EXPECT_EQ(250u, building->getMaximumNumberOfPlayerItems());
			}
		}
	}
	Reference<StorageTemplate*> garage = new StorageTemplate("object/building/player/player_garage_tatooine_style_01.iff", 0);
	Reference<StorageBuilding*> building = new StorageBuilding();
	building->impl->useTemplate(garage);
	EXPECT_EQ(1500u, building->getMaximumNumberOfPlayerItems());
}

TEST(VluHouseStorage, AlreadyStoredItemsSurviveAtAndAboveTheNewLimit) {
	for (const char* path : {house, "object/building/player/player_guildhall_tatooine_style_01.iff",
		"object/building/player/city/cantina_tatooine.iff", "object/building/player/city/cityhall_naboo.iff"}) {
		Reference<StorageTemplate*> data = new StorageTemplate(path, 5);
		Reference<StorageBuilding*> building = new StorageBuilding();
		building->impl->useTemplate(data);
		Reference<StorageCell*> cell = new StorageCell();
		cell->impl->restoreParent(building);
		building->addCell(cell, 1);
		const int limit = building->getMaximumNumberOfPlayerItems();
		// Seed a restored container map directly, without placement or world/DB
		// callbacks. Query the real item counter and real cell admission path.
		for (int i = 0; i < limit; ++i) {
			Reference<TangibleObject*> item = new TangibleObject();
			cell->putInContainer(item, i + 1);
		}
		EXPECT_EQ(limit, building->getCurrentNumberOfPlayerItems());
		Reference<TangibleObject*> extra = new TangibleObject();
		String error;
		EXPECT_EQ(int(TransferErrorCode::TOOMANYITEMSINHOUSE), cell->canAddObject(extra, -1, error));
		cell->putInContainer(extra, limit + 1); // pre-existing over-cap contents
		EXPECT_EQ(limit + 1, building->getCurrentNumberOfPlayerItems());
		EXPECT_EQ(uint32(limit), building->getMaximumNumberOfPlayerItems());
		EXPECT_EQ(limit + 1, cell->getContainerObjectsSize());
		EXPECT_EQ(int(TransferErrorCode::TOOMANYITEMSINHOUSE), cell->canAddObject(extra, -1, error));
		EXPECT_EQ(limit + 1, building->getCurrentNumberOfPlayerItems());
		cell->impl->restoreParent(nullptr);
	}
}
