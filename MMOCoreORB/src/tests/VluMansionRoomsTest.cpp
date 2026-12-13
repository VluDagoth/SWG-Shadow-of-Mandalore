#include "gtest/gtest.h"
#include "server/zone/managers/faction/VluMansionRooms.h"
#include <vector>

namespace {
class RoomBuildingImpl : public BuildingObjectImplementation {
public:
    void attach(DistributedObjectStub* stub,const char* path) { _setStub(stub);serverObjectCRC=String(path).hashCode(); }
};
class RoomBuilding : public BuildingObject {
public:
    explicit RoomBuilding(const char* path) : BuildingObject(DummyConstructorParameter::instance()) {
        auto impl=new RoomBuildingImpl();_setImplementation(impl);impl->attach(this,path);
    }
};
class RoomCellImpl : public CellObjectImplementation {
public:
    void attach(DistributedObjectStub* stub,SceneObject* building,int number) {
        _setStub(stub);parent=building;setCellNumber(number);
    }
};
class RoomCell : public CellObject {
public:
    RoomCell(SceneObject* building,int number) : CellObject(DummyConstructorParameter::instance()) {
        auto impl=new RoomCellImpl();_setImplementation(impl);impl->attach(this,building,number);
    }
};
SceneObject* fixture(const char* path,int number) {
    static auto* retained=new std::vector<Reference<SceneObject*>>();
    auto building=new RoomBuilding(path);auto cell=new RoomCell(building,number);
    retained->emplace_back(building);retained->emplace_back(cell);return cell;
}
}

TEST(VluMansionRooms, OnlyRecognizedEarnedTiersOpenRestrictedRooms) {
    EXPECT_TRUE(VluMansionRooms::allowsTier(0,""));
    for(const char* invalid:{"", "0", "3", "admin", "10", "-1"}) {
        EXPECT_FALSE(VluMansionRooms::allowsTier(1,invalid));
        EXPECT_FALSE(VluMansionRooms::allowsTier(2,invalid));
    }
    EXPECT_TRUE(VluMansionRooms::allowsTier(1,"1"));
    EXPECT_FALSE(VluMansionRooms::allowsTier(2,"1"));
    EXPECT_TRUE(VluMansionRooms::allowsTier(1,"2"));
    EXPECT_TRUE(VluMansionRooms::allowsTier(2,"2"));
    EXPECT_FALSE(VluMansionRooms::allowsTier(3,"2"));
    EXPECT_EQ(0,VluMansionRooms::requiredTier(nullptr));
    EXPECT_TRUE(VluMansionRooms::allows(nullptr,nullptr));
}
TEST(VluMansionRooms, OnlyTwoCellsInExactNpcMansionAreRestricted) {
    const char* mansion="object/building/player/vlu_black_sun_mansion.iff";
    for(int cell=1;cell<=14;++cell) {
        EXPECT_EQ(cell==11 ? 1 : (cell==13 ? 2 : 0),VluMansionRooms::requiredTier(fixture(mansion,cell)));
        EXPECT_EQ(0,VluMansionRooms::requiredTier(fixture("object/building/player/player_house_naboo_large_style_01.iff",cell)));
    }
}
