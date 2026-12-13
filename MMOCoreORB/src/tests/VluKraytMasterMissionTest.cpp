#include "gtest/gtest.h"
#include "engine/engine.h"
#include "server/zone/objects/mission/ForceAscendantMissionSite.h"
#include "server/zone/managers/frs/EarnedFrsRewardPolicy.h"

using namespace ForceAscendantMissionPlacement;

TEST(VluKraytMasterMission, EliteLairsNeverConsumeFacilitySlots) {
    for (const char* name : {"vlu_krayt_adolescent_hunt_neutral_large","vlu_krayt_ancient_hunt_neutral_large"}) {
        EXPECT_TRUE(ForceAscendantMissionSite::eliteKrayt(name));
        EXPECT_FALSE(ForceAscendantMissionSite::scenario(name));
        EXPECT_EQ(0,ForceAscendantFieldMission::kind(name));
        EXPECT_FLOAT_EQ(50.f,ForceAscendantMissionSite::clearance(name,50.f));
    }
    EXPECT_FALSE(ForceAscendantMissionSite::eliteKrayt("global_krayt_dragon_high_value_neutral_large"));
    EXPECT_FALSE(ForceAscendantMissionSite::eliteKrayt("vlu_krayt_ancient_hunt_neutral_large_fake"));
}

TEST(VluKraytMasterMission, SixAcceptedTargetsDeployInEveryDirection) {
    for (float choice=0;choice<=360;choice+=45) {
        OfferSearch page;
        std::vector<std::pair<float,float>> spawned;
        const float heading=directionHeading(choice);
        for (int i=0;i<6;++i) {
            float x=0,y=0;
            ASSERT_TRUE(searchOffers(0,0,heading,true,[&](float nx,float ny) {
                return inDirection(nx,ny,0,0,choice) && page.validate(nx,ny,50.f,0,[] {return true;});
            },x,y)) << choice << ": " << i;
            page.accept(x,y);
            float actualX=0,actualY=0;
            ASSERT_TRUE(searchKraytSite(x,y,x,y,heading,[&](float nx,float ny) {
                if (!inDirection(nx,ny,0,0,choice) || !meetsEncounterDistance(nx,ny,0,0)) return false;
                for (const auto& p : spawned)
                    if (within(nx,ny,p.first,p.second,100.f)) return false;
                return true;
            },actualX,actualY));
            EXPECT_FLOAT_EQ(x,actualX); EXPECT_FLOAT_EQ(y,actualY);
            spawned.emplace_back(actualX,actualY);
        }
        EXPECT_EQ(6u,spawned.size());
        EXPECT_GT(page.remaining,0);
    }
}

TEST(VluKraytMasterMission, ObstructionRelocatesWithoutDirectionOrAnchorDrift) {
    float x=0,y=0;
    int checks=0;
    auto valid=[&](float nx,float ny) {
        ++checks;
        return inDirection(nx,ny,0,0,360) && meetsEncounterDistance(nx,ny,0,0) &&
            !within(nx,ny,0,1200,200.f);
    };
    ASSERT_TRUE(searchKraytSite(0,1200,0,1200,directionHeading(360),valid,x,y));
    EXPECT_GT(std::hypot(x,y-1200),150.f);
    EXPECT_TRUE(within(x,y,0,1200,MAX_RELOCATION));
    EXPECT_LE(checks,178);
    // An already relocated approach point cannot cause unbounded walking drift.
    ASSERT_TRUE(searchKraytSite(0,2600,0,1200,directionHeading(360),valid,x,y));
    EXPECT_TRUE(within(x,y,0,1200,MAX_RELOCATION));
}

TEST(VluKraytMasterMission, BlockedSitesRemainBoundedAndLaterRecover) {
    float x=123,y=456;
    int checks=0;
    EXPECT_FALSE(searchKraytSite(0,1200,0,1200,0,[&](float,float){++checks;return false;},x,y));
    EXPECT_LE(checks,178); EXPECT_FLOAT_EQ(123,x); EXPECT_FLOAT_EQ(456,y);
    EXPECT_TRUE(searchKraytSite(0,1200,0,1200,0,[](float,float){return true;},x,y));
    EXPECT_FLOAT_EQ(0,x); EXPECT_FLOAT_EQ(1200,y);
    OfferSearch blocked;
    EXPECT_FALSE(searchOffers(0,0,0,true,[&](float nx,float ny){
        return blocked.validate(nx,ny,50,0,[]{return false;});
    },x,y));
    EXPECT_GE(blocked.remaining,0);
}

TEST(VluKraytMasterMission, ExactMasterIdentitiesAwardFiftyPercentMore) {
    using namespace EarnedFrsRewardPolicy;
    Config c;
    TargetEvidence knight; knight.templateName="light_jedi_knight";knight.faction=c.rebelFaction;
    const auto knightXp=npcBudget(c,classifyTarget(c,knight),300);
    ASSERT_EQ(3000u,knightXp);
    for (const char* name : {"force_ascendant_mission_light_jedi_master","force_ascendant_mission_dark_jedi_master",
            "fa_regular_global_light_jedi_master_neutral_none_hard_5","fa_regular_global_dark_jedi_master_neutral_none_hard_5"}) {
        TargetEvidence e;e.templateName=name;e.socialGroup="dark_jedi";
        const auto p=classifyTarget(c,e);
        EXPECT_TRUE(p.eligible);EXPECT_TRUE(p.missionJediMaster);
        EXPECT_EQ(knightXp*3/2,npcBudget(c,p,350)) << name;
    }
    for (const char* name : {"light_jedi_knight","dark_jedi_knight","light_jedi_master","dark_jedi_master",
            "fa_regular_global_dark_jedi_master_neutral_none_hard_1","force_ascendant_mission_dark_jedi_master_fake"}) {
        TargetEvidence e;e.templateName=name;e.socialGroup="force";
        const auto p=classifyTarget(c,e);
        EXPECT_FALSE(p.missionJediMaster);EXPECT_EQ(knightXp,npcBudget(c,p,350)) << name;
    }
}

TEST(VluKraytMasterMission, MasterBudgetKeepsSharingEligibilityAndCaps) {
    using namespace EarnedFrsRewardPolicy;
    Config c;TargetEvidence e;e.templateName="force_ascendant_mission_dark_jedi_master";e.faction=c.imperialFaction;
    const auto p=classifyTarget(c,e);
    EXPECT_TRUE(p.eligible); EXPECT_FALSE(p.forceCouncilTarget); // Same-council check remains required.
    auto amount=npcBudget(c,p,350);
    Participation a;a.actorID=1;a.currentFightDamage=100;a.ownerHasCurrentAction=true;
    a.sameZoneAndCell=a.nearbyAliveOnline=a.eligibleEarnedMember=a.opposingCouncil=true;
    auto b=a;b.actorID=2;
    auto awards=apportion(c,{EventKind::NPC_DEATH,123},amount,{a,b});
    ASSERT_EQ(2u,awards.size()); EXPECT_EQ(2250u,awards[0].xp);EXPECT_EQ(2250u,awards[1].xp);
    EXPECT_EQ(123u,awards[0].delivery.event.serverIssuedID);
    b.opposingCouncil=false;
    awards=apportion(c,{EventKind::NPC_DEATH,123},amount,{a,b});
    ASSERT_EQ(1u,awards.size());EXPECT_EQ(2250u,awards[0].xp);
    c.maxNpcBudget=4000;EXPECT_EQ(4000u,npcBudget(c,p,350));
    c.xpPerCombatLevel=UINT32_MAX;EXPECT_EQ(4000u,npcBudget(c,p,UINT32_MAX));
    c.minimumCombatLevel=0;EXPECT_EQ(0u,npcBudget(c,p,350));
}
