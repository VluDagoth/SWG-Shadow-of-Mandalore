#include "gtest/gtest.h"
#include "server/zone/objects/creature/commands/VluBeastmasterPolicy.h"
#include "server/zone/objects/creature/commands/VluPikemanPolicy.h"
#include <limits>

TEST(VluBeastmaster, TrainingBudgetAndCostsAreBounded) {
    using namespace VluBeastmasterPolicy;
    int ranks[6]={1,0,0,0,0,0};
    EXPECT_TRUE(validTraining(ranks,0));
    ranks[1]=1;EXPECT_FALSE(validTraining(ranks,0));
    EXPECT_TRUE(validTraining(ranks,500));
    ranks[2]=1;EXPECT_FALSE(validTraining(ranks,500));
    EXPECT_TRUE(validTraining(ranks,2500));
    ranks[3]=-1;EXPECT_FALSE(validTraining(ranks,2500));
    ranks[3]=4;EXPECT_FALSE(validTraining(ranks,2500));
    EXPECT_EQ(105,commandCost(150,3));
    EXPECT_EQ(105,commandCost(150,999));
    EXPECT_EQ(150,commandCost(150,-99));
}
TEST(VluBeastmaster, DoctrinesNeverExpandControlOrPetCapacity) {
    using namespace VluBeastmasterPolicy;
    EXPECT_TRUE(doctrineEligible(ALPHA,1,70,70,70,3));
    EXPECT_FALSE(doctrineEligible(ALPHA,2,70,70,35,3));
    EXPECT_FALSE(doctrineEligible(ALPHA,1,71,70,71,3));
    EXPECT_TRUE(doctrineEligible(PACK,2,70,70,35,3));
    EXPECT_TRUE(doctrineEligible(PACK,3,60,70,20,3));
    EXPECT_FALSE(doctrineEligible(PACK,3,60,70,20,2));
    EXPECT_FALSE(doctrineEligible(PACK,2,70,70,36,3));
    EXPECT_FALSE(doctrineEligible(PACK,4,60,70,15,5));
    EXPECT_FALSE(doctrineEligible(99,1,70,70,70,3));
}
TEST(VluBeastmaster, RendIsCappedAndRetainsImmunityWithSeparatePvpTuning) {
    using namespace VluBeastmasterPolicy;
    EXPECT_FLOAT_EQ(100.f,rendResistance(100.f,3,false));
    EXPECT_FLOAT_EQ(0.f,rendResistance(0.f,3,false));
    EXPECT_FLOAT_EQ(-1.f,rendResistance(-1.f,3,false));
    EXPECT_FLOAT_EQ(70.5f,rendResistance(75.f,3,true));
    EXPECT_FLOAT_EQ(68.25f,rendResistance(75.f,3,false));
    EXPECT_FLOAT_EQ(rendResistance(75.f,3,true),rendResistance(75.f,999,true));
    EXPECT_FLOAT_EQ(75.f,rendResistance(75.f,-1,true));
}

TEST(VluBeastmaster, BondProgressIsBoundedAndPreservesExistingPets) {
    using namespace VluBeastmasterPolicy;
    EXPECT_EQ(1,bondLevel(0)); EXPECT_EQ(2,bondLevel(150)); EXPECT_EQ(5,bondLevel(2500));
    EXPECT_EQ(2500,addBond(2495,100000)); EXPECT_EQ(0,addBond(-10,-10));
    EXPECT_EQ(1,commandSlots(0)); EXPECT_EQ(2,commandSlots(500)); EXPECT_EQ(3,commandSlots(2500));
    EXPECT_FALSE(validRole(0)); EXPECT_FALSE(validRole(6)); EXPECT_TRUE(validRole(SUPPORT));
}
TEST(VluBeastmaster, GuardianTransferCannotKillPetOrExceedBudget) {
    using namespace VluBeastmasterPolicy;
    EXPECT_EQ(2500,interception(100000,150000,10000));
    EXPECT_EQ(99,interception(100000,100,10000));
    EXPECT_EQ(50,interception(100000,150000,50));
    EXPECT_EQ(0,interception(-1,150000,10000));
    EXPECT_EQ(0,interception(100000,1,10000));
}
TEST(VluBeastmaster, RecoveryAndProgressRejectAbuse) {
    using namespace VluBeastmasterPolicy;
    EXPECT_EQ(100,recovery(100,150000,false));
    EXPECT_EQ(30000,recovery(1000000,150000,true));
    EXPECT_FALSE(eligibleProgress(true,true,false,350,70,true,true));
    EXPECT_FALSE(eligibleProgress(true,true,true,1,70,true,true));
    EXPECT_FALSE(eligibleProgress(false,true,true,350,70,true,true));
    EXPECT_FALSE(eligibleProgress(true,true,true,350,70,true,false));
    EXPECT_TRUE(eligibleProgress(true,true,true,350,70,true,true));
}
TEST(VluPikeman, StancesAndMomentumHaveBoundedDistinctTradeoffs) {
    using namespace VluPikemanPolicy;
    EXPECT_LT(incoming(PHALANX,false),1.f); EXPECT_GT(incoming(REAVER,false),1.f);
    EXPECT_GT(outgoing(REAVER,0,false,false),1.f);
    EXPECT_LT(outgoing(PURSUER,0,false,false),1.f);
    EXPECT_EQ(5,momentum(5,true)); EXPECT_EQ(2,momentum(0,true));
    EXPECT_FLOAT_EQ(outgoing(REAVER,5,true,true),outgoing(REAVER,500,true,true));
}
TEST(VluPikeman, PlayerControlDiminishesAndBossesNeverReceiveHardControl) {
    using namespace VluPikemanPolicy;
    EXPECT_EQ(4,controlSeconds(true,0,false)); EXPECT_EQ(2,controlSeconds(true,1,false));
    EXPECT_EQ(0,controlSeconds(true,2,false)); EXPECT_EQ(0,controlSeconds(false,0,true));
    EXPECT_EQ(6,controlSeconds(false,0,false));
}
TEST(VluPikeman, MovementRejectsWallsRootsInteriorsAndInvalidCoordinates) {
    using namespace VluPikemanPolicy;
    EXPECT_TRUE(validMove(4,1,true,true,true,true));
    EXPECT_FALSE(validMove(7,1,true,true,true,true));
    EXPECT_FALSE(validMove(4,2,true,true,true,true));
    EXPECT_FALSE(validMove(4,1,false,true,true,true));
    EXPECT_FALSE(validMove(4,1,true,false,true,true));
    EXPECT_FALSE(validMove(4,1,true,true,false,true));
    EXPECT_FALSE(validMove(4,1,true,true,true,false));
    EXPECT_FALSE(validMove(std::numeric_limits<float>::quiet_NaN(),1,true,true,true,true));
}
