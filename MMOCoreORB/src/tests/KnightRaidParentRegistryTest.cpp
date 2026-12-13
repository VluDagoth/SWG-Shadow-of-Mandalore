#include "gtest/gtest.h"

#include <algorithm>
#include <vector>

#include "server/zone/managers/frs/KnightRaidParentRegistry.h"

using namespace KnightRaidParents;

TEST(KnightRaidParentRegistryTest, FullCellAllowlistAndCompositeRaidIdentity) {
	Registry& registry = Registry::instance();
	const uint64_t building = 0xF0A50001;
	const uint64_t parentGeneration = 0xF0A50002;
	ASSERT_TRUE(registry.registerParent(building, parentGeneration, "tatooine",
			{0xF0A50101, 0xF0A50102, 0xF0A50103}, 40.f, 5.f, 60.f));

	SpawnContext first;
	SpawnContext last;
	EXPECT_TRUE(registry.context(building, parentGeneration, 0xF0A50101,
			1.f, 2.f, 3.f, first));
	EXPECT_TRUE(registry.context(building, parentGeneration, 0xF0A50103,
			4.f, 5.f, 6.f, last));
	EXPECT_FALSE(registry.context(building, parentGeneration, 0xF0A50104,
			4.f, 5.f, 6.f, last));

	ASSERT_TRUE(registry.attach(building, parentGeneration, 100, 1));
	ASSERT_TRUE(registry.attach(building, parentGeneration, 200, 1));
	ASSERT_TRUE(registry.attach(building, parentGeneration, 100, 2));
	EXPECT_FALSE(registry.attach(building, parentGeneration, 100, 2));

	std::vector<RaidIdentity> attached;
	ASSERT_TRUE(registry.beginClosing(building, parentGeneration, attached));
	EXPECT_EQ(3u, attached.size());
	EXPECT_FALSE(registry.attach(building, parentGeneration, 300, 1));
	EXPECT_FALSE(registry.context(building, parentGeneration, 0xF0A50101,
			1.f, 2.f, 3.f, first));

	EXPECT_FALSE(registry.detach(building, parentGeneration, 100, 3));
	EXPECT_TRUE(registry.detach(building, parentGeneration, 100, 1));
	EXPECT_FALSE(registry.removable(building, parentGeneration));
	EXPECT_TRUE(registry.detach(building, parentGeneration, 200, 1));
	EXPECT_FALSE(registry.removable(building, parentGeneration));
	EXPECT_TRUE(registry.detach(building, parentGeneration, 100, 2));
	EXPECT_TRUE(registry.removable(building, parentGeneration));
	EXPECT_TRUE(registry.eraseClosed(building, parentGeneration));
	EXPECT_FALSE(registry.registered(building, parentGeneration));
}

TEST(KnightRaidParentRegistryTest, GenerationMismatchCannotCloseOrDetachNewParent) {
	Registry& registry = Registry::instance();
	const uint64_t building = 0xF0A50011;
	const uint64_t generation = 0xF0A50012;
	ASSERT_TRUE(registry.registerParent(building, generation, "naboo",
			{0xF0A50111}, 1.f, 2.f, 3.f));
	ASSERT_TRUE(registry.attach(building, generation, 400, 9));
	std::vector<RaidIdentity> attached;
	EXPECT_FALSE(registry.beginClosing(building, generation - 1, attached));
	EXPECT_FALSE(registry.detach(building, generation - 1, 400, 9));
	EXPECT_TRUE(registry.registered(building, generation));
	ASSERT_TRUE(registry.beginClosing(building, generation, attached));
	ASSERT_EQ(1u, attached.size());
	EXPECT_EQ(400u, attached.front().ownerID);
	EXPECT_EQ(9u, attached.front().generation);
	EXPECT_TRUE(registry.detach(building, generation, 400, 9));
	EXPECT_TRUE(registry.eraseClosed(building, generation));
}
