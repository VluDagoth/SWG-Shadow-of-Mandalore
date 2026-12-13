#include "gtest/gtest.h"
#include "server/zone/objects/creature/commands/VluWarForgeCombat.h"
#include <limits>
#include <cmath>
#include <vector>

namespace {
class ForgeWeaponImpl : public WeaponObjectImplementation {
public:
    void attach(DistributedObjectStub* stub, const char* path, bool broken) {
        _setStub(stub);serverObjectCRC=String(path).hashCode();
        maxCondition=100000;conditionDamage=broken ? 100000 : 0;
    }
};
class ForgeWeapon : public WeaponObject {
public:
    ForgeWeapon(const char* path, bool broken) : WeaponObject(DummyConstructorParameter::instance()) {
        auto impl=new ForgeWeaponImpl();_setImplementation(impl);impl->attach(this,path,broken);
    }
};
class ForgeCreatureImpl : public CreatureObjectImplementation {
    bool player;
public:
    explicit ForgeCreatureImpl(bool value) : player(value) {}
    void attach(DistributedObjectStub* stub, WeaponObject* item, bool dead) {
        _setStub(stub);weapon=item;posture=dead ? CreaturePosture::DEAD : CreaturePosture::UPRIGHT;
    }
    bool isPlayerCreature() override { return player; }
};
class ForgeCreature : public CreatureObject {
public:
    ForgeCreature(bool player, WeaponObject* item, bool dead) : CreatureObject(DummyConstructorParameter::instance()) {
        auto impl=new ForgeCreatureImpl(player);_setImplementation(impl);impl->attach(this,item,dead);
    }
};
CreatureObject* fixture(const char* path, bool player=true, bool broken=false, bool dead=false) {
    static auto* retained=new std::vector<Reference<CreatureObject*>>();
    auto item=new ForgeWeapon(path,broken);
    auto actor=new ForgeCreature(player,item,dead);retained->emplace_back(actor);return actor;
}
}

TEST(VluWarForge, PressurePreservesImmunityVulnerabilityAndNonForgeWeapons) {
    using namespace VluWarForgeCombat;
    EXPECT_FLOAT_EQ(67.5f,pressure(75.f,true));
    EXPECT_FLOAT_EQ(75.f,pressure(75.f,false));
    EXPECT_FLOAT_EQ(100.f,pressure(100.f,true));
    EXPECT_FLOAT_EQ(110.f,pressure(110.f,true));
    EXPECT_FLOAT_EQ(-1.f,pressure(-1.f,true));
    EXPECT_FLOAT_EQ(0.f,pressure(0.f,true));
    EXPECT_TRUE(std::isnan(pressure(std::numeric_limits<float>::quiet_NaN(),true)));
}
TEST(VluWarForge, MissingActorAndWeaponNeverQualify) {
    EXPECT_FALSE(VluWarForgeCombat::wielding(nullptr,"object/weapon/vlu_war_forge_breach.iff"));
    EXPECT_EQ(0,VluWarForgeCombat::stateDefense(nullptr));
    EXPECT_FLOAT_EQ(75.f,VluWarForgeCombat::resistance(nullptr,nullptr,75.f));
    VluWarForgeCombat::onHit(nullptr,nullptr,nullptr);
}
TEST(VluWarForge, ProcChanceIsExactlyTwentyFiveOfOneHundredRolls) {
    int successes=0;
    for (int roll=0;roll<100;++roll) successes+=VluWarForgeCombat::snareRoll(roll);
    EXPECT_EQ(25,successes);
    EXPECT_FALSE(VluWarForgeCombat::snareRoll(-1));
    EXPECT_FALSE(VluWarForgeCombat::snareRoll(100));
}
TEST(VluWarForge, ExactWieldedIdentityPlayerLifeAndConditionAreRequired) {
    const char* path="object/weapon/vlu_war_forge_resolve.iff";
    auto player=fixture(path);
    EXPECT_EQ(25,VluWarForgeCombat::stateDefense(player));
    EXPECT_TRUE(VluWarForgeCombat::wielding(player,path));
    EXPECT_EQ(0,VluWarForgeCombat::stateDefense(fixture(path,false)));
    EXPECT_EQ(0,VluWarForgeCombat::stateDefense(fixture(path,true,true)));
    EXPECT_EQ(0,VluWarForgeCombat::stateDefense(fixture(path,true,false,true)));
    EXPECT_EQ(0,VluWarForgeCombat::stateDefense(fixture("object/weapon/vlu_adventure_last_word.iff")));
    EXPECT_EQ(0,VluWarForgeCombat::stateDefense(fixture("object/weapon/vlu_war_forge_breach.iff")));
}
