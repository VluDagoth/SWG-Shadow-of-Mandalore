#include "gtest/gtest.h"
#include <cmath>
#include <set>
#include "engine/engine.h"
#include "server/zone/objects/mission/VluJediMasterAssault.h"
#include "server/zone/objects/mission/ForceAscendantMissionSite.h"
#include "server/zone/objects/mission/DestroyMissionObjective.h"
#include "server/zone/managers/loot/VluAssaultLootPolicy.h"
#include "server/zone/managers/frs/EarnedFrsRewardPolicy.h"
#include "server/zone/managers/director/DirectorManager.h"

TEST(VluMasterAssaultTest, NativeTerrainBindingRejectsPlanetStrings) {
    auto* state=luaL_newstate();ASSERT_NE(nullptr,state);
    lua_pushstring(state,"tatooine");lua_pushnumber(state,100);lua_pushnumber(state,200);
    EXPECT_EQ(0,DirectorManager::getTerrainHeight(state));
    EXPECT_EQ(3,lua_gettop(state));
    lua_settop(state,0);lua_pushnil(state);lua_pushnumber(state,100);lua_pushnumber(state,200);
    EXPECT_EQ(0,DirectorManager::getTerrainHeight(state));
    EXPECT_EQ(3,lua_gettop(state));lua_close(state);
}

TEST(VluMasterAssaultTest, ExactContractsUseNativeLargeBunkerDemolition) {
    for (const auto& entry:VluJediMasterAssault::definitions) {
        EXPECT_EQ(&entry,VluJediMasterAssault::find(entry.contract));
        EXPECT_STREQ(entry.contract,VluJediMasterAssault::featured(entry.dark,2));
        EXPECT_STREQ("",VluJediMasterAssault::featured(entry.dark,0));
        EXPECT_STREQ("",VluJediMasterAssault::featured(entry.dark,1));
        EXPECT_STREQ("",VluJediMasterAssault::featured(entry.dark,3));
        EXPECT_EQ(500000,VluJediMasterAssault::CREDIT_REWARD);
        EXPECT_EQ(nullptr,VluJediMasterAssault::find(std::string(entry.contract)+"_other"));
        EXPECT_TRUE(ForceAscendantMissionSite::scenario(entry.contract));
        EXPECT_TRUE(ForceAscendantMissionSite::requiresLevelGround(entry.contract));
        EXPECT_EQ(0,ForceAscendantFieldMission::kind(entry.contract));
        EXPECT_FLOAT_EQ(entry.dark ? 50.f:100.f,ForceAscendantMissionSite::clearance(entry.contract,10.f));
        ManagedReference<DestroyMissionObjective*> objective=new DestroyMissionObjective(static_cast<MissionObject*>(nullptr));
        Locker locker(objective);
        objective->setLairTemplateToSpawn(entry.contract);
        EXPECT_TRUE(objective->isForceAscendantDestroyScenario());
        EXPECT_FALSE(objective->hasActiveOrReservedForceAscendantScenario());
    }
}

TEST(VluMasterAssaultTest, FifteenMastersAndRandomCommanderHaveSeparateRoomSlots) {
    using namespace VluJediMasterAssault;
    std::set<std::string> bosses;
    for (const auto& entry:definitions) {
        const auto& slots=points(entry);
        for (int choice=0;choice<3;++choice) {
            for (int i=0;i<MASTER_COUNT;++i) EXPECT_STREQ(entry.master,mobile(entry,i,choice));
            EXPECT_STREQ(entry.bosses[choice],mobile(entry,MASTER_COUNT,choice));
            EXPECT_TRUE(isBoss(entry.bosses[choice]));
            EXPECT_FALSE(isBoss(std::string(entry.bosses[choice])+"_pet"));
            EXPECT_TRUE(bosses.insert(entry.bosses[choice]).second);
        }
        for (int i=0;i<DEFENDER_COUNT;++i) {
            EXPECT_GT(slots[i].cell,0);EXPECT_LE(slots[i].cell,entry.dark ? 9:18);
            for (int j=0;j<i;++j) if (slots[i].cell==slots[j].cell) {
                const float dx=slots[i].x-slots[j].x,dy=slots[i].y-slots[j].y;
                EXPECT_GE(dx*dx+dy*dy,4.f);
            }
        }
        const auto& boss=slots.back();
        EXPECT_EQ(entry.dark ? 9:17,boss.cell);
        const float dx=boss.x-2.f,dy=boss.y-(entry.dark ? -17.49f:81.8785f);
        EXPECT_LT(dx*dx+dy*dy,25.f);
        EXPECT_STREQ("",mobile(entry,-1,0));EXPECT_STREQ("",mobile(entry,16,0));
        EXPECT_STREQ("",mobile(entry,15,3));
    }
    EXPECT_EQ(6u,bosses.size());
}

TEST(VluMasterAssaultTest, BonusExhaustivelyHasTenPercentSingleFivePercentDistinctDouble) {
    using namespace VluAssaultLootPolicy;
    for (const auto& entry:VluJediMasterAssault::definitions) for (const auto* boss:entry.bosses) {
        int empty=0,single=0,both=0;int singles[3]={},pairs[3][3]={};
        for (int roll=0;roll<100;++roll) for (int first=0;first<3;++first) for (int offset=0;offset<2;++offset) {
            auto value=select(boss,true,false,roll,first,offset);
            if(value[0]<0) ++empty;
            else if(value[1]<0) {++single;++singles[value[0]];}
            else {++both;EXPECT_NE(value[0],value[1]);++pairs[value[0]][value[1]];}
        }
        EXPECT_EQ(510,empty);EXPECT_EQ(60,single);EXPECT_EQ(30,both);
        for(int i=0;i<3;++i) {EXPECT_EQ(20,singles[i]);for(int j=0;j<3;++j) EXPECT_EQ(i==j ? 0:5,pairs[i][j]);}
        EXPECT_LT(select(boss,false,false,0,0,0)[0],0);
        EXPECT_LT(select(boss,true,true,0,0,0)[0],0);
        EXPECT_LT(select(boss,true,false,100,0,0)[0],0);
        EXPECT_LT(select(boss,true,false,0,3,0)[0],0);
        EXPECT_LT(select(boss,true,false,0,0,2)[0],0);
    }
    EXPECT_LT(select("force_ascendant_mission_light_jedi_master",true,false,0,0,0)[0],0);
    EXPECT_LT(select("vlu_master_assault_light_boss_seran_fake",true,false,0,0,0)[0],0);
}

TEST(VluMasterAssaultTest, NewBossesKeepMasterFrsPremiumWithoutChangingKnights) {
    using namespace EarnedFrsRewardPolicy;
    Config config;config.maxNpcBudget=100000;
    for(const auto& entry:VluJediMasterAssault::definitions) {
        TargetEvidence evidence;evidence.faction=entry.dark ? config.imperialFaction:config.rebelFaction;
        evidence.socialGroup=entry.dark ? "imperial":"rebel";
        for(const auto* name:entry.bosses) {
            evidence.templateName=name;auto profile=classifyTarget(config,evidence);
            EXPECT_TRUE(profile.eligible);EXPECT_TRUE(profile.missionJediMaster);
            const auto premium=npcBudget(config,profile,350);
            profile.missionJediMaster=false;
            EXPECT_EQ(npcBudget(config,profile,350)*3/2,premium);
        }
        evidence.templateName=entry.master;EXPECT_TRUE(classifyTarget(config,evidence).missionJediMaster);
        evidence.templateName=entry.dark ? "dark_jedi_knight":"light_jedi_knight";
        EXPECT_FALSE(classifyTarget(config,evidence).missionJediMaster);
    }
}
