#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/commands/VluCommandoCommand.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/skill/SkillModManager.h"

namespace {
class CommandoTestSkill : public Skill {
public:
    CommandoTestSkill() {
        skillName = "combat_commando_support_04";
        commands.add("blastShield");
        commands.add("thermobaricCharge");
        skillModifiers.put("heavy_rifle_acid_accuracy", 15);
        skillModifiers.put("heavy_rifle_acid_speed", 10);
    }
};
class CommandoMasterTestSkill : public Skill {
public:
    CommandoMasterTestSkill() {
        skillName = "combat_commando_master";
        commands.add("orbitalStrike"); commands.add("demolishBuilding");
        skillModifiers.put("melee_defense", 75);
        skillModifiers.put("ranged_defense", 75);
        skillModifiers.put("heavy_particle_beam_accuracy", 30);
        skillModifiers.put("heavy_particle_beam_speed", 10);
        skillModifiers.put("knockdown_defense", 30);
    }
};
class CommandoTestImplementation : public CreatureObjectImplementation {
    Reference<Skill*> learned;
public:
    void attach(DistributedObjectStub* stub, PlayerObject* ghost, bool master) {
        _setStub(stub);
        slottedObjects.put("ghost", ghost);
        if (master) learned = new CommandoMasterTestSkill();
        else learned = new CommandoTestSkill();
        skillList.add(learned, nullptr);
    }
    bool isPlayerCreature() override { return true; }
};
class CommandoTestPlayer : public CreatureObject {
public:
    CommandoTestPlayer(PlayerObject* ghost, bool master = false) : CreatureObject(DummyConstructorParameter::instance()) {
        auto implementation = new CommandoTestImplementation();
        _setImplementation(implementation);
        implementation->attach(this, ghost, master);
    }
};
}

TEST(VluCommando, ExistingTrainingRefreshesWithoutStackingOrGrantingOtherTiers) {
    // Seed the real ability registry through its normal Lua loader. This
    // scratch fixture does not load a game TRE, connect to a DB or start a zone.
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runString(R"(
        commandoTestAbilities = {
            skillName='vlu_commando_test_commands', parentName='', graphType=0,
            godOnly=0, title=0, profession=0, hidden=0, searchable=0,
            moneyRequired=0, pointsRequired=0, skillsRequiredCount=0,
            skillsRequired={}, preclusionSkills={}, xpType='', xpCost=0, xpCap=0,
            missionsRequired={}, apprenticeshipsRequired=0, statsRequired={},
            speciesRequired={}, jediStateRequired=0, skillAbility={},
            commands={'blastShield','siegebreaker','entrenchedGunner',
                'saturationFire','thermobaricCharge','concussionBarrage'},
            skillModifiers={}, schematicsGranted={}, schematicsRevoked={}
        }
    )"));
    auto definition = lua.getGlobalObject("commandoTestAbilities");
    SkillManager::instance()->loadSkill(&definition);
    definition.pop();
    Reference<PlayerObject*> ghost = new PlayerObject();
    Reference<CreatureObject*> player = new CommandoTestPlayer(ghost);
    player->addSkillMod(SkillModManager::BUFF, "heavy_rifle_acid_accuracy", 40, false);
    for (int reload = 0; reload < 3; ++reload) {
        SkillManager::instance()->migrateProfessionDefenseOverhaul(player);
        EXPECT_TRUE(ghost->hasAbility("blastShield"));
        EXPECT_TRUE(ghost->hasAbility("thermobaricCharge"));
        EXPECT_FALSE(ghost->hasAbility("saturationFire"));
        EXPECT_FALSE(ghost->hasAbility("concussionBarrage"));
        EXPECT_FALSE(ghost->hasAbility("siegebreaker"));
        EXPECT_FALSE(ghost->hasAbility("entrenchedGunner"));
        EXPECT_EQ(15, player->getSkillModOfType("heavy_rifle_acid_accuracy", SkillModManager::SKILLBOX));
        EXPECT_EQ(10, player->getSkillModOfType("heavy_rifle_acid_speed", SkillModManager::SKILLBOX));
        EXPECT_EQ(40, player->getSkillModOfType("heavy_rifle_acid_accuracy", SkillModManager::BUFF));
    }
}

TEST(VluCommando, TrainingAndRechargeAreExplicit) {
    EXPECT_EQ(String("combat_commando_heavyweapon_accuracy_03"), VluCommandoCombat::skill("saturationfire"));
    EXPECT_EQ(String("combat_commando_support_04"), VluCommandoCombat::skill("thermobariccharge"));
    EXPECT_EQ(String("combat_commando_heavyweapon_accuracy_04"), VluCommandoCombat::skill("concussionbarrage"));
    EXPECT_EQ(25, VluCommandoCombat::recharge("saturationfire"));
    EXPECT_EQ(60, VluCommandoCombat::recharge("thermobariccharge"));
    EXPECT_EQ(45, VluCommandoCombat::recharge("concussionbarrage"));
    EXPECT_EQ(String("combat_commando_heavyweapon_speed_04"), VluCommandoCombat::skill("siegebreaker"));
    EXPECT_EQ(String("combat_commando_support_03"), VluCommandoCombat::skill("entrenchedgunner"));
    EXPECT_EQ(String("combat_commando_support_04"), VluCommandoCombat::skill("blastshield"));
    EXPECT_EQ(30, VluCommandoCombat::recharge("siegebreaker"));
    EXPECT_EQ(60, VluCommandoCombat::recharge("entrenchedgunner"));
    EXPECT_EQ(90, VluCommandoCombat::recharge("blastshield"));
    EXPECT_TRUE(VluCommandoCombat::skill("unknown").isEmpty());
    EXPECT_EQ(0, VluCommandoCombat::recharge("unknown"));
}

TEST(VluCommando, ExistingMasterReceivesNewCommandsAndExactModifiersWithoutStacking) {
    Lua lua;
    lua.init();
    ASSERT_TRUE(lua.runString(R"(
        masterRegistry = {
            skillName='vlu_commando_master_test_commands', parentName='', graphType=0,
            godOnly=0, title=0, profession=0, hidden=0, searchable=0,
            moneyRequired=0, pointsRequired=0, skillsRequiredCount=0,
            skillsRequired={}, preclusionSkills={}, xpType='', xpCost=0, xpCap=0,
            missionsRequired={}, apprenticeshipsRequired=0, statsRequired={},
            speciesRequired={}, jediStateRequired=0, skillAbility={},
            commands={'orbitalStrike','demolishBuilding'}, skillModifiers={},
            schematicsGranted={}, schematicsRevoked={}
        }
    )"));
    auto definition = lua.getGlobalObject("masterRegistry");
    SkillManager::instance()->loadSkill(&definition);
    definition.pop();
    Reference<PlayerObject*> ghost = new PlayerObject();
    Reference<CreatureObject*> player = new CommandoTestPlayer(ghost, true);
    player->addSkillMod(SkillModManager::BUFF, "melee_defense", 42, false);
    for (int reload = 0; reload < 3; ++reload) {
        SkillManager::instance()->migrateProfessionDefenseOverhaul(player);
        EXPECT_TRUE(ghost->hasAbility("orbitalStrike"));
        EXPECT_TRUE(ghost->hasAbility("demolishBuilding"));
        EXPECT_EQ(75, player->getSkillModOfType("melee_defense", SkillModManager::SKILLBOX));
        EXPECT_EQ(75, player->getSkillModOfType("ranged_defense", SkillModManager::SKILLBOX));
        EXPECT_EQ(30, player->getSkillModOfType("heavy_particle_beam_accuracy", SkillModManager::SKILLBOX));
        EXPECT_EQ(10, player->getSkillModOfType("heavy_particle_beam_speed", SkillModManager::SKILLBOX));
        EXPECT_EQ(30, player->getSkillModOfType("knockdown_defense", SkillModManager::SKILLBOX));
        EXPECT_EQ(42, player->getSkillModOfType("melee_defense", SkillModManager::BUFF));
    }
}
TEST(VluCommando, WeaponAbilitiesCannotTargetOrSplashBuildings) {
    for (const char* name : {"siegebreaker", "saturationfire", "thermobariccharge", "concussionbarrage"}) {
        const uint32 command = String(name).hashCode();
        EXPECT_TRUE(VluCommandoCombat::weaponAttack(command));
        EXPECT_TRUE(VluCommandoCombat::allowsDamageTarget(command, true));
        EXPECT_FALSE(VluCommandoCombat::allowsDamageTarget(command, false));
    }
    EXPECT_TRUE(VluCommandoCombat::allowsDamageTarget(STRING_HASHCODE("attack"), false));
    EXPECT_FALSE(VluCommandoCombat::weaponAttack(STRING_HASHCODE("blastshield")));
}
TEST(VluCommando, DemolitionExpertiseCostsApplyOnlyToPlayerMastersAndRelevantWeapons) {
    for (uint32 weapon : {SharedWeaponObjectTemplate::HEAVYWEAPON,
         SharedWeaponObjectTemplate::SPECIALHEAVYWEAPON, SharedWeaponObjectTemplate::THROWNWEAPON}) {
        EXPECT_FLOAT_EQ(.75f, VluCommandoCombat::weaponCostFraction(true, true, weapon));
        EXPECT_FLOAT_EQ(1.f, VluCommandoCombat::weaponCostFraction(false, true, weapon));
        EXPECT_FLOAT_EQ(1.f, VluCommandoCombat::weaponCostFraction(true, false, weapon));
    }
    const uint32 ordinaryWeapons[] = {SharedWeaponObjectTemplate::PISTOLWEAPON,
        SharedWeaponObjectTemplate::CARBINEWEAPON, SharedWeaponObjectTemplate::RIFLEWEAPON,
        SharedWeaponObjectTemplate::JEDIWEAPON};
    for (uint32 weapon : ordinaryWeapons)
        EXPECT_FLOAT_EQ(1.f, VluCommandoCombat::weaponCostFraction(true, true, weapon));
}
TEST(VluCommando, DemolitionExpertiseConservesExactlyOneQuarterOfGrenadeRolls) {
    int consumed = 0;
    for (int roll = 0; roll < 100; ++roll) {
        consumed += VluCommandoCombat::consumesGrenadeCharge(true, true, roll);
        EXPECT_TRUE(VluCommandoCombat::consumesGrenadeCharge(false, true, roll));
        EXPECT_TRUE(VluCommandoCombat::consumesGrenadeCharge(true, false, roll));
    }
    EXPECT_EQ(75, consumed);
    EXPECT_TRUE(VluCommandoCombat::consumesGrenadeCharge(true, true, -1));
    EXPECT_TRUE(VluCommandoCombat::consumesGrenadeCharge(true, true, 100));
}
TEST(VluCommando, AbilitiesRejectNpcAndNullActors) {
    Reference<CreatureObject*> npc = new CreatureObject();
    for (const char* name : {"siegebreaker", "entrenchedGunner", "blastShield", "saturationFire", "thermobaricCharge", "concussionBarrage", "unknown"}) {
        VluCommandoCommand command(name, nullptr);
        EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(nullptr, 0, ""));
        EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(npc, 0, ""));
    }
}
TEST(VluCommando, DisruptionIsCappedAndDoesNotStripImmunity) {
    EXPECT_FLOAT_EQ(60.f, VluCommandoCombat::disruptedResistance(75.f, 15));
    EXPECT_FLOAT_EQ(60.f, VluCommandoCombat::disruptedResistance(75.f, 1000));
    EXPECT_FLOAT_EQ(0.f, VluCommandoCombat::disruptedResistance(10.f, 15));
    EXPECT_FLOAT_EQ(75.f, VluCommandoCombat::disruptedResistance(75.f, -5));
    EXPECT_FLOAT_EQ(100.f, VluCommandoCombat::disruptedResistance(100.f, 15));
    EXPECT_FLOAT_EQ(120.f, VluCommandoCombat::disruptedResistance(120.f, 15));
    EXPECT_FLOAT_EQ(-1.f, VluCommandoCombat::disruptedResistance(-1.f, 15));
}
TEST(VluCommando, ProtectionUsesStrongestEffectRatherThanStacking) {
    EXPECT_FLOAT_EQ(1.f, VluCommandoCombat::directDamageFraction(false, false, false, false));
    EXPECT_FLOAT_EQ(.75f, VluCommandoCombat::directDamageFraction(true, false, false, false));
    EXPECT_FLOAT_EQ(1.f, VluCommandoCombat::directDamageFraction(true, false, true, false));
    EXPECT_FLOAT_EQ(.8f, VluCommandoCombat::directDamageFraction(false, true, false, false));
    EXPECT_FLOAT_EQ(.5f, VluCommandoCombat::directDamageFraction(false, true, true, true));
    EXPECT_FLOAT_EQ(.75f, VluCommandoCombat::directDamageFraction(true, true, false, false));
    EXPECT_FLOAT_EQ(.5f, VluCommandoCombat::directDamageFraction(true, true, false, true));
}
TEST(VluCommando, NpcsNeverGainPlayerStanceProtection) {
    Reference<CreatureObject*> npc = new CreatureObject();
    EXPECT_FLOAT_EQ(1.f, VluCommandoCombat::directDamageFraction(npc, SharedWeaponObjectTemplate::BLAST));
    EXPECT_FLOAT_EQ(1.f, VluCommandoCombat::directDamageFraction(nullptr, SharedWeaponObjectTemplate::BLAST));
}
