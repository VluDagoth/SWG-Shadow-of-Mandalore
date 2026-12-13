#include "gtest/gtest.h"
#include "engine/engine.h"
#include "server/zone/objects/creature/commands/PropellingBootsCleanse.h"
#include <set>

namespace {
struct CleanseProbe {
	uint64 states = 0;
	bool ticking = true;
	int clears = 0;
	std::set<uint32> removed;
	void clearDots() { ticking = false; ++clears; }
	bool hasState(uint64 state) { return (states & state) != 0; }
	void removeBuff(uint32 crc) { EXPECT_FALSE(ticking); removed.insert(crc); }
	void clearState(uint64 state) { states &= ~state; }
};
}

TEST(PropellingBoots, RemovesTickingEffectsBeforeClearingDirectStates) {
	CleanseProbe creature;
	creature.states = CreatureState::POISONED | CreatureState::BLEEDING |
		CreatureState::DISEASED | CreatureState::ONFIRE;
	cleansePropellingBootsStates(&creature);
	EXPECT_FALSE(creature.ticking);
	EXPECT_EQ(0u, creature.states);
	EXPECT_EQ(4u, creature.removed.size());
	EXPECT_EQ(1, creature.clears);
}

TEST(PropellingBoots, ClearsControlEffectsButPreservesUnrelatedStates) {
	CleanseProbe creature;
	const uint64 preserved = CreatureState::COMBAT | CreatureState::MASKSCENT;
	creature.states = preserved | CreatureState::STUNNED | CreatureState::BLINDED |
		CreatureState::DIZZY | CreatureState::INTIMIDATED |
		CreatureState::IMMOBILIZED | CreatureState::FROZEN;
	cleansePropellingBootsStates(&creature);
	EXPECT_EQ(preserved, creature.states);
	EXPECT_EQ(6u, creature.removed.size());
}

TEST(PropellingBoots, EmptyStateCleanupIsSafeAndRepeatable) {
	CleanseProbe creature;
	cleansePropellingBootsStates(&creature);
	cleansePropellingBootsStates(&creature);
	EXPECT_EQ(0u, creature.states);
	EXPECT_TRUE(creature.removed.empty());
	EXPECT_EQ(2, creature.clears);
}
