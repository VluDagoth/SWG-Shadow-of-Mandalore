#include "gtest/gtest.h"
#include "engine/engine.h"
#include "server/zone/objects/mission/MissionObject.h"
#include "server/zone/objects/mission/ForceAscendantMissionPlacement.h"
#include <set>

using namespace ForceAscendantMissionPlacement;

TEST(MissionDirectionTest, NewDestroyMissionEncounterFloorPreservesOlderOffers) {
    EXPECT_FLOAT_EQ(750.f,MINIMUM_ENCOUNTER_DISTANCE);
    EXPECT_FLOAT_EQ(900.f,MINIMUM_OFFER_DISTANCE);
    EXPECT_TRUE(usesNewEncounterDistance(900,0,0,0));
    EXPECT_FALSE(usesNewEncounterDistance(700,0,0,0));
    EXPECT_TRUE(meetsEncounterDistance(750,0,0,0));
    EXPECT_FALSE(meetsEncounterDistance(749,0,0,0));
    EXPECT_TRUE(meetsEncounterDistance(900-150,0,0,0));
    EXPECT_TRUE(meetsEncounterDistance(1000-200,0,0,0));
}

TEST(MissionDirectionTest, AllEightCompassChoicesUseWorldAxes) {
    struct Case { float choice,x,y; };
    const Case cases[]={{360,0,1},{45,-1,1},{90,-1,0},{135,-1,-1},
        {180,0,-1},{225,1,-1},{270,1,0},{315,1,1}};
    for (const auto& c : cases) {
        EXPECT_TRUE(inDirection(150+c.x*500,-700+c.y*500,150,-700,c.choice));
        EXPECT_FALSE(inDirection(150-c.x*500,-700-c.y*500,150,-700,c.choice));
        EXPECT_TRUE(selectedDirection(c.choice));
    }
    EXPECT_FALSE(selectedDirection(0));
}

TEST(MissionDirectionTest, SectorBoundariesAndInvalidDataFailClosed) {
    EXPECT_TRUE(inDirection(207.10f,500,0,0,360));
    EXPECT_FALSE(inDirection(207.12f,500,0,0,360));
    EXPECT_TRUE(inDirection(-207.10f,500,0,0,360));
    EXPECT_FALSE(inDirection(-207.12f,500,0,0,360));
    EXPECT_FALSE(inDirection(0,0,0,0,360));
    EXPECT_FALSE(inDirection(NAN,500,0,0,360));
    EXPECT_FALSE(inDirection(0,500,0,0,1));
    EXPECT_FALSE(inDirection(0,500,0,0,INFINITY));
    EXPECT_TRUE(inDirection(0,-500,0,0,0));
}

TEST(MissionDirectionTest, BlockedSectorNeverFallsBackToOtherDirections) {
    for (float choice : {45.f,90.f,135.f,180.f,225.f,270.f,315.f,360.f}) {
        float x=123,y=456; int validSectorChecks=0;
        bool found=searchRings(0,0,directionHeading(choice),{500,600,750,1000,1250,1500,2000},
            [&](float nx,float ny) {
                if (!inDirection(nx,ny,0,0,choice)) return false;
                ++validSectorChecks;
                return false; // All in-sector terrain blocked; other directions would be clear.
            },x,y);
        EXPECT_FALSE(found); EXPECT_EQ(21,validSectorChecks);
        EXPECT_FLOAT_EQ(123,x); EXPECT_FLOAT_EQ(456,y);
    }
    float x=0,y=0;
    ASSERT_TRUE(searchRings(0,0,directionHeading(360),{500,600,750},[&](float nx,float ny) {
        return inDirection(nx,ny,0,0,360) && ny>700;
    },x,y));
    EXPECT_NEAR(0,x,0.001); EXPECT_NEAR(750,y,0.001);
}

TEST(MissionDirectionTest, OffersRemainInSectorWithSpacingAndBoundedWork) {
    for (float choice : {45.f,90.f,135.f,180.f,225.f,270.f,315.f,360.f}) {
        OfferSearch page; int count=0;
        for (int i=0;i<24;++i) {
            float x=0,y=0;
            if (!searchRings(100,-200,directionHeading(choice),{500,600,750,1000,1250,1500,2000},
                [&](float nx,float ny) {
                    if (!inDirection(nx,ny,100,-200,choice)) return false;
                    return page.validate(nx,ny,100,6,[] {return true;});
                },x,y)) continue;
            EXPECT_TRUE(inDirection(x,y,100,-200,choice)); page.accept(x,y); ++count;
        }
        EXPECT_GE(count,6); EXPECT_LE(count,21); EXPECT_GE(page.remaining,0);
    }
}

TEST(MissionDirectionTest, EveryRelocationUsesOriginalTerminalNotCurrentPlayerOrWaypoint) {
    for (float choice : {45.f,90.f,135.f,180.f,225.f,270.f,315.f,360.f}) {
        const float heading=directionHeading(choice);
        const float anchorX=100+500*std::cos(heading),anchorY=-200+500*std::sin(heading);
        int checked=0;
        auto valid=[&](float x,float y) {
            if (!inDirection(x,y,100,-200,choice) || !within(x,y,anchorX,anchorY,MAX_RELOCATION)) return false;
            ++checked; return false;
        };
        float x=0,y=0;
        EXPECT_FALSE(searchRings(anchorX,anchorY,heading,{0,35,75,110,150},valid,x,y));
        EXPECT_FALSE(searchRings(anchorX,anchorY,heading,{0,150,300,500,750,1000,1250,1500},valid,x,y));
        EXPECT_GT(checked,0);
        // Old 1500m relocation could cross the terminal and land behind it.
        EXPECT_FALSE(inDirection(100-100*std::cos(heading),-200-100*std::sin(heading),100,-200,choice));
        EXPECT_TRUE(within(100-100*std::cos(heading),-200-100*std::sin(heading),anchorX,anchorY,MAX_RELOCATION));
    }
}

TEST(MissionDirectionTest, AnyDirectionPreservesCompleteOriginalSearchTrace) {
    std::vector<std::pair<float,float>> before,after;
    float x=0,y=0;
    searchRings(20,-70,1.2f,{500,600,750},[&](float nx,float ny) {before.emplace_back(nx,ny);return false;},x,y);
    searchRings(20,-70,1.2f,{500,600,750},[&](float nx,float ny) {
        if (!inDirection(nx,ny,20,-70,0)) return false;
        after.emplace_back(nx,ny);return false;
    },x,y);
    EXPECT_EQ(before,after); EXPECT_EQ(48u,after.size());
}

namespace {
class DirectionImplementation : public MissionObjectImplementation {
public:
    using MissionObjectImplementation::readObjectMember;
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class DirectionMission : public MissionObject {
public:
    DirectionImplementation* implementation;
    DirectionMission() : MissionObject(DummyConstructorParameter::instance()) {
        implementation=new DirectionImplementation();
        _setImplementation(implementation); implementation->attach(this);
        initializeContainerObjectsMap();
    }
};
}

TEST(MissionDirectionTest, SnapshotUsesGeneratedPersistentWriterAndNamedReader) {
    ManagedReference<DirectionMission*> source=new DirectionMission();
    ManagedReference<DirectionMission*> loaded=new DirectionMission();
    Locker lock(source); Locker other(loaded);
    EXPECT_FLOAT_EQ(0,loaded->getPlacementDirection()); // Historical object with absent fields.
    source->setPlacementDirection(360,123,-456);
    ObjectOutputStream output(500);
    static_cast<ManagedObject*>(source.get())->writeObject(&output);
    output.reset(); ObjectInputStream input; output.copy(&input,0); input.reset();
    std::set<uint32> expected={String("MissionObject.placementDirection").hashCode(),
        String("MissionObject.placementOriginX").hashCode(),String("MissionObject.placementOriginY").hashCode()};
    uint16 fields=input.readShort(); int found=0;
    for (int i=0;i<fields;++i) {
        uint32 name=input.readInt(),size=input.readInt(); int start=input.getOffset();
        if (expected.erase(name)) { ASSERT_TRUE(loaded->implementation->readObjectMember(&input,name)); ++found; }
        input.setOffset(start+size);
    }
    EXPECT_EQ(3,found);
    // Full transient initialization requires a registered ZoneProcessServer.
    // Its no-reset invariant is source-reviewed; this test exercises the real
    // persistent writer/reader without substituting a fake server runtime.
    EXPECT_FLOAT_EQ(360,loaded->getPlacementDirection());
    EXPECT_FLOAT_EQ(123,loaded->getPlacementOriginX()); EXPECT_FLOAT_EQ(-456,loaded->getPlacementOriginY());
    loaded->setStartPosition(900,1000,false);
    EXPECT_FLOAT_EQ(123,loaded->getPlacementOriginX()); EXPECT_FLOAT_EQ(360,loaded->getPlacementDirection());
}

TEST(MissionDirectionTest, ReusedOffersAndOtherMissionTypesClearOldSnapshot) {
    ManagedReference<DirectionMission*> mission=new DirectionMission(); Locker lock(mission);
    const uint32 types[]={0u,MissionTypes::DELIVER,MissionTypes::RECON,MissionTypes::BOUNTY};
    for (uint32 type : types) {
        mission->setPlacementDirection(360,100,200);
        mission->setTypeCRC(type,false);
        EXPECT_FLOAT_EQ(0,mission->getPlacementDirection());
        EXPECT_FLOAT_EQ(0,mission->getPlacementOriginX()); EXPECT_FLOAT_EQ(0,mission->getPlacementOriginY());
    }
    mission->setPlacementDirection(270,100,200);
    mission->setTypeCRC(MissionTypes::DESTROY,false);
    EXPECT_FLOAT_EQ(270,mission->getPlacementDirection());
    mission->setPlacementDirection(0,500,600);
    EXPECT_FLOAT_EQ(0,mission->getPlacementDirection());
}
