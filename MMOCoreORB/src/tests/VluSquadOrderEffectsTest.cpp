#include "gtest/gtest.h"
#include "server/zone/ZoneServer.h"
#include "server/zone/objects/creature/commands/VluSquadOrderCommand.h"
#include <set>
#include "server/zone/objects/scene/SceneObjectType.h"

namespace {
class SquadPlayerImplementation : public CreatureObjectImplementation {
public:
	bool isPlayerCreature() override { return true; }
	void attach(DistributedObjectStub* stub) { _setStub(stub); }
};
class SquadPlayer : public CreatureObject {
public:
	SquadPlayer() : CreatureObject(DummyConstructorParameter::instance()) {
		auto implementation = new SquadPlayerImplementation();
		_setImplementation(implementation);
		implementation->attach(this);
	}
};
struct StateRecipient {
	std::set<uint64> states;
	std::set<uint32> removed;
	bool hasState(uint64 state) { return states.count(state) != 0; }
	void removeBuff(uint32 crc) { removed.insert(crc); }
	void clearState(uint64 state) { states.erase(state); }
};
}

TEST(VluSquadOrderEffects, IdentityPreservesAllBitsWithoutSkillModifiers) {
	for (uint64 value : {uint64(0), uint64(1), uint64(0x123456789abcdef0ULL), uint64(0xffffffffffffffffULL)}) {
		Reference<VluSquadOrderBuff*> buff = new VluSquadOrderBuff(nullptr, 123, 20,
			value, value, value, "tatooine", 12.5f, -99.25f);
		EXPECT_EQ(value, buff->getOrderTarget());
		EXPECT_EQ(value, buff->getOrderGroup());
		EXPECT_EQ(value, buff->getOrderCell());
		EXPECT_EQ(String("tatooine"), buff->getOrderPlanet());
		EXPECT_FLOAT_EQ(12.5f, buff->getAnchorX());
		EXPECT_FLOAT_EQ(-99.25f, buff->getAnchorY());
		EXPECT_EQ(0, buff->getSkillModifiers()->size());
	}
}

TEST(VluSquadOrderEffects, BreakContactOnlyRemovesMovementStates) {
	StateRecipient player;
	player.states = {CreatureState::IMMOBILIZED, CreatureState::FROZEN,
		CreatureState::DIZZY, CreatureState::POISONED, CreatureState::ONFIRE};
	VluSquadOrderEffects::breakContact(&player);
	EXPECT_EQ(3u, player.states.size());
	EXPECT_TRUE(player.hasState(CreatureState::DIZZY));
	EXPECT_TRUE(player.hasState(CreatureState::POISONED));
	EXPECT_TRUE(player.hasState(CreatureState::ONFIRE));
	EXPECT_EQ(2u, player.removed.size());
	VluSquadOrderEffects::breakContact(&player);
	EXPECT_EQ(2u, player.removed.size());
}

TEST(VluSquadOrderEffects, GroupIdentityMustMatchAndLeavingInvalidatesOrder) {
	// isPlayerCreature is template-backed, not determined by gameObjectType.
	Reference<CreatureObject*> player = new SquadPlayer();
	player->setGameObjectType(SceneObjectType::PLAYERCREATURE);
	Reference<GroupObject*> first = new GroupObject();
	Reference<GroupObject*> second = new GroupObject();
	first->_setObjectID(1001);
	second->_setObjectID(1002);
	Reference<VluSquadOrderBuff*> buff = new VluSquadOrderBuff(player, 123, 20,
		1001, 2001, 0, "tatooine", 0, 0);
	EXPECT_FALSE(VluSquadOrderEffects::currentGroup(player, buff));
	player->updateGroup(first, false);
	EXPECT_TRUE(VluSquadOrderEffects::currentGroup(player, buff));
	player->updateGroup(second, false);
	EXPECT_FALSE(VluSquadOrderEffects::currentGroup(player, buff));
	player->updateGroup(nullptr, false);
	EXPECT_FALSE(VluSquadOrderEffects::currentGroup(player, buff));
}

TEST(VluSquadOrderEffects, NullAndNonPlayerInputsHaveNoBenefit) {
	Reference<CreatureObject*> npc = new CreatureObject();
	EXPECT_EQ(0, VluSquadOrderEffects::focusBonus(nullptr, nullptr));
	EXPECT_EQ(0, VluSquadOrderEffects::focusBonus(npc, npc));
	EXPECT_EQ(0, VluSquadOrderEffects::positionBonus(nullptr));
	EXPECT_EQ(0, VluSquadOrderEffects::positionBonus(npc));
	EXPECT_FALSE(VluSquadOrderEffects::currentGroup(npc, nullptr));
	EXPECT_EQ(0, VluSquadOrderEffects::formationBonus(nullptr));
	EXPECT_EQ(0, VluSquadOrderEffects::formationBonus(npc));
	EXPECT_EQ(0, VluSquadOrderEffects::defensiveBonus(npc));
	EXPECT_EQ(0, VluSquadOrderEffects::retreatAccuracyPenalty(nullptr));
	EXPECT_EQ(0, VluSquadOrderEffects::retreatAccuracyPenalty(npc));
	for (const char* name : {"focusfire", "holdposition", "breakcontact", "emergencyresupply", "unknown"}) {
		VluSquadOrderCommand command(name, nullptr);
		EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(npc, 0, ""));
		EXPECT_EQ(int(QueueCommand::GENERALERROR), command.doQueueCommand(nullptr, 0, ""));
	}
}
