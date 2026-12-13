#include "gtest/gtest.h"
#include "server/zone/objects/structure/VluStructureTransferGate.h"
#include <future>

using namespace VluStructureTransferGate;

TEST(VluStructureTransferGate, NestedTransfersDoNotUpgradeToExclusive) {
    Operation outer;
    Operation inner;
    Snapshot snapshot;
    EXPECT_FALSE(snapshot.acquired());
    EXPECT_TRUE(inner.allows(719001));
}

TEST(VluStructureTransferGate, ConcurrentTransferMakesSnapshotFailWithoutWaiting) {
    Operation transfer;
    auto result = std::async(std::launch::async, [] { Snapshot snapshot; return snapshot.acquired(); });
    ASSERT_EQ(std::future_status::ready, result.wait_for(std::chrono::seconds(1)));
    EXPECT_FALSE(result.get());
}

TEST(VluStructureTransferGate, SealIsVisibleToWaitingTransfersAndCanBeRolledBack) {
    Snapshot snapshot;
    ASSERT_TRUE(snapshot.acquired());
    ASSERT_TRUE(snapshot.seal({719002, 719003}));
    EXPECT_FALSE(snapshot.seal({0}));
    EXPECT_FALSE(snapshot.seal({719002}));
    EXPECT_FALSE(snapshot.seal({}));
    EXPECT_THROW(Operation nested, std::logic_error);
    auto result = std::async(std::launch::async, [] {
        Operation transfer;
        return !transfer.allows(719002) && !transfer.allows(719003) && transfer.allows(719004);
    });
    snapshot.release();
    EXPECT_TRUE(result.get());
    Snapshot rollback;
    ASSERT_TRUE(rollback.acquired());
    EXPECT_TRUE(rollback.unseal({719002, 719003}));
    rollback.release();
    Operation transfer;
    EXPECT_TRUE(transfer.allows(719002));
    EXPECT_TRUE(transfer.allows(719003));
}

TEST(VluStructureTransferGate, InvalidBatchDoesNotPartiallySeal) {
    Snapshot snapshot;
    ASSERT_TRUE(snapshot.acquired());
    EXPECT_FALSE(snapshot.seal({719005, 0, 719006}));
    snapshot.release();
    Operation transfer;
    EXPECT_TRUE(transfer.allows(719005));
    EXPECT_TRUE(transfer.allows(719006));
}
