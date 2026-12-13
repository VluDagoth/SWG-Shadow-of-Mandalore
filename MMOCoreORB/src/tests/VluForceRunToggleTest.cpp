#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/commands/ForceRun1Command.h"
#include "server/zone/objects/creature/commands/ForceRun2Command.h"
#include "server/zone/objects/creature/commands/ForceRun3Command.h"
#include "server/zone/objects/creature/buffs/BuffDurationEvent.h"
#include <vector>

namespace {
class RunPlayerImpl : public CreatureObjectImplementation {
public:
	bool player = true;
	void attach(DistributedObjectStub* stub, PlayerObject* ghost) {
		_setStub(stub);
		slottedObjects.put("ghost", ghost);
	}
	void states(uint64 value) { stateBitmask = value; }
	void pose(uint8 value) { posture = value; }
	void expireCooldown() { cooldownTimerMap = new CooldownTimerMap(); }
	bool isPlayerCreature() override { return player; }
};
class RunPlayer : public CreatureObject {
public:
	RunPlayerImpl* impl;
	RunPlayer(PlayerObject* ghost) : CreatureObject(DummyConstructorParameter::instance()) {
		impl = new RunPlayerImpl(); _setImplementation(impl); impl->attach(this, ghost);
	}
};
class VluForceRunToggle : public ::testing::Test {
protected:
	Reference<PlayerObject*> ghost;
	Reference<RunPlayer*> player;
	ForceRun1Command first{"forcerun1", nullptr};
	ForceRun2Command second{"forcerun2", nullptr};
	ForceRun3Command third{"forcerun3", nullptr};
	JediQueueCommand* commands[3] = {&first, &second, &third};
	uint32 crcs[3] = {BuffCRC::JEDI_FORCE_RUN_1, BuffCRC::JEDI_FORCE_RUN_2, BuffCRC::JEDI_FORCE_RUN_3};
	int costs[3] = {100, 400, 600};
	void SetUp() override {
		ConfigManager::instance()->loadConfigData();
		ghost = new PlayerObject(); player = new RunPlayer(ghost);
		static auto* kept = new std::vector<Reference<SceneObject*>>();
		kept->push_back(ghost.get()); kept->push_back(player.get());
		ghost->setForcePowerMax(10000, false);
		ghost->setForcePower(10000, false);
		for (int i = 0; i < 3; ++i) {
			commands[i]->setForceCost(costs[i]);
			commands[i]->setDuration(120);
			commands[i]->setSpeedMod(1.5f + i);
		}
	}
	int use(int rank) { return commands[rank]->doQueueCommand(player, 0, ""); }
	void clear() {
		for (auto crc : crcs) player->removeBuff(crc);
		player->impl->expireCooldown();
		player->impl->states(0);
		player->impl->pose(CreaturePosture::UPRIGHT);
		ghost->setForcePower(10000, false);
	}
	void TearDown() override { clear(); }
	void assertRank(int rank) {
		for (int i = 0; i < 3; ++i) EXPECT_EQ(i == rank, player->hasBuff(crcs[i]));
		EXPECT_EQ(rank + 1, player->getSkillMod("force_run"));
		EXPECT_EQ(rank < 0 ? 0 : (rank == 2 ? 99 : 66), player->getSkillMod("slope_move"));
		EXPECT_EQ(rank <= 0 ? 0 : 20, player->getSkillMod("private_damage_divisor"));
		EXPECT_EQ(rank == 1, player->hasBuff(STRING_HASHCODE("forcerun2")));
		EXPECT_EQ(rank == 2, player->hasBuff(STRING_HASHCODE("forcerun3")));
	}
};
}

TEST_F(VluForceRunToggle, AllThreeToggleOnAndOffWithoutSecondCharge) {
	for (int rank = 0; rank < 3; ++rank) {
		clear();
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(rank));
		assertRank(rank);
		EXPECT_EQ(10000 - costs[rank], ghost->getForcePower());
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(rank));
		assertRank(-1);
		EXPECT_EQ(10000 - costs[rank], ghost->getForcePower());
	}
}

TEST_F(VluForceRunToggle, AllSixRankChangesReplaceWithoutStacking) {
	for (int from = 0; from < 3; ++from) for (int to = 0; to < 3; ++to) {
		if (from == to) continue;
		clear();
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(from));
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(to));
		assertRank(to);
		EXPECT_EQ(10000 - costs[from] - costs[to], ghost->getForcePower());
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(to));
		assertRank(-1);
	}
}

TEST_F(VluForceRunToggle, CancellationWorksWithoutForceWhileProneAndSnared) {
	for (int rank = 0; rank < 3; ++rank) {
		clear();
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(rank));
		ghost->setForcePower(0, false);
		player->impl->states(CreatureState::IMMOBILIZED);
		player->impl->pose(CreaturePosture::PRONE);
		EXPECT_EQ(int(QueueCommand::SUCCESS), use(rank));
		assertRank(-1);
		EXPECT_EQ(0, ghost->getForcePower());
	}
}

TEST_F(VluForceRunToggle, FailedForceCheckKeepsPreviousRankAndModifiers) {
	for (int from = 0; from < 3; ++from) for (int to = 0; to < 3; ++to) {
		if (from == to) continue;
		clear();
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(from));
		ghost->setForcePower(costs[to] - 1, false);
		EXPECT_NE(int(QueueCommand::SUCCESS), use(to));
		assertRank(from);
		EXPECT_EQ(costs[to] - 1, ghost->getForcePower());
	}
}

TEST_F(VluForceRunToggle, FailedPostureCheckKeepsOldRank) {
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(0));
	player->impl->pose(CreaturePosture::PRONE);
	EXPECT_NE(int(QueueCommand::SUCCESS), use(2));
	assertRank(0);
}

TEST_F(VluForceRunToggle, RankTwoCooldownBlocksActivationNotCancellationOrRankThree) {
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(1));
	EXPECT_FALSE(player->checkCooldownRecovery("forcerun2"));
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(1));
	assertRank(-1);
	EXPECT_NE(int(QueueCommand::SUCCESS), use(1));
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(2));
	EXPECT_NE(int(QueueCommand::SUCCESS), use(1));
	assertRank(2);
}

TEST_F(VluForceRunToggle, DurationsSpeedsAndActualExpiryEventsRemainIntact) {
	for (int rank = 0; rank < 3; ++rank) {
		clear();
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(rank));
		Reference<Buff*> buff = player->getBuff(crcs[rank]);
		ASSERT_NE(nullptr, buff.get());
		EXPECT_FLOAT_EQ(120.f, buff->getBuffDuration());
		EXPECT_FLOAT_EQ(1.5f + rank, buff->getSpeedMultiplierMod());
		EXPECT_FLOAT_EQ(1.5f + rank, buff->getAccelerationMultiplierMod());
		EXPECT_GT(buff->getTimeLeft(), 0.f);
		Reference<Buff*> secondary = rank == 0 ? nullptr : player->getBuff(rank == 1 ? STRING_HASHCODE("forcerun2") : STRING_HASHCODE("forcerun3"));
		BuffDurationEvent expiry(player, buff);
		expiry.run();
		if (secondary != nullptr) {
			EXPECT_FLOAT_EQ(120.f, secondary->getBuffDuration());
			BuffDurationEvent secondaryExpiry(player, secondary);
			secondaryExpiry.run();
		}
		assertRank(-1);
	}
}

TEST_F(VluForceRunToggle, RepeatedSwitchesDoNotLeakDamageModifiers) {
	for (int cycle = 0; cycle < 12; ++cycle) {
		clear();
		for (int rank : {1, 2, 0, 2, 0}) {
			ASSERT_EQ(int(QueueCommand::SUCCESS), use(rank));
			assertRank(rank);
		}
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(0));
		assertRank(-1);
	}
}

TEST_F(VluForceRunToggle, NpcRankThreeStillRejectsExistingRunInsteadOfSwitchingOrCancelling) {
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(0));
	player->impl->player = false;
	EXPECT_NE(int(QueueCommand::SUCCESS), use(2));
	assertRank(0);
	player->impl->player = true;
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(2));
	player->impl->player = false;
	EXPECT_NE(int(QueueCommand::SUCCESS), use(2));
	assertRank(2);
	player->impl->player = true;
}

TEST_F(VluForceRunToggle, FailedSnaredDowngradePreservesRankThreeButStillAllowsCancellation) {
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(2));
	player->impl->states(CreatureState::IMMOBILIZED);
	EXPECT_NE(int(QueueCommand::SUCCESS), use(0));
	assertRank(2);
	EXPECT_EQ(int(QueueCommand::SUCCESS), use(2));
	assertRank(-1);
}

TEST_F(VluForceRunToggle, DamageMultiplierRestoresExistingModifierAcrossRankChanges) {
	player->addSkillMod(SkillModManager::BUFF, "private_damage_divisor", 3, false);
	for (int rank : {1, 2, 0, 2, 0}) {
		ASSERT_EQ(int(QueueCommand::SUCCESS), use(rank));
		EXPECT_EQ(rank == 0 ? 3 : 60, player->getSkillMod("private_damage_divisor"));
	}
	ASSERT_EQ(int(QueueCommand::SUCCESS), use(0));
	EXPECT_EQ(3, player->getSkillMod("private_damage_divisor"));
}
