#include "gtest/gtest.h"
#include "server/zone/objects/building/BuildingObject.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include <vector>

namespace {
class MansionGhostImpl : public PlayerObjectImplementation {
public:
    MansionGhostImpl() : PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
    void attach(DistributedObjectStub* stub) { _setStub(stub); tef(false); }
    void tef(bool active) {
        lastGcwPvpCombatActionTimestamp=Time(uint32(1));
        if (active) {
            lastGcwPvpCombatActionTimestamp.updateToCurrentTime();
            lastGcwPvpCombatActionTimestamp.addMiliTime(60000);
        }
        lastBhPvpCombatActionTimestamp=Time(uint32(1));
        lastJediPvpCombatActionTimestamp=Time(uint32(1));
    }
};
class MansionGhost : public PlayerObject {
public:
    MansionGhostImpl* impl;
    MansionGhost() : PlayerObject(DummyConstructorParameter::instance()) {
        impl=new MansionGhostImpl();_setImplementation(impl);impl->attach(this);
    }
};
class MansionPlayerImpl : public CreatureObjectImplementation {
public:
    void attach(DistributedObjectStub* stub,PlayerObject* ghost) {
        _setStub(stub);slottedObjects.put("ghost",ghost);mode(0);
    }
    bool isPlayerCreature() override { return true; }
    void mode(int value) {
        stateBitmask=0;
        if (value==1) stateBitmask=CreatureState::COMBAT;
        if (value==2) stateBitmask=CreatureState::RIDINGMOUNT;
        posture=value==3 ? CreaturePosture::DEAD : value==4 ? CreaturePosture::INCAPACITATED : CreaturePosture::UPRIGHT;
    }
};
class MansionPlayer : public CreatureObject {
public:
    MansionPlayerImpl* impl;
    MansionPlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
        impl=new MansionPlayerImpl();_setImplementation(impl);impl->attach(this,ghost);
    }
};
}

TEST(VluMansionAdmission, RealBuildingMembershipCombatMountPostureAndTefGates) {
    // These unmanaged fixtures have no world/database lifecycle. Retain them
    // until the isolated test process exits rather than invoking DB teardown.
    static auto* retained=new std::vector<Reference<SceneObject*>>();
    Reference<MansionGhost*> ghost=new MansionGhost();
    Reference<MansionPlayer*> player=new MansionPlayer(ghost);
    Reference<BuildingObject*> mansion=new BuildingObject();
    retained->push_back(ghost.get());retained->push_back(player.get());retained->push_back(mansion.get());
    mansion->setServerObjectCRC(STRING_HASHCODE("object/building/player/vlu_black_sun_mansion.iff"));
    EXPECT_FALSE(mansion->isAllowedEntry(nullptr));
    for (const char* flag : {"", "0", "true", "1"}) {
        ghost->setScreenPlayData("VluFactionMembership","black_sun",flag);
        EXPECT_EQ(String(flag)=="1",mansion->isAllowedEntry(player));
    }
    for (int state=1;state<=4;++state) {
        player->impl->mode(state);EXPECT_FALSE(mansion->isAllowedEntry(player));
    }
    player->impl->mode(0);EXPECT_TRUE(mansion->isAllowedEntry(player));
    ghost->impl->tef(true);EXPECT_FALSE(mansion->isAllowedEntry(player));
    ghost->impl->tef(false);EXPECT_TRUE(mansion->isAllowedEntry(player));
    ghost->setScreenPlayData("VluFactionMembership","black_sun","0");
    ghost->setScreenPlayData("VluFactionMembership","death_watch","1");
    EXPECT_FALSE(mansion->isAllowedEntry(player));
}
