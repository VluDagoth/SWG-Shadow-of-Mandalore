#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/CreatureObject.h"
#include "server/zone/objects/player/PlayerObject.h"
#include "server/zone/objects/creature/commands/VluRangerCamouflagePolicy.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/skill/SkillModManager.h"

namespace {
class RangerCombatSkill : public Skill {
public:
	RangerCombatSkill() {
		skillName = "outdoors_ranger_novice";
		skillModifiers.put("melee_accuracy", 10);
		skillModifiers.put("ranged_accuracy", 10);
		skillModifiers.put("melee_speed", 3);
		skillModifiers.put("ranged_speed", 3);
		skillModifiers.put("melee_defense", 10);
		skillModifiers.put("block", 30);
		skillModifiers.put("counterattack", 30);
	}
};
class RangerCombatPlayerImplementation : public CreatureObjectImplementation {
	Reference<Skill*> trained;
public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
		trained = new RangerCombatSkill();
		skillList.add(trained, nullptr);
	}
	bool isPlayerCreature() override { return true; }
};
class RangerCombatPlayer : public CreatureObject {
public:
	RangerCombatPlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new RangerCombatPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this, ghost);
	}
};
}

TEST(VluRangerCombatMods, MasterCamouflageStrengthTriplesOnlyWhenEligible) {
	EXPECT_EQ(300, VluRangerCamouflagePolicy::strength(100, true));
	EXPECT_EQ(360, VluRangerCamouflagePolicy::strength(120, true));
	EXPECT_EQ(100, VluRangerCamouflagePolicy::strength(100, false));
	EXPECT_EQ(40, VluRangerCamouflagePolicy::strength(40, false));
}
TEST(VluRangerCombatMods, CamouflageStrengthDoesNotOverflow) {
	EXPECT_EQ(0, VluRangerCamouflagePolicy::strength(0, true));
	EXPECT_EQ(0, VluRangerCamouflagePolicy::strength(-1, true));
	EXPECT_EQ(std::numeric_limits<int>::max(), VluRangerCamouflagePolicy::strength(std::numeric_limits<int>::max(), true));
}
TEST(VluRangerCombatMods, ExistingRangerGainsMissingOffenseWithoutStackingOrChangingBuffs) {
	Reference<PlayerObject*> ghost = new PlayerObject();
	Reference<CreatureObject*> player = new RangerCombatPlayer(ghost);
	player->addSkillMod(SkillModManager::BUFF, "melee_accuracy", 40, false);
	player->addSkillMod(SkillModManager::BUFF, "melee_speed", 5, false);
	player->addSkillMod(SkillModManager::BUFF, "counterattack", 7, false);
	for (int reload = 0; reload < 3; ++reload) {
		SkillManager::instance()->migrateProfessionDefenseOverhaul(player);
		EXPECT_EQ(10, player->getSkillModOfType("melee_accuracy", SkillModManager::SKILLBOX));
		EXPECT_EQ(10, player->getSkillModOfType("ranged_accuracy", SkillModManager::SKILLBOX));
		EXPECT_EQ(3, player->getSkillModOfType("melee_speed", SkillModManager::SKILLBOX));
		EXPECT_EQ(3, player->getSkillModOfType("ranged_speed", SkillModManager::SKILLBOX));
		EXPECT_EQ(10, player->getSkillModOfType("melee_defense", SkillModManager::SKILLBOX));
		EXPECT_EQ(30, player->getSkillModOfType("block", SkillModManager::SKILLBOX));
		EXPECT_EQ(30, player->getSkillModOfType("counterattack", SkillModManager::SKILLBOX));
		EXPECT_EQ(7, player->getSkillModOfType("counterattack", SkillModManager::BUFF));
		EXPECT_EQ(40, player->getSkillModOfType("melee_accuracy", SkillModManager::BUFF));
		EXPECT_EQ(5, player->getSkillModOfType("melee_speed", SkillModManager::BUFF));
	}
}
