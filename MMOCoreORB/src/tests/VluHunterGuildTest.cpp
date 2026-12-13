#include "gtest/gtest.h"
#include "server/zone/objects/creature/commands/VluHunterCommand.h"
#include "server/zone/objects/creature/LuaCreatureObject.h"
#include <vector>
namespace {
class HunterSkill: public Skill {
public: HunterSkill(const String& n) {skillName=n;}
};
class HunterGhostImpl: public PlayerObjectImplementation {
public:
    HunterGhostImpl():PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
    void attach(DistributedObjectStub* s) {_setStub(s);onlineStatus=PlayerObject::ONLINE;characterBitmask=0;}
};
class HunterGhost: public PlayerObject {
public:
    HunterGhost():PlayerObject(DummyConstructorParameter::instance()) {
        auto i=new HunterGhostImpl();_setImplementation(i);i->attach(this);
    }
};
class HunterPlayerImpl: public CreatureObjectImplementation {
public:
    void attach(DistributedObjectStub* s,PlayerObject* g,bool jedi) {
        _setStub(s);slottedObjects.put("ghost",g);skillList.add(new HunterSkill("combat_bountyhunter_master"),nullptr);
        if (jedi) {
            skillList.add(new HunterSkill("force_discipline_light_saber_master"),nullptr);
            skillList.add(new HunterSkill("force_title_jedi_rank_03"),nullptr);
        }
    }
    bool isPlayerCreature() override {return true;}
};
class HunterPlayer: public CreatureObject {
public:
    HunterPlayer(PlayerObject* g,bool jedi):CreatureObject(DummyConstructorParameter::instance()) {
        auto i=new HunterPlayerImpl();_setImplementation(i);i->attach(this,g,jedi);
    }
};
struct Fixture {
    HunterGhost* g=new HunterGhost();HunterPlayer* p;
    Fixture(bool jedi=false):p(new HunterPlayer(g,jedi)) {
        static auto* kept=new std::vector<Reference<SceneObject*>>();kept->push_back(g);kept->push_back(p);
    }
};
}
TEST(VluHunterGuild, RankAndSlotCaps) {
    using namespace VluHunterPolicy;
    EXPECT_EQ(0,rank(-1));EXPECT_EQ(1,rank(0));EXPECT_EQ(1,rank(249));
    EXPECT_EQ(2,rank(250));EXPECT_EQ(3,rank(1000));EXPECT_EQ(4,rank(2500));EXPECT_EQ(5,rank(5000));
    EXPECT_EQ(2,slots(1));EXPECT_EQ(3,slots(2));EXPECT_EQ(4,slots(5));
    EXPECT_EQ(0,rank(10001));EXPECT_EQ(0,slots(0));EXPECT_EQ(0,slots(6));
    EXPECT_EQ(-1,reputation(-1,15));EXPECT_EQ(-1,reputation(10,101));EXPECT_EQ(10000,reputation(9990,100));
}
TEST(VluHunterGuild, AnalysisDecaysAndCannotTransferTargets) {
    using namespace VluHunterPolicy;
    EXPECT_EQ(100,analysis(100,1000,1001,true));
    EXPECT_EQ(75,analysis(100,1000,1015,true));
    EXPECT_EQ(0,analysis(100,1000,1031,true));
    EXPECT_EQ(0,analysis(100,1000,1001,false));
    EXPECT_EQ(0,analysis(100,1000,999,true));
}
TEST(VluHunterGuild, PenetrationPreservesImmunityAndRemainsPartial) {
    using namespace VluHunterPolicy;
    EXPECT_FLOAT_EQ(100,penetration(100,100,true));
    EXPECT_FLOAT_EQ(0,penetration(0,100,true));
    EXPECT_NEAR(52.5,penetration(75,100,true),.001);
    EXPECT_NEAR(67.5,penetration(75,0,false),.001);
}
TEST(VluHunterGuild, ShieldBudgetAndExecutionThresholdAreBounded) {
    using namespace VluHunterPolicy;
    EXPECT_EQ(0,shield(-1,100));EXPECT_EQ(50,shield(100,1000));EXPECT_EQ(25,shield(1000,25));
    EXPECT_FALSE(execution(0,100,100));EXPECT_FALSE(execution(36,100,100));
    EXPECT_FALSE(execution(35,100,99));EXPECT_TRUE(execution(35,100,100));EXPECT_FALSE(execution(1,0,100));
}
TEST(VluHunterGuild, MasterEntryDefaultsAndExplicitClearedSlots) {
    Fixture f;
    EXPECT_TRUE(VluHunterCombat::trained(f.p));
    EXPECT_EQ(1,VluHunterCombat::rank(f.p));
    EXPECT_TRUE(VluHunterCombat::equipped(f.p,1));EXPECT_TRUE(VluHunterCombat::equipped(f.p,5));
    EXPECT_FALSE(VluHunterCombat::equipped(f.p,7));
    VluHunterCombat::save(f.p,"slot1",0);
    EXPECT_FALSE(VluHunterCombat::equipped(f.p,1));
    VluHunterCombat::save(f.p,"rep",5000);VluHunterCombat::save(f.p,"slot4",7);
    EXPECT_TRUE(VluHunterCombat::equipped(f.p,7));
}
TEST(VluHunterGuild, JediMasterHunterQualifiesAndCorruptRecordsFailClosed) {
    Fixture jedi(true);EXPECT_TRUE(VluHunterCombat::trained(jedi.p));
    EXPECT_EQ(1,VluHunterCombat::rank(jedi.p));EXPECT_EQ(0,VluHunterCombat::defense(jedi.p));
    Fixture f;f.g->setScreenPlayData("VluHunterGuild","rep","broken");
    EXPECT_EQ(0,VluHunterCombat::rank(f.p));EXPECT_FALSE(VluHunterCombat::equipped(f.p,1));
    EXPECT_FALSE(VluHunterCombat::trained(nullptr));
}
TEST(VluHunterGuild, DetachedCommandsAndUnmarkedTargetsFailClosed) {
    Fixture f;
    EXPECT_FALSE(VluHunterCombat::quarry(f.p,f.p));EXPECT_EQ(0,VluHunterCombat::accuracy(f.p,nullptr));
    EXPECT_EQ(100,VluHunterCombat::absorb(f.p,100));
    for(const char* name: {"huntersdossier","targetanalysis","breachshot","neuraldisruptor","concussionrocket",
        "capturecable","countermeasureburst","adaptiveshield","executionprotocol"}) {
        VluHunterCommand command(name,nullptr);EXPECT_NE(0,command.doQueueCommand(f.p,0,""));
    }
}
TEST(VluHunterGuild, ModulesRequireUnlockAndSingleSelection) {
    Fixture f;
    VluHunterCombat::save(f.p,"module",1);
    EXPECT_FALSE(VluHunterCombat::module(f.p,1));
    VluHunterCombat::save(f.p,"unlockModule1",1);
    VluHunterCombat::save(f.p,"unlockModule2",1);
    EXPECT_TRUE(VluHunterCombat::module(f.p,1));
    EXPECT_FALSE(VluHunterCombat::module(f.p,2));
    VluHunterCombat::save(f.p,"module",2);
    EXPECT_FALSE(VluHunterCombat::module(f.p,1));
    EXPECT_TRUE(VluHunterCombat::module(f.p,2));
    EXPECT_FALSE(VluHunterCombat::module(f.p,0));
    EXPECT_FALSE(VluHunterCombat::module(f.p,4));
    EXPECT_FALSE(VluHunterCombat::armorSet(f.p));
    EXPECT_FALSE(VluHunterCombat::trackingUpgrade(f.p));
    VluHunterCombat::save(f.p,"unlockTracking",1);
    EXPECT_TRUE(VluHunterCombat::trackingUpgrade(f.p));
    Fixture jedi(true);
    VluHunterCombat::save(jedi.p,"unlockTracking",1);
    EXPECT_TRUE(VluHunterCombat::trackingUpgrade(jedi.p));
}
TEST(VluHunterGuild, EnforcerDefenseAppliesToAllMastersWhoSelectIt) {
    Fixture f,jedi(true);
    EXPECT_EQ(0,VluHunterCombat::defense(f.p));
    VluHunterCombat::save(f.p,"specialization",2);
    VluHunterCombat::save(jedi.p,"specialization",2);
    EXPECT_EQ(20,VluHunterCombat::defense(f.p));
    EXPECT_EQ(20,VluHunterCombat::defense(jedi.p));
    VluHunterCombat::save(f.p,"specialization",99);
    EXPECT_EQ(0,VluHunterCombat::defense(f.p));
}
TEST(VluHunterGuild, ActualPvpAwardRejectsSameAccountAndRepeatedVictimsAndCapsDailyAwards) {
    Fixture hunter,victim,alt;
    hunter.g->setAccountID(10);victim.g->setAccountID(10);
    VluHunterCombat::awardPvp(hunter.p,victim.p);
    EXPECT_EQ(0,VluHunterCombat::value(hunter.p,"rep"));
    victim.g->setAccountID(20);alt.g->setAccountID(20);
    VluHunterCombat::awardPvp(hunter.p,victim.p);
    EXPECT_EQ(15,VluHunterCombat::value(hunter.p,"rep"));
    VluHunterCombat::awardPvp(hunter.p,victim.p);
    VluHunterCombat::awardPvp(hunter.p,alt.p);
    EXPECT_EQ(15,VluHunterCombat::value(hunter.p,"rep"));
    EXPECT_GT(VluHunterCombat::value(hunter.p,"pvpAccount:20"),std::time(nullptr)+6*86400);
    victim.g->setAccountID(21);VluHunterCombat::awardPvp(hunter.p,victim.p);
    victim.g->setAccountID(22);VluHunterCombat::awardPvp(hunter.p,victim.p);
    victim.g->setAccountID(23);VluHunterCombat::awardPvp(hunter.p,victim.p);
    EXPECT_EQ(45,VluHunterCombat::value(hunter.p,"rep"));
    EXPECT_EQ(3,VluHunterCombat::value(hunter.p,"pvpCount"));
    VluHunterCombat::save(hunter.p,"pvpDay",std::time(nullptr)/86400-1);
    VluHunterCombat::awardPvp(hunter.p,victim.p);
    EXPECT_EQ(60,VluHunterCombat::value(hunter.p,"rep"));
    EXPECT_EQ(1,VluHunterCombat::value(hunter.p,"pvpCount"));
    hunter.g->setScreenPlayData("VluHunterGuild","rep","10001");
    EXPECT_FALSE(VluHunterCombat::trained(hunter.p));
}
TEST(VluHunterGuild, ActualLuaServiceCaptureAndTrackingBindingsFailClosed) {
    Fixture f;
    Lua lua;lua.init();Luna<LuaCreatureObject>::Register(lua.getLuaState());
    lua_pushlightuserdata(lua.getLuaState(),f.p);lua_setglobal(lua.getLuaState(),"actor");
    EXPECT_TRUE(lua.runString("local p=LuaCreatureObject(actor); "
        "assert(not p:canUseHunterGuild()); "
        "assert(not p:canCaptureHunterQuarry(nil)); assert(not p:canCaptureHunterQuarry(actor)); "
        "assert(not p:trackHunterQuarry(nil)); assert(not p:trackHunterQuarry(actor))"));
}
