#include "gtest/gtest.h"
#include "server/zone/managers/faction/BlackSunCombat.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include <vector>

namespace {
class SyndicateGhostImpl : public PlayerObjectImplementation {
public:
    SyndicateGhostImpl() : PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
    void attach(DistributedObjectStub* stub, bool online, bool afk) {
        _setStub(stub); onlineStatus=online ? PlayerObject::ONLINE : PlayerObject::OFFLINE;
        characterBitmask=afk ? PlayerObject::AFK : 0;
    }
};
class SyndicateGhost : public PlayerObject {
public:
    SyndicateGhost(bool online, bool afk) : PlayerObject(DummyConstructorParameter::instance()) {
        auto impl=new SyndicateGhostImpl(); _setImplementation(impl); impl->attach(this,online,afk);
    }
};
class SyndicatePlayerImpl : public CreatureObjectImplementation {
public:
    void attach(DistributedObjectStub* stub, PlayerObject* ghost) { _setStub(stub); slottedObjects.put("ghost",ghost); posture=CreaturePosture::UPRIGHT; speedMultiplierMod=1.f; }
    bool isPlayerCreature() override { return true; }
};
class SyndicatePlayer : public CreatureObject {
public:
    SyndicatePlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
        auto impl=new SyndicatePlayerImpl(); _setImplementation(impl); impl->attach(this,ghost);
    }
};
class SyndicateNpcTemplate : public CreatureTemplate {
public:
    SyndicateNpcTemplate(const String& name) { templateName=name; baseXp=1000; }
};
class SyndicateNpcImpl : public AiAgentImplementation {
public:
    SyndicateNpcImpl() : AiAgentImplementation(DummyConstructorParameter::instance()) {}
    void attach(DistributedObjectStub* stub,const String& name) {
        _setStub(stub); npcTemplate=new SyndicateNpcTemplate(name); petDeed=nullptr;
        customName=name;
    }
};
class SyndicateNpc : public AiAgent {
public:
    SyndicateNpc(const String& name) : AiAgent(DummyConstructorParameter::instance()) {
        auto impl=new SyndicateNpcImpl(); _setImplementation(impl); impl->attach(this,name);
    }
};
}

TEST(BlackSunCombat, TemporaryActorsHaveNoNativeXpOrLoot) {
    static auto* actors=new std::vector<Reference<AiAgent*>>();
    for (const char* name : {"vlu_black_sun_enforcer","vlu_black_sun_interceptor"}) {
        Reference<AiAgent*> mob=new SyndicateNpc(name); actors->push_back(mob);
        EXPECT_TRUE(mob->isEventMob());
        EXPECT_EQ(0,mob->getBaseXp());
        EXPECT_EQ(nullptr,mob->getLootGroups());
        EXPECT_EQ(String(name)=="vlu_black_sun_enforcer",BlackSunCombat::isEnforcer(mob));
    }
    for (const char* name : {"black_sun_assassin","vlu_black_sun_enforcer_extra","vlu_black_sun_quartermaster"}) {
        Reference<AiAgent*> mob=new SyndicateNpc(name); actors->push_back(mob);
        EXPECT_FALSE(mob->isEventMob());
        EXPECT_FALSE(BlackSunCombat::isEnforcer(mob));
        EXPECT_EQ(1000,mob->getBaseXp());
    }
    Reference<AiAgent*> event=new SyndicateNpc("ordinary (event)"); actors->push_back(event);
    EXPECT_TRUE(event->isEventMob());
}

TEST(BlackSunCombat, MembershipMeritAndPresenceCannotBeBypassed) {
    // Retain isolated unmanaged objects until process exit; no DB teardown work.
    static auto* ghosts=new std::vector<Reference<PlayerObject*>>();
    static auto* players=new std::vector<Reference<CreatureObject*>>();
    for (bool online : {false,true}) for (bool afk : {false,true}) {
        Reference<PlayerObject*> ghost=new SyndicateGhost(online,afk);
        Reference<CreatureObject*> player=new SyndicatePlayer(ghost);
        ghosts->push_back(ghost); players->push_back(player);
        for (const char* joined : {"", "0", "true", "1"}) {
            ghost->setScreenPlayData("VluFactionMembership","black_sun",joined);
            for (const char* merit : {"", "99", "100", "1000", "-1", "100x"}) {
                ghost->setScreenPlayData("VluBlackSun","merit",merit);
                const bool expected=online && !afk && String(joined)=="1"
                    && (String(merit)=="100" || String(merit)=="1000");
                EXPECT_EQ(expected,BlackSunCombat::member(player));
                EXPECT_FALSE(BlackSunCombat::eligible(player,nullptr,false));
                EXPECT_FALSE(BlackSunCombat::eligible(player,player,true));
            }
        }
    }
}

TEST(BlackSunCombat, LedgerParsingFailsClosed) {
    std::int64_t value=0;
    EXPECT_TRUE(BlackSunCombat::number("",value)); EXPECT_EQ(0,value);
    EXPECT_TRUE(BlackSunCombat::number("100",value)); EXPECT_EQ(100,value);
    EXPECT_TRUE(BlackSunCombat::number("1790571600",value)); EXPECT_EQ(1790571600,value);
    for (const char* s : {"-100", "+100", "100x", "1e3", "100.0", "9999999999999"})
        EXPECT_FALSE(BlackSunCombat::number(s,value)) << s;
}
TEST(BlackSunCombat, NullActorsCannotUsePerks) {
    EXPECT_FALSE(BlackSunCombat::member(nullptr));
    EXPECT_FALSE(BlackSunCombat::isEnforcer(nullptr));
    EXPECT_FALSE(BlackSunCombat::eligible(nullptr,nullptr,false));
    EXPECT_FALSE(BlackSunCombat::eligible(nullptr,nullptr,true));
    EXPECT_FALSE(BlackSunCombat::use(nullptr));
}

TEST(BlackSunCombat, DeathWatchMembershipAndArmorWearAreIndependent) {
    static auto* ghosts=new std::vector<Reference<PlayerObject*>>();
    static auto* players=new std::vector<Reference<CreatureObject*>>();
    for (bool online : {false,true}) for (bool afk : {false,true}) {
        Reference<PlayerObject*> ghost=new SyndicateGhost(online,afk);
        Reference<CreatureObject*> player=new SyndicatePlayer(ghost);
        ghosts->push_back(ghost); players->push_back(player);
        for (const char* joined : {"", "0", "true", "1"}) {
            ghost->setScreenPlayData("VluFactionMembership","death_watch",joined);
            for (const char* merit : {"", "99", "100", "1000", "-1", "100x"}) {
                ghost->setScreenPlayData("VluDeathWatch","merit",merit);
                const bool expected=online && !afk && String(joined)=="1"
                    && (String(merit)=="100" || String(merit)=="1000");
                EXPECT_EQ(expected,BlackSunCombat::member(player,true));
                EXPECT_FALSE(BlackSunCombat::member(player,false));
                EXPECT_FLOAT_EQ(String(joined)=="1" ? 0.75f : 1.f,BlackSunCombat::armorWear(player));
                EXPECT_FALSE(BlackSunCombat::eligible(player,nullptr,true,true));
                EXPECT_FALSE(BlackSunCombat::bindSupport(player,nullptr,true));
            }
        }
    }
    EXPECT_FLOAT_EQ(1.f,BlackSunCombat::armorWear(nullptr));
    EXPECT_FALSE(BlackSunCombat::standGround(nullptr));
}
TEST(BlackSunCombat, DeathWatchTemporaryActorsAreExactlyClassified) {
    static auto* actors=new std::vector<Reference<AiAgent*>>();
    for (const char* name : {"vlu_death_watch_warrior","vlu_clan_raider","vlu_clan_beast","vlu_clan_champion","vlu_clan_supply_droid"}) {
        Reference<AiAgent*> mob=new SyndicateNpc(name); actors->push_back(mob);
        EXPECT_TRUE(mob->isEventMob()); EXPECT_EQ(0,mob->getBaseXp()); EXPECT_EQ(nullptr,mob->getLootGroups());
        EXPECT_EQ(String(name)=="vlu_death_watch_warrior",BlackSunCombat::isEnforcer(mob,true));
        EXPECT_FALSE(BlackSunCombat::isEnforcer(mob,false));
        EXPECT_FLOAT_EQ(1.f,BlackSunCombat::armorWear(mob));
    }
    for (const char* name : {"death_watch_bloodguard","vlu_death_watch_quartermaster","vlu_clan_raider_extra"}) {
        Reference<AiAgent*> mob=new SyndicateNpc(name); actors->push_back(mob);
        EXPECT_FALSE(mob->isEventMob()); EXPECT_FALSE(BlackSunCombat::isEnforcer(mob,true));
    }
}
TEST(BlackSunCombat, StanceHalvesActualMovementEvenWithSpeedBuffs) {
    static Reference<PlayerObject*> ghost=new SyndicateGhost(true,false);
    static Reference<CreatureObject*> player=new SyndicatePlayer(ghost);
    player->setSpeedMultiplierMod(1.f,false);
    EXPECT_FLOAT_EQ(1.f,player->getSpeedMultiplierMod());
    player->addSkillMod(SkillModManager::BUFF,"private_death_watch_stance",1,false);
    player->setSpeedMultiplierMod(1.f,false);
    EXPECT_FLOAT_EQ(0.5f,player->getSpeedMultiplierMod());
    player->addSkillMod(SkillModManager::BUFF,"private_speed_multiplier",200,false);
    player->setSpeedMultiplierMod(1.f,false);
    EXPECT_FLOAT_EQ(1.f,player->getSpeedMultiplierMod());
    player->addSkillMod(SkillModManager::BUFF,"private_death_watch_stance",-1,false);
    player->setSpeedMultiplierMod(1.f,false);
    EXPECT_FLOAT_EQ(2.f,player->getSpeedMultiplierMod());
}
