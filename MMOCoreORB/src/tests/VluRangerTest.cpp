#include "gtest/gtest.h"
#include "server/zone/objects/creature/commands/VluRangerTrapPolicy.h"
#include "server/zone/objects/creature/commands/VluRangerCommand.h"
#include "server/zone/objects/creature/LuaCreatureObject.h"
#include "server/zone/objects/player/sui/callbacks/RangerTrackResultSuiCallback.h"

TEST(VluRanger, MasterTrapHasExactlyEightySuccessfulRolls) {
    for (float defenseChance : {0.0f, 20.0f, 80.0f, 100.0f}) {
        int hits=0;
        for (int roll=0;roll<100;++roll) hits+=VluRangerTrapPolicy::hit(roll,defenseChance,true);
        EXPECT_EQ(80,hits);
    }
    EXPECT_FALSE(VluRangerTrapPolicy::hit(80,100,true));
    EXPECT_TRUE(VluRangerTrapPolicy::hit(79,0,true));
}
TEST(VluRanger, NonMasterKeepsSkillChanceAndInvalidRollsFail) {
    EXPECT_FALSE(VluRangerTrapPolicy::hit(0,0,false));
    EXPECT_TRUE(VluRangerTrapPolicy::hit(99,100,false));
    EXPECT_FALSE(VluRangerTrapPolicy::hit(-1,100,true));
    EXPECT_FALSE(VluRangerTrapPolicy::hit(100,100,true));
}
TEST(VluRanger, PlayerDamageTriplesWithoutChangingNpcAttackers) {
    EXPECT_EQ(900,VluRangerTrapPolicy::damage(300,true));
    EXPECT_EQ(300,VluRangerTrapPolicy::damage(300,false));
    EXPECT_EQ(0,VluRangerTrapPolicy::damage(-1,true));
    EXPECT_GT(VluRangerTrapPolicy::damage(std::numeric_limits<int>::max(),true),0);
}
TEST(VluRanger, PvpControlDurationIsBounded) {
    EXPECT_EQ(8,VluRangerTrapPolicy::duration(60,true));
    EXPECT_EQ(60,VluRangerTrapPolicy::duration(60,false));
    EXPECT_EQ(5,VluRangerTrapPolicy::duration(5,true));
}
TEST(VluRanger, CommandsRequirePlayerAndCorrectProfession) {
    Reference<CreatureObject*> npc=new CreatureObject();
    for (const char* name : {"rangerambush","huntersfocus","wildernessrecovery","expeditionjournal"}) {
        VluRangerCommand command(name,nullptr);
        EXPECT_EQ(int(QueueCommand::GENERALERROR),command.doQueueCommand(nullptr,0,""));
        EXPECT_EQ(int(QueueCommand::GENERALERROR),command.doQueueCommand(npc,0,""));
    }
    EXPECT_TRUE(VluRangerCommand::required("unknown").isEmpty());
}
TEST(VluRanger, LuaServicesRejectDetachedActorsAndInvalidRewards) {
    Lua lua; lua.init(); Luna<LuaCreatureObject>::Register(lua.getLuaState());
    Reference<CreatureObject*> actor=new CreatureObject();
    lua_pushlightuserdata(lua.getLuaState(),actor.get());lua_setglobal(lua.getLuaState(),"actor");
    EXPECT_TRUE(lua.runString("local p=LuaCreatureObject(actor); assert(not p:canUseRangerService()); "
        "assert(not p:grantRangerLoot('vlu_ranger_tendon_reward')); "
        "assert(not p:grantRangerLoot('unapproved')); assert(not p:grantRangerLoot({}))"));
}
TEST(VluRanger, TrackingCallbackRejectsAbsentActorOrMenu) {
    RangerTrackResultSuiCallback callback(nullptr,0);
    callback.run(nullptr,nullptr,0,nullptr);
    Reference<CreatureObject*> actor=new CreatureObject();
    callback.run(actor,nullptr,0,nullptr);
    callback.run(actor,nullptr,1,nullptr);
}
