#include "gtest/gtest.h"
#include "server/zone/managers/faction/DeathWatchMembership.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/creature/ai/AiAgent.h"
#include "server/zone/objects/creature/ai/CreatureTemplate.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/cell/CellObject.h"
#include "server/zone/objects/intangible/ControlDevice.h"
#include "server/zone/packets/tangible/UpdatePVPStatusMessage.h"
#include "server/zone/packets/player/VluAlliedDisplayMessage.h"

namespace {
class MemberGhostImpl : public PlayerObjectImplementation {
public:
 MemberGhostImpl() : PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
 void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class MemberGhost : public PlayerObject {
public:
 MemberGhost() : PlayerObject(DummyConstructorParameter::instance()) {
  auto impl = new MemberGhostImpl(); _setImplementation(impl); impl->attach(this);
 }
};
class MemberPlayerImpl : public CreatureObjectImplementation {
public:
 void attach(DistributedObjectStub* stub, PlayerObject* ghost) { _setStub(stub); faction=0; slottedObjects.put("ghost", ghost); }
 bool isPlayerCreature() override { return true; }
};
class MemberPlayer : public CreatureObject {
public:
 MemberPlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
  auto impl = new MemberPlayerImpl(); _setImplementation(impl); impl->attach(this, ghost);
 }
};
class MemberNpcTemplate : public CreatureTemplate {
public:
 MemberNpcTemplate(const String& group, const String& allegiance, const String& name) { socialGroup=group; faction=allegiance; templateName=name; }
};
class MemberNpcImpl : public AiAgentImplementation {
public:
 MemberNpcImpl() : AiAgentImplementation(DummyConstructorParameter::instance()) {}
 void attach(DistributedObjectStub* stub, const String& group, const String& faction, const String& name) {
  _setStub(stub); this->faction=0; npcTemplate=new MemberNpcTemplate(group, faction, name);
 }
};
class MemberNpc : public AiAgent {
public:
 MemberNpc(const String& group, const String& faction, const String& name="technician") : AiAgent(DummyConstructorParameter::instance()) {
  auto impl=new MemberNpcImpl(); _setImplementation(impl); impl->attach(this,group,faction,name);
 }
};
}

TEST(DeathWatchMembership, ExactSevenGatesOnly) {
 for (uint64 id : {5996316,5996326,5996338,5996352,5996374,5996370,5996368}) EXPECT_TRUE(DeathWatchMembership::isBunkerGate(id));
 for (uint64 id : {0,5996314,5996315,5996317,5996375}) EXPECT_FALSE(DeathWatchMembership::isBunkerGate(id));
 EXPECT_FALSE(DeathWatchMembership::hasBunkerAccess(nullptr,nullptr));
 Reference<MemberGhost*> ghost=new MemberGhost();
 Reference<MemberPlayer*> player=new MemberPlayer(ghost);
 Reference<SceneObject*> parent=new SceneObject();
 Reference<CellObject*> cell=new CellObject();
 parent->_setObjectID(5996314); cell->_setObjectID(5996316); cell->setParent(parent,false);
 EXPECT_FALSE(DeathWatchMembership::hasBunkerAccess(cell,player));
 ghost->setScreenPlayData("VluFactionMembership","death_watch","1");
 EXPECT_TRUE(DeathWatchMembership::hasBunkerAccess(cell,player));
 Reference<SceneObject*> otherParent=new SceneObject();
 otherParent->_setObjectID(999); cell->setParent(otherParent,false);
 EXPECT_FALSE(DeathWatchMembership::hasBunkerAccess(cell,player));
 cell->setParent(parent,false); cell->_setObjectID(5996315);
 EXPECT_FALSE(DeathWatchMembership::hasBunkerAccess(cell,player));
 cell->_setObjectID(5996316);
 ghost->setScreenPlayData("VluFactionMembership","death_watch","0");
 EXPECT_FALSE(DeathWatchMembership::hasBunkerAccess(cell,player));
 cell->setParent(nullptr,false);
}

TEST(DeathWatchMembership, MembershipAndNpcIdentityAreExact) {
 Reference<MemberGhost*> ghost=new MemberGhost();
 Reference<MemberPlayer*> player=new MemberPlayer(ghost);
 Reference<MemberNpc*> guard=new MemberNpc("death_watch","death_watch");
 Reference<MemberNpc*> staff=new MemberNpc("death_watch","");
 Reference<MemberNpc*> blackSun=new MemberNpc("death_watch","black_sun");
 EXPECT_TRUE(DeathWatchMembership::isNpc(guard));
 EXPECT_TRUE(DeathWatchMembership::isNpc(staff));
 EXPECT_FALSE(DeathWatchMembership::isNpc(blackSun));
 Reference<MemberNpc*> rat=new MemberNpc("death_watch","","death_watch_mine_rat");
 Reference<MemberNpc*> unrelated=new MemberNpc("death_watch","","jakku_r5");
 EXPECT_FALSE(DeathWatchMembership::isNpc(rat));
 EXPECT_FALSE(DeathWatchMembership::isNpc(unrelated));
 EXPECT_FALSE(DeathWatchMembership::isNpc(player));
 EXPECT_FALSE(DeathWatchMembership::isMember(nullptr));
 for (const char* flag : {"", "0", "true", "1", "0"}) {
  ghost->setScreenPlayData("VluFactionMembership","death_watch",flag);
  const bool joined=String(flag)=="1";
  EXPECT_EQ(joined,DeathWatchMembership::isMember(player));
  EXPECT_EQ(joined,DeathWatchMembership::areAllies(guard,player));
  EXPECT_EQ(joined,DeathWatchMembership::areAllies(player,staff));
  EXPECT_FALSE(DeathWatchMembership::areAllies(blackSun,player));
  EXPECT_EQ(joined ? String("death_watch").hashCode() : 0,DeathWatchMembership::emblemFaction(guard,player));
  EXPECT_EQ(0u,DeathWatchMembership::emblemFaction(player,player));
  EXPECT_EQ(0u,DeathWatchMembership::emblemFaction(blackSun,player));
 }
 EXPECT_EQ(0u,guard->getFaction());
 EXPECT_EQ(String("death_watch"),guard->getFactionString());
}

TEST(DeathWatchMembership, PlayerOwnedDeathWatchPetsAreNotFactionNpcs) {
 Reference<MemberGhost*> ghost=new MemberGhost();
 Reference<MemberPlayer*> player=new MemberPlayer(ghost);
 Reference<MemberNpc*> pet=new MemberNpc("death_watch","death_watch");
 ghost->setScreenPlayData("VluFactionMembership","death_watch","1");
 Reference<ControlDevice*> control=new ControlDevice();
 pet->setControlDevice(control);
 ASSERT_TRUE(pet->isPet());
 EXPECT_FALSE(DeathWatchMembership::isNpc(pet));
 EXPECT_FALSE(DeathWatchMembership::areAllies(player,pet));
 EXPECT_EQ(0u,DeathWatchMembership::emblemFaction(pet,player));
}

TEST(DeathWatchMembership, BlackSunAllianceIsIndependentAndRevocable) {
 Reference<MemberGhost*> ghost=new MemberGhost();
 Reference<MemberPlayer*> player=new MemberPlayer(ghost);
 Reference<MemberNpc*> blackSun=new MemberNpc("death_watch","black_sun");
 Reference<MemberNpc*> guard=new MemberNpc("death_watch","death_watch");
 Reference<MemberNpc*> unrelated=new MemberNpc("black_sun","","unrelated");
 for (const char* flag : {"", "0", "true", "1", "0"}) {
  ghost->setScreenPlayData("VluFactionMembership","black_sun",flag);
  const bool joined=String(flag)=="1";
  EXPECT_EQ(joined,DeathWatchMembership::areAllies(blackSun,player));
  EXPECT_EQ(joined,DeathWatchMembership::areAllies(player,blackSun));
  EXPECT_EQ(joined ? String("black_sun").hashCode() : 0u,
            DeathWatchMembership::emblemFaction(blackSun,player));
  EXPECT_FALSE(DeathWatchMembership::isMember(player));
  EXPECT_FALSE(DeathWatchMembership::areAllies(guard,player));
  EXPECT_FALSE(DeathWatchMembership::areAllies(unrelated,player));
  EXPECT_EQ(0u,DeathWatchMembership::emblemFaction(player,player));
 }
 ghost->setScreenPlayData("VluFactionMembership","black_sun","1");
 ghost->setScreenPlayData("VluFactionMembership","death_watch","1");
 EXPECT_TRUE(DeathWatchMembership::areAllies(guard,player));
 EXPECT_TRUE(DeathWatchMembership::areAllies(blackSun,player));
 EXPECT_EQ(String("death_watch").hashCode(),DeathWatchMembership::emblemFaction(guard,player));
 EXPECT_EQ(String("black_sun").hashCode(),DeathWatchMembership::emblemFaction(blackSun,player));
 EXPECT_EQ(0u,player->getFaction());
 EXPECT_EQ(0u,blackSun->getFaction());
 Reference<ControlDevice*> control=new ControlDevice();
 blackSun->setControlDevice(control);
 ASSERT_TRUE(blackSun->isPet());
 EXPECT_FALSE(DeathWatchMembership::areAllies(blackSun,player));
 EXPECT_EQ(0u,DeathWatchMembership::emblemFaction(blackSun,player));
}

TEST(DeathWatchMembership, WireEmblemNeverOverridesPlayerFactionOrFlags) {
 Reference<MemberGhost*> ghost=new MemberGhost();
 Reference<MemberPlayer*> player=new MemberPlayer(ghost);
 Reference<MemberNpc*> npc=new MemberNpc("death_watch","death_watch");
 for (TangibleObject* target : {static_cast<TangibleObject*>(player.get()),static_cast<TangibleObject*>(npc.get())}) {
  UpdatePVPStatusMessage wire(target,player,CreatureFlag::OVERT,String("death_watch").hashCode());
  wire.setOffset(0);
  EXPECT_EQ(0x0900,int(wire.parseShort()));
  EXPECT_EQ(0,int(wire.parseShort()));
  EXPECT_EQ(4,int(wire.parseShort()));
  EXPECT_EQ(0x08A1C126u,wire.parseInt());
  EXPECT_EQ(uint32(CreatureFlag::OVERT),wire.parseInt());
  EXPECT_EQ(target->isPlayerCreature() ? target->getFaction() : String("death_watch").hashCode(),wire.parseInt());
  EXPECT_EQ(target->getObjectID(),wire.parseLong());
  EXPECT_EQ(0u,target->getFaction());
 }
}

TEST(DeathWatchMembership, PlayerDisplaySharesOnlyCommonMemberships) {
 Reference<MemberGhost*> aGhost=new MemberGhost();
 Reference<MemberGhost*> bGhost=new MemberGhost();
 Reference<MemberPlayer*> a=new MemberPlayer(aGhost);
 Reference<MemberPlayer*> b=new MemberPlayer(bGhost);
 Reference<MemberNpc*> npc=new MemberNpc("black_sun","black_sun");
 for (unsigned am=0;am<4;++am) for (unsigned bm=0;bm<4;++bm) {
  aGhost->setScreenPlayData("VluFactionMembership","death_watch",am&1 ? "1" : "0");
  aGhost->setScreenPlayData("VluFactionMembership","black_sun",am&2 ? "1" : "0");
  bGhost->setScreenPlayData("VluFactionMembership","death_watch",bm&1 ? "1" : "0");
  bGhost->setScreenPlayData("VluFactionMembership","black_sun",bm&2 ? "1" : "0");
  EXPECT_EQ(am & bm,DeathWatchMembership::sharedPlayerMemberships(a,b));
  EXPECT_EQ(am & bm,DeathWatchMembership::sharedPlayerMemberships(b,a));
  EXPECT_EQ(0u,DeathWatchMembership::sharedPlayerMemberships(npc,b));
  EXPECT_EQ(0u,DeathWatchMembership::sharedPlayerMemberships(a,nullptr));
  EXPECT_EQ(0u,a->getFaction()); EXPECT_EQ(0u,b->getFaction());
 }
}

TEST(DeathWatchMembership, SeparateDisplayFrameHasExactSchema) {
 for (unsigned mask=0;mask<4;++mask) {
  VluAlliedDisplayMessage wire(123,456,789,mask);
  wire.setOffset(0);
  EXPECT_EQ(0x0900,int(wire.parseShort())); EXPECT_EQ(0,int(wire.parseShort()));
  EXPECT_EQ(2,int(wire.parseShort()));
  EXPECT_EQ(String("VluAlliedDisplay").hashCode(),wire.parseInt());
  EXPECT_EQ(0x45554c56u,wire.parseInt());
  EXPECT_EQ(1,int(wire.parseShort())); EXPECT_EQ(36,int(wire.parseShort()));
  EXPECT_EQ(123u,wire.parseLong()); EXPECT_EQ(456u,wire.parseLong());
  EXPECT_EQ(789u,wire.parseInt()); EXPECT_EQ(mask,unsigned(wire.parseByte()));
  EXPECT_EQ(0,int(wire.parseByte())); EXPECT_EQ(0,int(wire.parseByte()));
  EXPECT_EQ(0,int(wire.parseByte())); EXPECT_EQ(30000u,wire.parseInt());
 }
}
