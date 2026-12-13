#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/commands/VluSquadCombatCommand.h"
#include "server/zone/managers/skill/SkillManager.h"
#include "server/zone/managers/skill/SkillModManager.h"

namespace {
class CombatTrainingSkill : public Skill {
public:
	CombatTrainingSkill() {
		skillName = "outdoors_squadleader_master";
		skillModifiers.put("melee_defense", 10);
		skillModifiers.put("ranged_defense", 10);
		skillModifiers.put("dodge", 10);
		skillModifiers.put("stun_defense", 15);
	}
};
class CombatTrainingPlayerImplementation : public CreatureObjectImplementation {
	Reference<Skill*> trained;
public:
	void attach(DistributedObjectStub* stub, PlayerObject* ghost) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
		trained = new CombatTrainingSkill();
		skillList.add(trained, nullptr);
	}
	bool isPlayerCreature() override { return true; }
};
class CombatTrainingPlayer : public CreatureObject {
public:
	CombatTrainingPlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new CombatTrainingPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this, ghost);
	}
};
}

TEST(VluSquadCombat, TrainingAndCooldownsAreExplicit) {
	EXPECT_EQ(String("outdoors_squadleader_offense_02"), VluSquadCombat::skill("squadsuppressivefire"));
	EXPECT_EQ(String("outdoors_squadleader_offense_04"), VluSquadCombat::skill("squadbreachshot"));
	EXPECT_EQ(String("outdoors_squadleader_master"), VluSquadCombat::skill("squadlaststand"));
	EXPECT_EQ(12000, VluSquadCombat::cooldown("squadsuppressivefire"));
	EXPECT_EQ(20000, VluSquadCombat::cooldown("squadbreachshot"));
	EXPECT_EQ(90000, VluSquadCombat::cooldown("squadlaststand"));
	EXPECT_TRUE(VluSquadCombat::skill("unknown").isEmpty());
	EXPECT_EQ(0, VluSquadCombat::cooldown("unknown"));
}

TEST(VluSquadCombat, NewAbilitiesRejectNpcsAndNullPlayers) {
	Reference<CreatureObject*> npc = new CreatureObject();
	for (const char* name : {"squadSuppressiveFire", "squadBreachShot", "squadLastStand", "unknown"}) {
		VluSquadCombatCommand command(name, nullptr);
		EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(nullptr, 0, ""));
		EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(npc, 0, ""));
	}
}

TEST(VluSquadCombat, ExistingTrainingRefreshIsExactAndDoesNotStackOrChangeBuffs) {
	Reference<PlayerObject*> ghost = new PlayerObject();
	Reference<CreatureObject*> player = new CombatTrainingPlayer(ghost);
	player->addSkillMod(SkillModManager::BUFF, "melee_defense", 50, false);
	SkillManager* manager = SkillManager::instance();
	for (int reload = 0; reload < 2; ++reload) {
		manager->migrateProfessionDefenseOverhaul(player);
		EXPECT_EQ(10, player->getSkillModOfType("melee_defense", SkillModManager::SKILLBOX));
		EXPECT_EQ(10, player->getSkillModOfType("ranged_defense", SkillModManager::SKILLBOX));
		EXPECT_EQ(10, player->getSkillModOfType("dodge", SkillModManager::SKILLBOX));
		EXPECT_EQ(15, player->getSkillModOfType("stun_defense", SkillModManager::SKILLBOX));
		EXPECT_EQ(50, player->getSkillModOfType("melee_defense", SkillModManager::BUFF));
	}
}
