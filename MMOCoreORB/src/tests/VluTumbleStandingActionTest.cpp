#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "templates/params/creature/CreatureAttribute.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/buffs/StateBuff.h"
#include "server/zone/objects/creature/commands/QueueCommand.h"
#include "server/zone/objects/creature/commands/TumbleToStandingCommand.h"

namespace {
// Test native cost helper and real denial paths. Unchanged animation/buff
// success requires world services and is not claimed by this scratch fixture.
class CostImpl : public CreatureObjectImplementation {
public:
    bool player; int damageCalls = 0;
    explicit CostImpl(bool value) : player(value) {}
    void attach(DistributedObjectStub* stub, int action, int quickness) {
        _setStub(stub);
        for (int i=0; i<9; ++i) {
            baseHAM.add(5000); maxHamList.add(5000); hamList.add(5000); wounds.add(0);
        }
        hamList.set(CreatureAttribute::ACTION, action, nullptr);
        hamList.set(CreatureAttribute::QUICKNESS, quickness, nullptr);
        posture = CreaturePosture::PRONE; locomotion = 0; stateBitmask = 0;
    }
    bool isPlayerCreature() override { return player; }
    int inflictDamage(TangibleObject*, int, float, bool, bool, bool) override {
        ++damageCalls; return 0;
    }
    void dizzy() { stateBitmask = CreatureState::DIZZY; }
    void motion(int value) { locomotion = value; }
    void delayAttack() { cooldownTimerMap->updateToCurrentAndAddMili("nextAttackDelay", 60000); }
};
class CostCreature : public CreatureObject {
public:
    CostImpl* impl;
    CostCreature(int action, int quickness=300, bool player=true)
        : CreatureObject(DummyConstructorParameter::instance()) {
        impl=new CostImpl(player); _setImplementation(impl); impl->attach(this,action,quickness);
    }
};
class CostCommand : public TumbleToStandingCommand {
public:
    CostCommand() : TumbleToStandingCommand("tumbletostanding",nullptr) {}
    using TumbleToStandingCommand::drainRemainingAction;
};
}

TEST(VluTumbleStandingAction, FullPartialAndSinglePointPoolsDrainExactlyToZero) {
    CostCommand command;
    for (int action : {5000,3217,100,1}) {
        Reference<CostCreature*> player=new CostCreature(action);
        ASSERT_EQ(int(QueueCommand::SUCCESS),command.drainRemainingAction(player));
        EXPECT_EQ(0,player->getHAM(CreatureAttribute::ACTION));
        EXPECT_EQ(5000,player->getMaxHAM(CreatureAttribute::ACTION));
        EXPECT_EQ(5000,player->getHAM(CreatureAttribute::HEALTH));
        EXPECT_EQ(5000,player->getHAM(CreatureAttribute::MIND));
        EXPECT_EQ(0,player->impl->damageCalls);
        EXPECT_FALSE(player->isIncapacitated()); EXPECT_FALSE(player->isDead());
    }
}
TEST(VluTumbleStandingAction, QuicknessDoesNotDiscountPlayerDrain) {
    CostCommand command;
    for (int quickness : {1,300,1500,5000}) {
        Reference<CostCreature*> player=new CostCreature(1234,quickness);
        ASSERT_EQ(int(QueueCommand::SUCCESS),command.drainRemainingAction(player));
        EXPECT_EQ(0,player->getHAM(CreatureAttribute::ACTION));
    }
}
TEST(VluTumbleStandingAction, EmptyAndNegativePoolsFailWithoutMutation) {
    CostCommand command;
    for (int action : {0,-1}) {
        Reference<CostCreature*> player=new CostCreature(action);
        EXPECT_EQ(int(QueueCommand::INSUFFICIENTHAM),command.drainRemainingAction(player));
        EXPECT_EQ(action,player->getHAM(CreatureAttribute::ACTION));
        EXPECT_EQ(0,player->impl->damageCalls);
    }
}
TEST(VluTumbleStandingAction, ImmediateReuseFailsAndRegeneratedPoolIsDrained) {
    CostCommand command; Reference<CostCreature*> player=new CostCreature(1000);
    ASSERT_EQ(int(QueueCommand::SUCCESS),command.drainRemainingAction(player));
    EXPECT_EQ(int(QueueCommand::INSUFFICIENTHAM),command.drainRemainingAction(player));
    player->healDamage(player,CreatureAttribute::ACTION,17,false);
    ASSERT_EQ(17,player->getHAM(CreatureAttribute::ACTION));
    ASSERT_EQ(int(QueueCommand::SUCCESS),command.drainRemainingAction(player));
    EXPECT_EQ(0,player->getHAM(CreatureAttribute::ACTION));
}
TEST(VluTumbleStandingAction, InvalidStateRemainsFree) {
    Reference<CostCreature*> player=new CostCreature(4321); player->impl->dizzy();
    CostCommand command; command.setStateMask(CreatureState::DIZZY);
    EXPECT_EQ(int(QueueCommand::INVALIDSTATE),command.doQueueCommand(player,0,""));
    EXPECT_EQ(4321,player->getHAM(CreatureAttribute::ACTION));
}
TEST(VluTumbleStandingAction, InvalidLocomotionRemainsFree) {
    Reference<CostCreature*> player=new CostCreature(4321); player->impl->motion(4);
    CostCommand command; command.setInvalidLocomotions("4,");
    EXPECT_EQ(int(QueueCommand::INVALIDLOCOMOTION),command.doQueueCommand(player,0,""));
    EXPECT_EQ(4321,player->getHAM(CreatureAttribute::ACTION));
}
TEST(VluTumbleStandingAction, AttackAndPostureDelayDenialsRemainFree) {
    for (bool attack : {false,true}) {
        Reference<CostCreature*> player=new CostCreature(4321);
        if(attack)player->impl->delayAttack(); else player->updatePostureChangeDelay(60000);
        CostCommand command;
        EXPECT_EQ(int(QueueCommand::GENERALERROR),command.doQueueCommand(player,0,""));
        EXPECT_EQ(4321,player->getHAM(CreatureAttribute::ACTION));
    }
}
TEST(VluTumbleStandingAction, DizzyStateDoesNotDiscountDrain) {
    Reference<CostCreature*> player=new CostCreature(50); player->impl->dizzy();
    CostCommand command;
    ASSERT_EQ(int(QueueCommand::SUCCESS),command.drainRemainingAction(player));
    EXPECT_EQ(0,player->getHAM(CreatureAttribute::ACTION)); EXPECT_TRUE(player->isDizzied());
}
TEST(VluTumbleStandingAction, ActualEmptyCommandFailsBeforeWorldOrBuffAccess) {
    Reference<CostCreature*> player=new CostCreature(0); CostCommand command;
    EXPECT_EQ(int(QueueCommand::INSUFFICIENTHAM),command.doQueueCommand(player,0,""));
    EXPECT_EQ(0,player->getHAM(CreatureAttribute::ACTION));
    EXPECT_FALSE(player->hasState(CreatureState::TUMBLING));
}
TEST(VluTumbleStandingAction, NpcAffordabilityRuleRemainsUnchanged) {
    for(int quickness : {300,900}) {
        Reference<CostCreature*> npc=new CostCreature(1,quickness,false); CostCommand command;
        EXPECT_EQ(int(QueueCommand::INSUFFICIENTHAM),command.doQueueCommand(npc,0,""));
        EXPECT_EQ(1,npc->getHAM(CreatureAttribute::ACTION)); EXPECT_EQ(0,npc->impl->damageCalls);
    }
}
