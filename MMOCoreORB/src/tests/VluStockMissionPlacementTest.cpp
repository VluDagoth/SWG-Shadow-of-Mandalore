#include "gtest/gtest.h"
#include "engine/engine.h"
#include "server/zone/objects/mission/ForceAscendantMissionSite.h"
#include "server/zone/objects/mission/DestroyMissionObjective.h"

using namespace ForceAscendantMissionPlacement;

TEST(VluStockMissionPlacement, ReportedTargetsRemainOrdinaryLairs) {
    for (const char* target : {"corellia_sharnaff_lair_neutral_large_boss_01",
            "corellia_giant_gubbur_lair_neutral_medium"}) {
        EXPECT_FALSE(ForceAscendantMissionSite::scenario(target));
        EXPECT_FALSE(ForceAscendantMissionSite::eliteKrayt(target));
        EXPECT_EQ(0,ForceAscendantFieldMission::kind(target));
        EXPECT_FLOAT_EQ(35.f,ForceAscendantMissionSite::clearance(target,35.f));
    }
}

TEST(VluStockMissionPlacement, CityEdgeFallbackFindsSixSafeSitesInSelectedSector) {
    // Synthetic obstruction, not a claim to reproduce Valmor's exact coordinate.
    for (float choice : {0.f,45.f,90.f,135.f,180.f,225.f,270.f,315.f,360.f}) {
        OfferSearch page;
        for (int mission=0;mission<6;++mission) {
            float x=0,y=0;
            ASSERT_TRUE(searchOffers(100,-200,directionHeading(choice),true,[&](float nx,float ny) {
                return inDirection(nx,ny,100,-200,choice) &&
                    page.validate(nx,ny,35,-1,[&] {
                        return std::hypot(nx-100,ny+200)>1300; // Old 900-1200m candidates all blocked.
                    });
            },x,y)) << choice << ':' << mission;
            page.accept(x,y);
            EXPECT_TRUE(inDirection(x,y,100,-200,choice));
            EXPECT_GE(std::hypot(x-100,y+200),1300);
            float actualX=0,actualY=0;
            ASSERT_TRUE(searchLairSite(x,y,x,y,directionHeading(choice),
                [](float,float) { return true; },actualX,actualY));
            EXPECT_FLOAT_EQ(x,actualX); EXPECT_FLOAT_EQ(y,actualY);
        }
        EXPECT_GT(page.remaining,0);
    }
}

TEST(VluStockMissionPlacement, BlockedLocalCircleRelocatesWithoutBreakingSafetyConstraints) {
    for (float choice : {45.f,90.f,135.f,180.f,225.f,270.f,315.f,360.f}) {
        const float heading=directionHeading(choice);
        const float ax=1000*std::cos(heading),ay=1000*std::sin(heading);
        float x=0,y=0;
        ASSERT_TRUE(searchLairSite(ax,ay,ax,ay,heading,[&](float nx,float ny) {
            return inDirection(nx,ny,0,0,choice) && meetsEncounterDistance(nx,ny,0,0) &&
                !within(nx,ny,ax,ay,210); // All former 150/200m activation candidates fail.
        },x,y));
        EXPECT_GT(std::hypot(x-ax,y-ay),210);
        EXPECT_TRUE(within(x,y,ax,ay,MAX_RELOCATION));
        EXPECT_TRUE(inDirection(x,y,0,0,choice));
        EXPECT_TRUE(meetsEncounterDistance(x,y,0,0));
    }
}

TEST(VluStockMissionPlacement, CompletelyBlockedSearchIsBoundedAndDoesNotInventCoordinates) {
    int checks=0; float x=123,y=456;
    EXPECT_FALSE(searchLairSite(0,1000,0,1000,0,[&](float,float) {++checks;return false;},x,y));
    EXPECT_LE(checks,178);
    EXPECT_FLOAT_EQ(123,x); EXPECT_FLOAT_EQ(456,y);
    // The exact same accepted waypoint works after a temporary obstruction clears.
    ASSERT_TRUE(searchLairSite(0,1000,0,1000,0,[](float,float) {return true;},x,y));
    EXPECT_FLOAT_EQ(0,x); EXPECT_FLOAT_EQ(1000,y);
}

TEST(VluStockMissionPlacement, RepeatedRelocationsStayAnchoredAndKeepNewMissionDistanceFloor) {
    float x=0,y=0;
    const float originalX=0,originalY=1000;
    ASSERT_TRUE(usesNewEncounterDistance(originalX,originalY,0,0));
    // A previous relocation to 800m must not turn a new contract into a grandfathered one.
    ASSERT_TRUE(searchLairSite(0,800,originalX,originalY,directionHeading(180),[&](float nx,float ny) {
        return inDirection(nx,ny,0,0,360) && meetsEncounterDistance(nx,ny,0,0) && ny<800;
    },x,y));
    EXPECT_GE(std::hypot(x,y),750);
    EXPECT_TRUE(within(x,y,originalX,originalY,MAX_RELOCATION));
    EXPECT_FALSE(usesNewEncounterDistance(0,600,0,0)); // Older accepted missions remain grandfathered.
    int checks=0;
    EXPECT_FALSE(searchLairSite(0,2450,originalX,originalY,0,[&](float nx,float ny) {
        ++checks; EXPECT_TRUE(within(nx,ny,originalX,originalY,MAX_RELOCATION)); return false;
    },x,y));
    EXPECT_GT(checks,0); EXPECT_LE(checks,178);
}

TEST(VluStockMissionPlacement, PageBudgetAndStockCacheCannotBypassFacilityExitChecks) {
    OfferSearch page; int calls=0;
    EXPECT_TRUE(page.validate(0,1000,35,-1,[&] {++calls;return true;}));
    EXPECT_FALSE(page.validate(0,1000,35,0,[&] {++calls;return false;}));
    EXPECT_EQ(2,calls);
    for (int i=0;i<1000;++i)
        page.validate(i,1200,35,-1,[&] {++calls;return false;});
    EXPECT_EQ(OFFER_CHECK_BUDGET,calls);
    EXPECT_EQ(0,page.remaining); EXPECT_TRUE(page.exhausted);
}

namespace {
class StockObjectiveImplementation : public DestroyMissionObjectiveImplementation {
public:
    StockObjectiveImplementation() : DestroyMissionObjectiveImplementation(static_cast<MissionObject*>(nullptr)) {}
    void attach(DistributedObjectStub* stub) { _setStub(stub); }
    void prepare() {
        lairTemplate="corellia_sharnaff_lair_neutral_large_boss_01";
        fieldPhase=-1; scenarioSpawnReserved=false;
        placementEpoch=10; placementRetryPending=true; activated=false;
    }
    uint64 epoch() const {return placementEpoch;}
    bool pending() const {return placementRetryPending;}
};
class StockObjective : public DestroyMissionObjective {
public:
    StockObjectiveImplementation* implementation;
    StockObjective() : DestroyMissionObjective(DummyConstructorParameter::instance()) {
        implementation=new StockObjectiveImplementation();
        _setImplementation(implementation); implementation->attach(this); implementation->prepare();
    }
};
}

TEST(VluStockMissionPlacement, StaleRetryDoesNotClearNewActivationPendingFlag) {
    ManagedReference<StockObjective*> objective=new StockObjective();
    objective->retryPlacement(9);
    EXPECT_EQ(10u,objective->implementation->epoch());
    EXPECT_TRUE(objective->implementation->pending());
    objective->retryPlacement(10); // Inactive/missing owner: exits without scheduling or touching a world.
    EXPECT_FALSE(objective->implementation->pending());
}

TEST(VluStockMissionPlacement, AbortInvalidatesOrdinaryLairRetries) {
    ManagedReference<StockObjective*> objective=new StockObjective();
    objective->abort();
    EXPECT_EQ(11u,objective->implementation->epoch());
    EXPECT_FALSE(objective->implementation->pending());
}

TEST(VluStockMissionPlacement, DeactivationInvalidatesOrdinaryLairRetries) {
    ManagedReference<StockObjective*> objective=new StockObjective();
    objective->deactivate();
    EXPECT_EQ(11u,objective->implementation->epoch());
    EXPECT_FALSE(objective->implementation->pending());
}
