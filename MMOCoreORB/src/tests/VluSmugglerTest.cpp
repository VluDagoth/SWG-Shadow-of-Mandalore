#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/managers/mission/VluSmugglerBounty.h"
#include "server/zone/objects/creature/commands/VluSmugglerCommand.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/skill/SkillModManager.h"

namespace {
class SmugglerTestSkill : public Skill {
public:
    SmugglerTestSkill() {
        skillName="combat_smuggler_master";
        skillModifiers.put("ranged_defense",15);
        skillModifiers.put("dodge",15);
        skillModifiers.put("blind_defense",10);
    }
};
class SmugglerTestImplementation : public CreatureObjectImplementation {
    Reference<Skill*> trained;
public:
    void attach(DistributedObjectStub* stub, PlayerObject* ghost) {
        _setStub(stub);slottedObjects.put("ghost",ghost);
        trained=new SmugglerTestSkill();skillList.add(trained,nullptr);
    }
    bool isPlayerCreature() override { return true; }
};
class SmugglerTestPlayer : public CreatureObject {
public:
    SmugglerTestPlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
        auto impl=new SmugglerTestImplementation();_setImplementation(impl);impl->attach(this,ghost);
    }
};
}
TEST(VluSmuggler, ExplicitTrainingAndDurableCooldownLengths) {
    EXPECT_EQ(String("combat_smuggler_combat_01"),VluSmugglerCombat::skill("cheapshot"));
    EXPECT_EQ(String("combat_smuggler_master"),VluSmugglerCombat::skill("nothingpersonal"));
    EXPECT_EQ(String("combat_smuggler_underworld_04"),VluSmugglerCombat::skill("slipthenet"));
    EXPECT_EQ(120,VluSmugglerCombat::recharge("slipthenet"));
    EXPECT_EQ(90,VluSmugglerCombat::recharge("loadeddice"));
    EXPECT_TRUE(VluSmugglerCombat::skill("unknown").isEmpty());
}
TEST(VluSmuggler, CommandsRejectNpcsAndMissingActors) {
    Reference<CreatureObject*> npc=new CreatureObject();
    for(const char* name : {"cheapShot","sabotageWeapon","smokeAndMirrors","loadedDice","slipTheNet","nothingPersonal","underworldNetwork"}) {
        VluSmugglerCommand command(name,nullptr);
        EXPECT_EQ(int(QueueCommand::GENERALERROR),command.doQueueCommand(nullptr,0,""));
        EXPECT_EQ(int(QueueCommand::GENERALERROR),command.doQueueCommand(npc,0,""));
    }
}
TEST(VluSmuggler, BountyExpiryAndConsumedPotFailClosed) {
    EXPECT_TRUE(VluSmugglerBounty::activeAt(250000,2800,1000));
    EXPECT_TRUE(VluSmugglerBounty::activeAt(250000,1001,1000));
    EXPECT_FALSE(VluSmugglerBounty::activeAt(250000,1000,1000));
    EXPECT_FALSE(VluSmugglerBounty::activeAt(250000,999,1000));
    EXPECT_FALSE(VluSmugglerBounty::activeAt(250000,2801,1000));
    EXPECT_FALSE(VluSmugglerBounty::activeAt(0,2800,1000));
    EXPECT_FALSE(VluSmugglerBounty::activeAt(950000,2800,1000));
    EXPECT_FALSE(VluSmugglerBounty::active(nullptr));
}
TEST(VluSmuggler, MissionIdentityDoesNotUseNpcTemplateAndDoesNotLeakGenerations) {
    Reference<PlayerObject*> ghost=new PlayerObject();
    Reference<CreatureObject*> player=new SmugglerTestPlayer(ghost);
    Reference<MissionObject*> mission=new MissionObject();
    EXPECT_FALSE(VluSmugglerBounty::special(mission));
    const uint64 expiry=std::time(nullptr)+1000;
    player->setScreenPlayState("vluSmugglerBountyUntil",expiry);
    player->setScreenPlayState("vluSmugglerBountyCredits",250000);
    mission->setSmugglerBountyExpiry(expiry);
    EXPECT_TRUE(mission->getTargetOptionalTemplate().isEmpty());
    EXPECT_TRUE(VluSmugglerBounty::valid(mission,player));
    mission->setSmugglerBountyExpiry(expiry-1);
    EXPECT_FALSE(VluSmugglerBounty::valid(mission,player));
    mission->setSmugglerBountyExpiry(expiry);
    player->setScreenPlayState("vluSmugglerBountyCredits",0);
    EXPECT_FALSE(VluSmugglerBounty::valid(mission,player));
}
TEST(VluSmuggler, ExistingProfessionDefenseRefreshIsExactAndPreservesBuffs) {
    Reference<PlayerObject*> ghost=new PlayerObject();
    Reference<CreatureObject*> player=new SmugglerTestPlayer(ghost);
    player->addSkillMod(SkillModManager::BUFF,"ranged_defense",50,false);
    for(int login=0;login<3;++login) {
        SkillManager::instance()->migrateProfessionDefenseOverhaul(player);
        EXPECT_EQ(15,player->getSkillModOfType("ranged_defense",SkillModManager::SKILLBOX));
        EXPECT_EQ(15,player->getSkillModOfType("dodge",SkillModManager::SKILLBOX));
        EXPECT_EQ(10,player->getSkillModOfType("blind_defense",SkillModManager::SKILLBOX));
        EXPECT_EQ(50,player->getSkillModOfType("ranged_defense",SkillModManager::BUFF));
    }
}
