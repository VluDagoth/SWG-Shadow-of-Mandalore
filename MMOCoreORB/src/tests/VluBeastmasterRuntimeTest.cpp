#include "gtest/gtest.h"
#include "server/zone/objects/creature/commands/VluBeastmasterCombat.h"
#include "server/zone/objects/creature/commands/VluBeastmasterCommand.h"
#include "server/zone/objects/creature/commands/VluPikemanCommand.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/skill/SkillModManager.h"
#include "server/zone/objects/creature/LuaCreatureObject.h"
#include "server/zone/objects/draftschematic/VluSquadCraftingPolicy.h"
#include <vector>

namespace {
class CompanionSkill : public Skill {
public:
    CompanionSkill(const String& name) {
        skillName=name;
        if (name=="combat_polearm_master") {
            skillModifiers.put("melee_defense",30);
            skillModifiers.put("ranged_defense",25);
            skillModifiers.put("block",25);
            skillModifiers.put("counterattack",20);
            skillModifiers.put("knockdown_defense",30);
            skillModifiers.put("polearm_accuracy",20);
            commands.add("spearhead");
        }
    }
};
class CompanionGhostImpl : public PlayerObjectImplementation {
public:
    CompanionGhostImpl():PlayerObjectImplementation(DummyConstructorParameter::instance()) {}
    void attach(DistributedObjectStub* stub) {
        _setStub(stub);onlineStatus=PlayerObject::ONLINE;characterBitmask=0;
    }
};
class CompanionGhost : public PlayerObject {
public:
    CompanionGhost():PlayerObject(DummyConstructorParameter::instance()) {
        auto impl=new CompanionGhostImpl();_setImplementation(impl);impl->attach(this);
    }
};
class CompanionPlayerImpl : public CreatureObjectImplementation {
public:
    void attach(DistributedObjectStub* stub,PlayerObject* ghost) {
        _setStub(stub);slottedObjects.put("ghost",ghost);
        for (const char* name: {"outdoors_creaturehandler_novice","combat_polearm_master"})
            skillList.add(new CompanionSkill(name),nullptr);
    }
    bool isPlayerCreature() override {return true;}
};
class CompanionPlayer : public CreatureObject {
public:
    CompanionPlayer(PlayerObject* ghost):CreatureObject(DummyConstructorParameter::instance()) {
        auto impl=new CompanionPlayerImpl();_setImplementation(impl);impl->attach(this,ghost);
    }
};
struct Fixture {
    CompanionGhost* ghost=new CompanionGhost();
    CompanionPlayer* player=new CompanionPlayer(ghost);
    CreatureObject* pet=new CreatureObject();
    Fixture() {
        static auto* retained=new std::vector<Reference<SceneObject*>>();
        retained->push_back(ghost);retained->push_back(player);retained->push_back(pet);
    }
};
}
TEST(VluBeastmasterRuntime, PersistentBondDailyCapAndMalformedLedger) {
    using namespace VluBeastmasterCombat;
    Fixture f;
    EXPECT_TRUE(f.player->isPlayerCreature());
    EXPECT_TRUE(f.player->hasSkill("outdoors_creaturehandler_novice"));
    EXPECT_TRUE(f.ghost->isOnline());EXPECT_FALSE(f.ghost->isAFK());
    EXPECT_TRUE(handler(f.player));
    EXPECT_EQ(0,number(f.player,"unknown"));
    for(int i=0;i<20;++i) award(f.player,f.pet,25);
    EXPECT_EQ(250,bond(f.player,f.pet));
    EXPECT_EQ(250,number(f.player,"bondDaily"));
    save(f.player,"bondDay",std::time(nullptr)/86400-1);
    award(f.player,f.pet,25);
    EXPECT_EQ(275,bond(f.player,f.pet));
    EXPECT_EQ(25,number(f.player,"bondDaily"));
    f.ghost->setScreenPlayData("VluBeastmaster","bondDaily","broken");
    award(f.player,f.pet,25);
    EXPECT_EQ(275,bond(f.player,f.pet));
    f.ghost->setScreenPlayData("VluBeastmaster","selected","92233720368547758080");
    EXPECT_EQ(-1,number(f.player,"selected"));
}
TEST(VluBeastmasterRuntime, TrainingLedgerRejectsMalformedAndOverspentAllocations) {
    using namespace VluBeastmasterCombat;
    Fixture f;
    EXPECT_EQ(0,training(f.player,f.pet,1));
    save(f.player,key(f.pet,"trainingRank1"),1);
    EXPECT_EQ(1,training(f.player,f.pet,1));
    save(f.player,key(f.pet,"trainingRank2"),1);
    EXPECT_EQ(0,training(f.player,f.pet,1));
    save(f.player,key(f.pet,"bond"),500);
    EXPECT_EQ(1,training(f.player,f.pet,1));
    f.ghost->setScreenPlayData("VluBeastmaster",key(f.pet,"trainingRank6"),"broken");
    EXPECT_EQ(0,training(f.player,f.pet,1));
    EXPECT_EQ(500,bond(f.player,f.pet));
}
TEST(VluBeastmasterRuntime, NewAliasesShareOriginalTechniqueAndSkillGates) {
    EXPECT_EQ(String("guardiansbond"),VluBeastmasterCommand::canonical("protectme"));
    EXPECT_EQ(String("savagepursuit"),VluBeastmasterCommand::canonical("sicem"));
    EXPECT_EQ(String("primalrally"),VluBeastmasterCommand::canonical("rallybeast"));
    for (const char* name:{"alphabond","packtactics","primalfury"})
        EXPECT_EQ(String("outdoors_creaturehandler_master"),VluBeastmasterCommand::skill(name));
    EXPECT_EQ(VluBeastmasterCommand::skill("guardiansbond"),VluBeastmasterCommand::skill("protectme"));
    EXPECT_TRUE(VluBeastmasterCommand::skill("unrecognized").isEmpty());
}
TEST(VluBeastmasterRuntime, RoleAndTechniqueSlotsDoNotRecreateClearedDefaults) {
    using namespace VluBeastmasterCombat;
    Fixture f;
    EXPECT_EQ(0,role(f.player,f.pet));
    EXPECT_EQ(1,technique(f.player,f.pet,1));
    EXPECT_EQ(0,technique(f.player,f.pet,2));
    save(f.player,key(f.pet,"techInitialized"),1);
    save(f.player,key(f.pet,"tech1"),0);
    save(f.player,key(f.pet,"tech2"),1);
    EXPECT_EQ(0,technique(f.player,f.pet,1));
    EXPECT_EQ(1,technique(f.player,f.pet,2));
    save(f.player,key(f.pet,"role"),900);
    EXPECT_EQ(0,role(f.player,f.pet));
    save(f.player,key(f.pet,"role"),VluBeastmasterPolicy::GUARDIAN);
    EXPECT_EQ(VluBeastmasterPolicy::GUARDIAN,role(f.player,f.pet));
    EXPECT_EQ(String("Legendary Companion"),String(title(2500)));
}
TEST(VluBeastmasterRuntime, OrdinaryCharactersPetsAndMissingWorldCannotUseNewEffects) {
    Fixture f;
    EXPECT_EQ(nullptr,VluBeastmasterCombat::owner(f.pet).get());
    EXPECT_EQ(nullptr,VluBeastmasterCombat::selected(f.player).get());
    EXPECT_FALSE(VluBeastmasterCombat::active(f.player,f.pet));
    EXPECT_FALSE(VluBeastmasterCombat::useSupply(f.player,123));
    EXPECT_FLOAT_EQ(1.f,VluBeastmasterCombat::outgoing(f.pet));
    EXPECT_FLOAT_EQ(1.f,VluBeastmasterCombat::incoming(f.pet));
    EXPECT_EQ(0,VluBeastmasterCombat::accuracy(f.pet));
    EXPECT_FLOAT_EQ(1.f,VluBeastmasterCombat::attackTime(f.pet));
    EXPECT_EQ(0,VluBeastmasterCombat::stateDefense(f.pet));
    EXPECT_FALSE(VluPikemanCombat::trained(f.player));
    EXPECT_FALSE(VluPikemanCombat::move(f.player,0,0));
    VluBeastmasterCommand journal("beastjournal",nullptr);
    EXPECT_NE(0,journal.doQueueCommand(f.player,0,""));
    VluPikemanCommand vault("vaultingadvance",nullptr);
    EXPECT_NE(0,vault.doQueueCommand(f.player,0,""));
}
TEST(VluBeastmasterRuntime, ExistingPikemanModifiersReconcileWithoutCompounding) {
    Lua lua;lua.init();
    ASSERT_TRUE(lua.runString(R"(
        companionTestAbilities={
            skillName='vlu_companion_test_commands',parentName='',graphType=0,
            godOnly=0,title=0,profession=0,hidden=0,searchable=0,
            moneyRequired=0,pointsRequired=0,skillsRequiredCount=0,
            skillsRequired={},preclusionSkills={},xpType='',xpCost=0,xpCap=0,
            missionsRequired={},apprenticeshipsRequired=0,statsRequired={},
            speciesRequired={},jediStateRequired=0,skillAbility={},
            commands={'spearhead'},skillModifiers={},schematicsGranted={},schematicsRevoked={}
        }
    )"));
    auto definition=lua.getGlobalObject("companionTestAbilities");
    SkillManager::instance()->loadSkill(&definition);definition.pop();
    Fixture f;
    f.player->addSkillMod(SkillModManager::BUFF,"block",7,false);
    for(int i=0;i<3;++i) {
        SkillManager::instance()->migrateProfessionDefenseOverhaul(f.player);
        EXPECT_EQ(30,f.player->getSkillModOfType("melee_defense",SkillModManager::SKILLBOX));
        EXPECT_EQ(25,f.player->getSkillModOfType("block",SkillModManager::SKILLBOX));
        EXPECT_EQ(20,f.player->getSkillModOfType("counterattack",SkillModManager::SKILLBOX));
        EXPECT_EQ(20,f.player->getSkillModOfType("polearm_accuracy",SkillModManager::SKILLBOX));
        EXPECT_EQ(7,f.player->getSkillModOfType("block",SkillModManager::BUFF));
        EXPECT_TRUE(f.ghost->hasAbility("spearhead"));
    }
}
TEST(VluBeastmasterRuntime, TreatmentsRequireMasterBioEngineerAndCannotBeManufactured) {
    Fixture f;
    for (const char* name: {"training","recovery","conditioning"}) {
        uint32 crc=(String("object/tangible/loot/misc/vlu_beast_")+name+".iff").hashCode();
        EXPECT_EQ(String("outdoors_bio_engineer_master"),String(VluSquadCraftingPolicy::requiredSkill(crc)));
        EXPECT_FALSE(VluSquadCraftingPolicy::mayCraft(f.player,crc));
        EXPECT_FALSE(VluSquadCraftingPolicy::mayManufacture(crc));
    }
}
TEST(VluBeastmasterRuntime, RealLuaTreatmentBindingRejectsDetachedAndInvalidItems) {
    Fixture f;
    Lua lua;lua.init();Luna<LuaCreatureObject>::Register(lua.getLuaState());
    lua_pushlightuserdata(lua.getLuaState(),f.player);lua_setglobal(lua.getLuaState(),"player");
    lua_pushlightuserdata(lua.getLuaState(),f.pet);lua_setglobal(lua.getLuaState(),"item");
    EXPECT_TRUE(lua.runString("local p=LuaCreatureObject(player);"
        "assert(not p:useVluBeastSupply(nil));assert(not p:useVluBeastSupply({}));"
        "assert(not p:useVluBeastSupply('wrong'));assert(not p:useVluBeastSupply(item));"));
    EXPECT_TRUE(lua.runString("assert(LuaCreatureObject(player):getVluCompanion()==nil)"));
}
